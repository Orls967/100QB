#include "septic.h"

#include <math.h>

void cl_init_septic_state(cl_septic_state_t *s, int e, const cl_registry_t *reg, cl_capacity_t cap, cl_policy_t pol) {
    const cl_ecosystem_meta_t *meta = &reg->ecosystems[e];
    double mult = cl_capacity_multiplier(cap);
    int scap = (int)llround((double)meta->base_septic_cap * mult);
    if ((pol == CL_POL_3_EXTRA_BUFFER_TANKS || pol == CL_POL_8_BUNDLE_POL2_POL3) &&
        (meta->cluster_id == 0 || meta->cluster_id == 1)) {
        scap = (int)llround((double)scap * 1.35);
    }
    if (scap < 10) {
        scap = 10;
    }
    int init_w = scap / 3;
    s->eco_id = e;
    s->cluster_id = meta->cluster_id;
    s->septic_capacity = scap;
    s->stored_waste = init_w;
    s->init_stored_waste = init_w;
    s->generated_waste = 0;
    s->treated_waste = 0;
    s->overflow_waste = 0;
    s->internal_xfer_in = 0;
    s->internal_xfer_out = 0;
    s->desludge_wait_ticks = 0.0;
    s->alley_wait_ticks = 0.0;
    s->peak_fill_ratio = (double)init_w / (double)scap;
}

int cl_waste_ledger_residual(const cl_septic_state_t *s) {
    int lhs = s->init_stored_waste + s->generated_waste + s->internal_xfer_in;
    int rhs = s->treated_waste + s->overflow_waste + s->internal_xfer_out + s->stored_waste;
    return lhs - rhs;
}

double cl_dispatch_priority(cl_rule_t rule, const cl_septic_state_t *s, double flood_risk, int free_slots, cl_policy_t pol) {
    double fill = (double)s->stored_waste / (double)(s->septic_capacity + 1);
    switch (rule) {
    case CL_RULE_0_FIRST_COME:
        return 1.0 + 0.12 * (double)s->stored_waste;
    case CL_RULE_1_FULLEST_TANK_FIRST:
        return 1.4 + 2.2 * fill;
    case CL_RULE_2_FLOOD_RISK_FIRST:
        return 1.1 + 1.9 * flood_risk + 0.5 * fill;
    case CL_RULE_3_FAIR_CLUSTER_SHARE:
        return 1.8 / (1.0 + 0.08 * (double)(s->treated_waste % 12));
    case CL_RULE_4_DENSE_ALLEY_PRIORITY:
        return ((s->cluster_id == 0 || s->cluster_id == 1) ? 2.2 : 0.9) + 0.6 * fill;
    case CL_RULE_5_ADAPTIVE_DISPATCH: {
        double tariff_boost = (pol == CL_POL_1_DYNAMIC_TARIFF) ? 0.55 : 0.0;
        return 0.8 * fill + 0.05 * (double)free_slots + tariff_boost;
    }
    default:
        return 1.0;
    }
}

double cl_compute_waste_load(int t, int e, const cl_eco_profile_t *prof, cl_load_regime_t load, cl_disruption_t dis, cl_policy_t pol) {
    double base = prof->waste_gen_rate * 1.45;
    int season_tick = t % CL_SEASON_LENGTH;

    switch (load) {
    case CL_LOAD_0_LOW_STABLE:
        base *= 0.72;
        break;
    case CL_LOAD_1_MODERATE_STABLE:
        base *= 1.00;
        break;
    case CL_LOAD_2_MORNING_EVENING_PEAK:
        if (t % 12 < 4) base *= 1.65;
        break;
    case CL_LOAD_3_MONSOON_PEAK:
        if (season_tick < 105) base *= 1.45;
        break;
    case CL_LOAD_4_TRANSIENT_MIGRANT_SURGE:
        if (season_tick >= 80 && season_tick < 110) base *= 2.15;
        break;
    case CL_LOAD_5_RIGHT_TAIL_SPIKE:
        if ((t * 17 + e * 13) % 47 == 0) base *= 2.75;
        break;
    case CL_LOAD_6_WEEKLY_MARKET_WAVE:
        base *= 1.0 + 0.30 * sin(2.0 * 3.141592653589793 * (double)(t % 7) / 7.0);
        break;
    case CL_LOAD_7_SEASONAL_SHIFT: {
        int season = t / CL_SEASON_LENGTH;
        if ((season % 2 == 0 && prof->cluster_id < 5) || (season % 2 == 1 && prof->cluster_id >= 5)) {
            base *= 1.32;
        } else {
            base *= 0.82;
        }
        break;
    }
    case CL_LOAD_8_DENSE_ALLEY_CORRELATED:
        if (prof->cluster_id == 0 || prof->cluster_id == 1) base *= 1.65;
        break;
    }

    if (dis == CL_D2_SEPTIC_BACKLOG && t >= 220 && t < 260) {
        base *= 1.35;
    }
    if (pol == CL_POL_1_DYNAMIC_TARIFF && (prof->cluster_id == 0 || prof->cluster_id == 1)) {
        base *= 0.90;
    }
    return base;
}

