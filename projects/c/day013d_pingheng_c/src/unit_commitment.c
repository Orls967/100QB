#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int eco_id;
    double p_min_mw;
    double p_max_mw;
    double ramp_mw_hr;
    int min_up_hr;
    int min_down_hr;
    double ihr_a;
    double ihr_b;
    double startup_cold;
    double startup_hot;
    double tau_cool_hr;
    int on_hours;
    int off_hours;
    int committed;
    double p_gen_mw;
} ScucUnit;

static void init_scuc_units(const PhRegistry *reg, const PhDisruptionProfile *dp,
                            const PhMixRegime *mr, const PhFuelRegime *fr,
                            const PhPolicySpec *ps, ScucUnit units[PH_NUM_ECOSYSTEMS],
                            int *out_nu) {
    int nu = 0;
    double fuel_factor = (double)fr->fuel_cost_bps / 4200.0 * dp->fuel_mult;

    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        if (er->profile_type != PROFILE_BASELOAD && er->profile_type != PROFILE_STORAGE) continue;
        ScucUnit *u = &units[nu++];
        memset(u, 0, sizeof(*u));
        u->eco_id = e;
        u->p_max_mw = (double)er->base_capacity_mw * 12.0;
        if (er->category == ECO_CAT_HYDRO_GEO) u->p_max_mw *= dp->hydro_mult;
        u->p_min_mw = (er->category == ECO_CAT_THERMAL) ? (u->p_max_mw * 0.32) : (u->p_max_mw * 0.10);
        u->ramp_mw_hr = (e == 2 || er->profile_type == PROFILE_STORAGE) ? (u->p_max_mw * 0.90) : (u->p_max_mw * 0.28);
        u->min_up_hr = (e == 3 || e == 0) ? 6 : 2;
        u->min_down_hr = (e == 3 || e == 0) ? 4 : 1;

        double base_mc = ((double)er->base_unit_cost / 100.0) *
                         (er->category == ECO_CAT_THERMAL ? fuel_factor : 1.0);
        if (ps->emission_enforce > 0.1 && er->emission_gco2_kwh > mr->emission_cap_gco2) {
            base_mc += 28.0 * ps->emission_enforce;
        }
        u->ihr_a = base_mc * 0.85;
        u->ihr_b = base_mc * 0.00025;
        u->startup_cold = (er->category == ECO_CAT_THERMAL) ? (u->p_max_mw * 2.2) : (u->p_max_mw * 0.25);
        u->startup_hot = u->startup_cold * 0.42;
        u->tau_cool_hr = 6.0;
        u->committed = (e == 3 || e == 0 || e == 1 || e == 5) ? 1 : 0;
        u->on_hours = u->committed ? 4 : 0;
        u->off_hours = u->committed ? 0 : 3;
        u->p_gen_mw = u->committed ? (u->p_max_mw * 0.65) : 0.0;
    }
    *out_nu = nu;
}

static double startup_cost_curve(const ScucUnit *u) {
    double cool = 1.0 - exp(-(double)u->off_hours / u->tau_cool_hr);
    return u->startup_hot + (u->startup_cold - u->startup_hot) * cool;
}

double ph_scuc_merit_stack(const PhRegistry *reg, int f, double target_mw) {
    double fuel_mult = 0.65 + 0.35 * (double)f;
    double accum_mw = 0.0;
    double total_cost = 0.0;

    int used[PH_NUM_ECOSYSTEMS] = {0};
    for (int step = 0; step < PH_NUM_ECOSYSTEMS && accum_mw < target_mw; ++step) {
        int best_e = -1;
        double best_cost = 1e12;
        for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
            if (used[e]) continue;
            const PhEcoRule *er = &reg->ecosystems[e];
            if (er->profile_type == PROFILE_MARKET_OP || er->profile_type == PROFILE_FLEX_LOAD) continue;
            double c = (double)er->base_unit_cost / 100.0;
            if (er->category == ECO_CAT_THERMAL) c *= fuel_mult;
            if (c < best_cost) {
                best_cost = c;
                best_e = e;
            }
        }
        if (best_e < 0) break;
        used[best_e] = 1;
        double avail = (double)reg->ecosystems[best_e].base_capacity_mw * 12.0;
        double take = (target_mw - accum_mw < avail) ? (target_mw - accum_mw) : avail;
        accum_mw += take;
        total_cost += take * best_cost;
    }
    return total_cost;
}

