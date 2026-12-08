#include "crews.h"

#include <math.h>

void cl_init_crew_state(cl_crew_state_t *c, int e, const cl_registry_t *reg, cl_capacity_t cap, cl_policy_t pol) {
    const cl_ecosystem_meta_t *meta = &reg->ecosystems[e];
    double mult = cl_capacity_multiplier(cap);
    int bslots = (int)llround((double)meta->base_crew_slots * mult);
    if (pol == CL_POL_4_FLEET_PUMP_EXPANSION) {
        bslots = (int)llround((double)bslots * 1.40);
    }
    if (pol == CL_POL_3_EXTRA_BUFFER_TANKS || pol == CL_POL_8_BUNDLE_POL2_POL3) {
        bslots = (int)llround((double)bslots * 1.18);
    }
    if (bslots < 6) bslots = 6;
    int init_f = bslots / 4;
    c->eco_id = e;
    c->cluster_id = meta->cluster_id;
    c->base_slots = bslots;
    c->free_slots = init_f;
    c->init_free_slots = init_f;
    c->opened_slots = 0;
    c->used_slots = 0;
    c->idle_lost_slots = 0;
    c->no_show_idle_slots = 0;
    c->dryseason_idle_slots = 0;
}

int cl_slot_ledger_residual(const cl_crew_state_t *c) {
    int lhs = c->init_free_slots + c->opened_slots;
    int rhs = c->used_slots + c->idle_lost_slots + c->free_slots;
    return lhs - rhs;
}

void allocate_water_and_crews(
    cl_xoshiro256pp_t *g,
    int t,
    cl_crew_state_t crew_states[CL_NUM_ECOSYSTEMS],
    const int desludged[CL_NUM_ECOSYSTEMS],
    const double flood_risk[CL_NUM_ECOSYSTEMS],
    const cl_scenario_spec_t *sc,
    int crew_avail_out[CL_NUM_ECOSYSTEMS]
) {
    int season_tick = t % CL_SEASON_LENGTH;
    int is_dry = (season_tick >= 110);

    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        cl_crew_state_t *c = &crew_states[e];

        /* Gamma-modulated crew shift opening */
        double shift_eff = 0.85 + 0.15 * cl_rng_gamma(g, 2.4, 0.25);
        int opened = (int)llround((double)c->base_slots * shift_eff);
        if (opened < 2) opened = 2;
        c->opened_slots += opened;
        c->free_slots += opened;

        /* Pre-book no-show slot loss under POL_5 (vs small baseline) */
        if (sc->policy == CL_POL_5_PREBOOK_DESLUDGE && c->free_slots > 2) {
            int ns = c->free_slots / 5;
            if (ns < 1) ns = 1;
            if (ns > c->free_slots) ns = c->free_slots;
            c->free_slots -= ns;
            c->idle_lost_slots += ns;
            c->no_show_idle_slots += ns;
        } else if (c->free_slots >= 12) {
            int base_ns = c->free_slots / 25;
            if (base_ns > 0) {
                c->free_slots -= base_ns;
                c->idle_lost_slots += base_ns;
                c->no_show_idle_slots += base_ns;
            }
        }

        int work_req = desludged[e] + (int)llround(flood_risk[e] * 8.0);
        int used = (work_req < c->free_slots) ? work_req : c->free_slots;
        if (used < 0) used = 0;
        c->free_slots -= used;
        c->used_slots += used;

        int carry_cap = c->base_slots / 4;
        if (c->free_slots > carry_cap) {
            int expired = c->free_slots - carry_cap;
            c->free_slots -= expired;
            c->idle_lost_slots += expired;
            if (is_dry) {
                c->dryseason_idle_slots += expired;
            }
        }
        crew_avail_out[e] = c->base_slots;
    }
}
