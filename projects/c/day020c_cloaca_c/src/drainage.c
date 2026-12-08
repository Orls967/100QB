#include "drainage.h"

#include <math.h>

void cl_init_drain_state(cl_drain_state_t *d, int e, const cl_registry_t *reg, cl_capacity_t cap, cl_policy_t pol) {
    const cl_ecosystem_meta_t *meta = &reg->ecosystems[e];
    double mult = cl_capacity_multiplier(cap);
    int dcap = (int)llround((double)meta->base_drain_cap * mult);
    if (pol == CL_POL_4_FLEET_PUMP_EXPANSION) {
        dcap = (int)llround((double)dcap * 1.38);
    }
    if (dcap < 6) dcap = 6;
    d->eco_id = e;
    d->cluster_id = meta->cluster_id;
    d->drain_capacity = dcap;
    d->blockage_ratio = 0.08 + 0.02 * (double)(e % 5);
    d->flood_depth = 0.0;
    d->flood_wait_ticks = 0.0;
    d->contamination_risk = 0.02;
}

double cl_compute_rainfall(int t, int e, int cluster_id, cl_rain_regime_t rain, cl_disruption_t dis) {
    int season_tick = t % CL_SEASON_LENGTH;
    double r = 6.0;
    switch (rain) {
    case CL_RAIN_0_DRY_STABLE:
        r = 3.2;
        break;
    case CL_RAIN_1_MODERATE_STABLE:
        r = 6.5;
        break;
    case CL_RAIN_2_SEASONAL_PERIODIC:
        r = 6.5 * (1.0 + 0.65 * sin(2.0 * 3.141592653589793 * (double)season_tick / (double)CL_SEASON_LENGTH));
        break;
    case CL_RAIN_3_HEAVY_TAIL_STORMS:
        r = ((t * 19 + e * 7) % 43 == 0) ? 24.0 : 5.5;
        break;
    case CL_RAIN_4_LOWLAND_CORRELATED_EXTREME:
        r = (cluster_id == 2 || cluster_id == 3) ? 14.5 : 5.8;
        break;
    }
    if ((dis == CL_D1_MONSOON_DELUGE && t >= 140 && t < 190) ||
        (dis == CL_D9_COMPOUND_FLOOD_CONTAM && t >= 210 && t < 260)) {
        r *= 2.15;
    }
    return r;
}

void route_drainage_and_flood(
    cl_xoshiro256pp_t *g,
    int t,
    const cl_eco_profile_t profs[CL_NUM_ECOSYSTEMS],
    cl_drain_state_t states[CL_NUM_ECOSYSTEMS],
    const cl_scenario_spec_t *sc,
    double flood_risk_out[CL_NUM_ECOSYSTEMS]
) {
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        cl_drain_state_t *d = &states[e];
        const cl_eco_profile_t *prof = &profs[e];

        /* Blockage accumulation via Beta(alpha, beta) */
        double blk_inc = cl_rng_beta(g, prof->blockage_alpha, prof->blockage_beta) * 0.10;
        if ((sc->disruption == CL_D3_DRAIN_BLOCKAGE && t >= 180 && t < 220 && (d->cluster_id == 2 || d->cluster_id == 3)) ||
            (sc->disruption == CL_D9_COMPOUND_FLOOD_CONTAM && t >= 210 && t < 260)) {
            blk_inc *= 2.4;
        }
        double clear_rate = (sc->policy == CL_POL_4_FLEET_PUMP_EXPANSION) ? 0.08 : 0.03;
        d->blockage_ratio = d->blockage_ratio + blk_inc - clear_rate;
        if (d->blockage_ratio < 0.02) d->blockage_ratio = 0.02;
        if (d->blockage_ratio > 0.85) d->blockage_ratio = 0.85;

        /* Pump failure via Weibull hazard */
        double pump_wb = cl_rng_weibull(g, prof->pump_weibull_k, prof->pump_weibull_scale);
        double pump_eff = (pump_wb > 25.0) ? 1.0 : 0.65;
        if (sc->disruption == CL_D6_PUMP_FAILURE && t >= 300 && t < 330 && (d->cluster_id == 2 || d->cluster_id == 3)) {
            pump_eff *= 0.35;
        }
        if (sc->policy == CL_POL_4_FLEET_PUMP_EXPANSION) {
            pump_eff *= 1.25;
        }

        double eff_cap = (double)d->drain_capacity * (1.0 - d->blockage_ratio) * pump_eff;
        double rain_flow = cl_compute_rainfall(t, e, d->cluster_id, sc->rain, sc->disruption);

        if (rain_flow > eff_cap) {
            d->flood_depth += (rain_flow - eff_cap) * 0.45;
        } else {
            double drain_down = (eff_cap - rain_flow) * 0.55;
            d->flood_depth -= drain_down;
            if (d->flood_depth < 0.0) d->flood_depth = 0.0;
        }

        double wait_scale = (sc->policy == CL_POL_4_FLEET_PUMP_EXPANSION) ? 0.42 : 1.0;
        d->flood_wait_ticks += d->flood_depth * wait_scale;

        double risk = d->flood_depth / (d->flood_depth + 12.0);
        if (d->cluster_id == 2 || d->cluster_id == 3) {
            risk *= 1.35;
        }
        if (sc->policy == CL_POL_3_EXTRA_BUFFER_TANKS || sc->policy == CL_POL_8_BUNDLE_POL2_POL3) {
            risk *= 0.78;
        }
        if (risk > 0.95) risk = 0.95;
        d->contamination_risk = risk;
        flood_risk_out[e] = risk;
    }
}