void ph_scuc_solve(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int f, int p,
                   PhScucResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhFuelRegime *fr = &mt->fuels[f];
    const PhPolicySpec *ps = &mt->policies[p];

    ScucUnit units[PH_NUM_ECOSYSTEMS];
    int nu = 0;
    init_scuc_units(reg, dp, mr, fr, ps, units, &nu);

    double total_cost = 0.0;
    double total_startup = 0.0;
    double spin_res = 0.0;
    double non_spin_res = 0.0;
    double ramp_viol = 0.0;
    int min_up_bind = 0;
    int max_committed = 0;

    /* 24-hour rolling SCUC + SCED */
    for (int hr = 0; hr < 24; ++hr) {
        double diurnal = 0.78 + 0.28 * sin(((double)hr - 7.0) / 24.0 * 6.283185307179586);
        double vre_avail = 12000.0 * ((double)mr->vre_share_pct / 100.0) * dp->vre_mult *
                           (0.55 + 0.45 * sin(((double)hr - 6.0) / 12.0 * 3.141592653589793));
        if (vre_avail < 0.0) vre_avail = 0.0;
        double net_load = 24000.0 * dp->demand_mult * diurnal * (1.0 - 0.14 * ps->dr_peak_shave) - vre_avail;
        if (net_load < 4000.0) net_load = 4000.0;

        /* Commitment pass: sort by marginal cost at midpoint and respect min up/down */
        double cap_online = 0.0;
        for (int i = 0; i < nu; ++i) {
            if (units[i].committed) cap_online += units[i].p_max_mw;
        }

        double req_cap = net_load * (1.08 + 0.10 * ps->reserve_margin);
        for (int i = 0; i < nu && cap_online < req_cap; ++i) {
            if (!units[i].committed && units[i].off_hours >= units[i].min_down_hr) {
                units[i].committed = 1;
                total_startup += startup_cost_curve(&units[i]);
                units[i].on_hours = 0;
                cap_online += units[i].p_max_mw;
            }
        }
        for (int i = nu - 1; i >= 0 && cap_online - units[i].p_max_mw > req_cap * 1.15; --i) {
            if (units[i].committed) {
                if (units[i].on_hours >= units[i].min_up_hr) {
                    units[i].committed = 0;
                    units[i].off_hours = 0;
                    units[i].p_gen_mw = 0.0;
                    cap_online -= units[i].p_max_mw;
                } else {
                    min_up_bind++;
                }
            }
        }

        /* Economic dispatch with ramp limits */
        double dispatched = 0.0;
        int cur_comm = 0;
        for (int i = 0; i < nu; ++i) {
            if (!units[i].committed) {
                units[i].off_hours++;
                continue;
            }
            cur_comm++;
            units[i].on_hours++;
            double target = units[i].p_min_mw + (units[i].p_max_mw - units[i].p_min_mw) *
                            ph_clamp_f64((net_load - dispatched) / (cap_online + 1.0), 0.1, 1.0);
            double lo = units[i].p_gen_mw - units[i].ramp_mw_hr;
            double hi = units[i].p_gen_mw + units[i].ramp_mw_hr;
            if (lo < units[i].p_min_mw) lo = units[i].p_min_mw;
            if (hi > units[i].p_max_mw) hi = units[i].p_max_mw;
            if (target > hi) {
                ramp_viol += (target - hi) / units[i].p_max_mw;
                target = hi;
            } else if (target < lo) {
                target = lo;
            }
            units[i].p_gen_mw = target;
            dispatched += target;

            double mc = units[i].ihr_a + units[i].ihr_b * target;
            total_cost += target * mc;
            double head = units[i].p_max_mw - target;
            if (reg->ecosystems[units[i].eco_id].freq_inertia_bps >= 6000) {
                spin_res += head;
            } else {
                non_spin_res += head;
            }
        }
        if (cur_comm > max_committed) max_committed = cur_comm;
    }

    out->total_commitment_cost = total_cost;
    out->startup_cost_total = total_startup;
    out->spinning_reserve_mw = spin_res / 24.0;
    out->non_spinning_reserve_mw = non_spin_res / 24.0;
    out->ramp_violations = ramp_viol;
    out->min_up_down_binding_pct = (double)min_up_bind / (double)(24 * (nu > 0 ? nu : 1)) * 100.0;
    out->hydro_thermal_coord_idx = ph_clamp_f64(dp->hydro_mult * 0.6 + 0.4 * ps->reserve_margin, 0.1, 1.2);
    out->committed_units = max_committed * 12;
}
