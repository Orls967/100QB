#include "water.h"

#include <math.h>

void cl_init_water_state(cl_water_state_t *w, int e, const cl_registry_t *reg, cl_capacity_t cap) {
    const cl_ecosystem_meta_t *meta = &reg->ecosystems[e];
    double mult = cl_capacity_multiplier(cap);
    int wcap = (int)llround((double)meta->base_water_stock * mult * 1.4);
    if (wcap < 8) wcap = 8;
    int init_s = wcap / 2;
    w->eco_id = e;
    w->cluster_id = meta->cluster_id;
    w->water_capacity = wcap;
    w->water_stock = init_s;
    w->init_water_stock = init_s;
    w->supplied_water = 0;
    w->dispensed_water = 0;
    w->contaminated_lost_water = 0;
    w->unmet_water_demand = 0;
}

int cl_water_ledger_residual(const cl_water_state_t *w) {
    int lhs = w->init_water_stock + w->supplied_water;
    int rhs = w->dispensed_water + w->contaminated_lost_water + w->water_stock;
    return lhs - rhs;
}

void allocate_water_supply(
    cl_xoshiro256pp_t *g,
    int t,
    const cl_eco_profile_t profs[CL_NUM_ECOSYSTEMS],
    cl_water_state_t states[CL_NUM_ECOSYSTEMS],
    const double flood_risk[CL_NUM_ECOSYSTEMS],
    const cl_scenario_spec_t *sc
) {
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        cl_water_state_t *w = &states[e];
        const cl_eco_profile_t *prof = &profs[e];

        double sup_rate = prof->water_demand_rate * 0.95;
        if (sc->disruption == CL_D7_DRY_SEASON_WATER_DROP && t >= 100 && t < 130) {
            sup_rate *= 0.45;
        }
        int room = w->water_capacity - w->water_stock;
        if (room < 0) room = 0;
        int sup = (int)llround(sup_rate * (0.90 + 0.20 * cl_rng_double(g)));
        if (sup > room) sup = room;
        if (sup < 0) sup = 0;
        w->water_stock += sup;
        w->supplied_water += sup;

        /* Contamination loss driven by flood risk & D4/D9 */
        double contam_prob = flood_risk[e] * 0.25;
        if ((sc->disruption == CL_D4_KIOSK_CONTAMINATION && t >= 210 && t < 420 && (w->cluster_id == 2 || w->cluster_id == 3)) ||
            (sc->disruption == CL_D9_COMPOUND_FLOOD_CONTAM && t >= 210 && t < 260)) {
            contam_prob += 0.22;
        }
        if (sc->policy == CL_POL_3_EXTRA_BUFFER_TANKS || sc->policy == CL_POL_8_BUNDLE_POL2_POL3) {
            contam_prob *= 0.72;
        }
        if (contam_prob > 0.65) contam_prob = 0.65;

        int lost = (int)floor((double)w->water_stock * contam_prob * 0.35);
        if (lost > w->water_stock) lost = w->water_stock;
        if (lost < 0) lost = 0;
        w->water_stock -= lost;
        w->contaminated_lost_water += lost;

        /* Dispense water to kiosk & standpipe demand */
        double dem_lam = prof->water_demand_rate * 0.75;
        if (sc->policy == CL_POL_7_VOUCHER_SUBSIDY) {
            dem_lam *= (w->cluster_id % 2 == 0) ? 1.18 : 1.04;
        }
        int dem = cl_rng_poisson(g, dem_lam);
        int disp = (dem < w->water_stock) ? dem : w->water_stock;
        if (disp < 0) disp = 0;
        w->water_stock -= disp;
        w->dispensed_water += disp;
        if (dem > disp) {
            w->unmet_water_demand += (dem - disp);
        }
    }
}
