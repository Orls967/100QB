#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    double inertia_mw_s;
    double damping_mw_hz;
    double line_r_pu;
    double line_x_pu;
    double v_mag_pu;
    double q_reserve_mvar;
} BusPhysState;

static void init_bus_physics(const PhRegistry *reg, const PhGridCapRegime *kr,
                             const PhDisruptionProfile *dp, const PhMixRegime *mr,
                             const PhPolicySpec *ps, BusPhysState buses[PH_NUM_ECOSYSTEMS]) {
    double vre_frac = (double)mr->vre_share_pct / 100.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        double cap = (double)er->base_capacity_mw;
        double h_pu = (double)er->freq_inertia_bps / 1000.0;
        if (er->category == ECO_CAT_VRE) {
            h_pu *= (1.0 - 0.55 * vre_frac) + 0.35 * ps->storage_boost;
        }
        buses[e].inertia_mw_s = cap * h_pu;
        buses[e].damping_mw_hz = cap * 0.015 * (1.0 + 0.4 * ps->dr_peak_shave);
        buses[e].line_r_pu = ((double)er->line_loss_bps / 10000.0) * (1.0 - (double)kr->loss_relief_bps / 1000.0);
        buses[e].line_x_pu = buses[e].line_r_pu * 4.5 + 0.02;
        buses[e].v_mag_pu = 1.0 - 0.025 * (dp->demand_mult - 1.0) + 0.015 * ps->nodal_relief;
        buses[e].q_reserve_mvar = cap * 0.32 * (1.0 + 0.25 * ps->reserve_margin);
    }
}

static void integrate_swing_nadir(const BusPhysState buses[PH_NUM_ECOSYSTEMS], double contingency_mw,
                                  const PhPolicySpec *ps, double *out_nadir_hz,
                                  double *out_rocof, double *out_inertia_sec) {
    double tot_h_mw_s = 0.0;
    double tot_damp = 0.0;
    double tot_base = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        tot_h_mw_s += buses[e].inertia_mw_s;
        tot_damp += buses[e].damping_mw_hz;
        tot_base += 450.0;
    }
    double h_sys = tot_h_mw_s / (tot_base > 1.0 ? tot_base : 1.0);
    if (h_sys < 1.2) h_sys = 1.2;

    double rocof_0 = (contingency_mw / (2.0 * h_sys * tot_base)) * 50.0;
    double df = 0.0;
    double nadir = 50.0;
    const double dt = 0.05;
    double p_gov = 0.0;
    double gov_cap = contingency_mw * (0.95 + 0.35 * ps->storage_boost + 0.25 * ps->reserve_margin);

    for (int t = 0; t < 200; ++t) {
        double p_target = ph_clamp_f64(-df * (tot_base * 0.18), -gov_cap, gov_cap);
        p_gov += (p_target - p_gov) * (dt / 0.85);
        double net_p = p_gov - contingency_mw - tot_damp * df;
        df += (net_p / tot_base) * (50.0 / (2.0 * h_sys)) * dt;
        double f = 50.0 + df;
        if (f < nadir) nadir = f;
    }

    *out_inertia_sec = h_sys;
    *out_rocof = rocof_0;
    *out_nadir_hz = ph_clamp_f64(nadir, 47.5, 50.0);
}

static double eval_reactive_voltage_stability(const BusPhysState buses[PH_NUM_ECOSYSTEMS],
                                              const PhDisruptionProfile *dp) {
    double min_v = 1.05;
    double sum_q_margin = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        double v = buses[e].v_mag_pu - 0.03 * buses[e].line_x_pu * dp->demand_mult;
        if (v < min_v) min_v = v;
        sum_q_margin += buses[e].q_reserve_mvar;
    }
    return ph_clamp_f64(min_v * (sum_q_margin / 5000.0 > 1.0 ? 1.0 : 0.95), 0.75, 1.05);
}

void ph_grid_physics_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int k, int p,
                          PhGridPhysicsMetrics *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhGridCapRegime *kr = &mt->caps[k];
    const PhPolicySpec *ps = &mt->policies[p];

    BusPhysState buses[PH_NUM_ECOSYSTEMS];
    init_bus_physics(reg, kr, dp, mr, ps, buses);

    double contingency_mw = 420.0 * dp->outage_mult;
    integrate_swing_nadir(buses, contingency_mw, ps,
                          &out->nadir_freq_hz, &out->rocof_hz_per_sec, &out->system_inertia_sec);

    double sum_loss = 0.0;
    int black_start_cnt = 0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        sum_loss += buses[e].line_r_pu * 100.0;
        if (e == 38 || e == 5 || e == 6 || e == 3) black_start_cnt++;
    }
    double v_stab = eval_reactive_voltage_stability(buses, dp);

    out->total_line_loss_pct = (sum_loss / (double)PH_NUM_ECOSYSTEMS) *
                               (1.0 - 0.15 * ps->interconnector_coord);
    out->hv_congestion_pct = (18.0 * dp->demand_mult / kr->cap_mult * (1.0 - 0.35 * ps->nodal_relief)) /
                             (v_stab > 0.5 ? v_stab : 1.0);
    out->black_start_readiness = 0.65 + 0.08 * (double)black_start_cnt - 0.12 * dp->cyber_noise;
    out->cyber_telemetry_integrity = ph_clamp_f64(1.0 - dp->cyber_noise * 0.85 + 0.10 * ps->interconnector_coord,
                                                  0.10, 1.00);
}

double ph_compute_nodal_lmp(double base_cost, double congestion_shadow, double loss_factor,
                            double nodal_relief) {
    double eff_cong = congestion_shadow * (1.0 - 0.45 * nodal_relief);
    double loss_comp = base_cost * ph_clamp_f64(loss_factor, 0.0, 0.30);
    return base_cost + loss_comp + eff_cong;
}