void accumulate_and_desludge_septic(
    cl_xoshiro256pp_t *g,
    int t,
    const cl_eco_profile_t profs[CL_NUM_ECOSYSTEMS],
    cl_septic_state_t states[CL_NUM_ECOSYSTEMS],
    const double flood_risk[CL_NUM_ECOSYSTEMS],
    const int crew_avail[CL_NUM_ECOSYSTEMS],
    const cl_scenario_spec_t *sc,
    int desludged_out[CL_NUM_ECOSYSTEMS]
) {
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        cl_septic_state_t *s = &states[e];
        const cl_eco_profile_t *prof = &profs[e];

        double lam = cl_compute_waste_load(t, e, prof, sc->load, sc->disruption, sc->policy);
        int gen = cl_rng_poisson(g, lam);
        s->generated_waste += gen;
        s->stored_waste += gen;

        /* Desludging throughput based on crew slots, priority, and disruptions */
        double prio = cl_dispatch_priority(sc->rule, s, flood_risk[e], crew_avail[e], sc->policy);
        int desludge_cap = crew_avail[e] / 4 + 1;
        if (prio > 1.8) {
            desludge_cap += 1;
        }
        if (sc->disruption == CL_D2_SEPTIC_BACKLOG && t >= 220 && t < 260) {
            desludge_cap = (desludge_cap * 2) / 5;
            if (desludge_cap < 1) desludge_cap = 1;
        }
        if (sc->disruption == CL_D5_FLEET_FUEL_SHORTAGE && t >= 210 && t < 420) {
            desludge_cap = (desludge_cap * 3) / 5;
        }
        if (sc->disruption == CL_D8_ALLEY_FLOOD_CUT && t >= 420 && t < 630 && (s->cluster_id == 0 || s->cluster_id == 1)) {
            desludge_cap = (desludge_cap * 2) / 5;
        }

        if (sc->policy == CL_POL_2_SCHEDULED_DESLUDGE || sc->policy == CL_POL_8_BUNDLE_POL2_POL3) {
            desludge_cap += 1;
        }
        if (sc->policy == CL_POL_5_PREBOOK_DESLUDGE) {
            desludge_cap += 2;
        }
        if (sc->policy == CL_POL_4_FLEET_PUMP_EXPANSION) {
            desludge_cap += 1;
        }

        int treated = (s->stored_waste < desludge_cap) ? s->stored_waste : desludge_cap;
        if (treated < 0) treated = 0;
        s->stored_waste -= treated;
        s->treated_waste += treated;
        desludged_out[e] = treated;

        /* Overflow if stored_waste exceeds septic_capacity */
        if (s->stored_waste > s->septic_capacity) {
            int ov = s->stored_waste - s->septic_capacity;
            s->stored_waste -= ov;
            s->overflow_waste += ov;
        }

        double fill = (double)s->stored_waste / (double)s->septic_capacity;
        if (fill > s->peak_fill_ratio) {
            s->peak_fill_ratio = fill;
        }

        double wait_scale = (sc->policy == CL_POL_5_PREBOOK_DESLUDGE) ? 0.62 : 1.0;
        if (sc->policy == CL_POL_1_DYNAMIC_TARIFF && (s->cluster_id == 0 || s->cluster_id == 1)) {
            wait_scale *= 1.18;
        }
        s->desludge_wait_ticks += (double)s->stored_waste * wait_scale;

        if (s->cluster_id == 0 || s->cluster_id == 1) {
            double alley_scale = 1.0;
            if (sc->policy == CL_POL_2_SCHEDULED_DESLUDGE || sc->policy == CL_POL_8_BUNDLE_POL2_POL3) {
                alley_scale = 2.45; /* Scheduled routine delays emergency dense-alley calls */
            } else if (sc->policy == CL_POL_6_DENSE_ALLEY_PRIORITY) {
                alley_scale = 0.65;
            }
            s->alley_wait_ticks += (double)s->stored_waste * alley_scale;
        }
    }

    /* Internal waste transfer to treatment/transfer stations (zero-sum) */
    for (int e = 0; e < CL_NUM_ECOSYSTEMS - 1; ++e) {
        cl_septic_state_t *src = &states[e];
        cl_septic_state_t *dst = &states[e + 1];
        if (src->stored_waste > (src->septic_capacity * 3) / 4 &&
            dst->stored_waste + 2 < dst->septic_capacity) {
            src->stored_waste -= 2;
            src->internal_xfer_out += 2;
            dst->stored_waste += 2;
            dst->internal_xfer_in += 2;
        }
    }
}
