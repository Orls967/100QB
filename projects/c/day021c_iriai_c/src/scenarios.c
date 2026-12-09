#include "scenarios.h"

const char* iriai_policy_name(int pol) {
    static const char* names[IRIAI_NUM_POLICIES] = {
        "POL_0_Control",
        "POL_1_DynamicQuotaLevy",
        "POL_2_StrictRegenRotation",
        "POL_3_BambooAndDepotReserve",
        "POL_4_ExpandOutpostsTowers",
        "POL_5_PrebookPermit",
        "POL_6_SmallHearthPriority",
        "POL_7_EfficientStoveSubsidy",
        "POL_8_PackagePOL2POL3"
    };
    if (pol < 0 || pol >= IRIAI_NUM_POLICIES) return "POL_UNKNOWN";
    return names[pol];
}

IriaiScenarioSpec iriai_decode_scenario(int id) {
    int rem = id;
    uint8_t pol = (uint8_t)(rem % IRIAI_NUM_POLICIES); rem /= IRIAI_NUM_POLICIES;
    uint8_t rule = (uint8_t)(rem % IRIAI_NUM_RULES); rem /= IRIAI_NUM_RULES;
    uint8_t cap = (uint8_t)(rem % IRIAI_NUM_CAPACITIES); rem /= IRIAI_NUM_CAPACITIES;
    uint8_t regen = (uint8_t)(rem % IRIAI_NUM_REGEN_REGIMES); rem /= IRIAI_NUM_REGEN_REGIMES;
    uint8_t fuel = (uint8_t)(rem % IRIAI_NUM_FUEL_REGIMES); rem /= IRIAI_NUM_FUEL_REGIMES;
    uint8_t disr = (uint8_t)(rem % IRIAI_NUM_DISRUPTIONS);

    uint64_t cell_id = (uint64_t)(id / IRIAI_NUM_POLICIES);
    uint64_t base_tag = 0x21c09720ULL;
    uint64_t seed = base_tag * 6364136223846793005ULL + cell_id * 1442695040888963407ULL + 1ULL;

    IriaiScenarioSpec sc = {id, disr, fuel, regen, cap, rule, pol, 0, 0, seed};
    return sc;
}

int iriai_small_grid(IriaiScenarioSpec* out, int max_n) {
    int idx = 0;
    for (int d = 0; d < IRIAI_NUM_DISRUPTIONS; ++d) {
        for (int c = 0; c < 2; ++c) {
            uint8_t fuel = (uint8_t)((d * 3 + c * 2) % IRIAI_NUM_FUEL_REGIMES);
            uint8_t regen = (uint8_t)((d + c * 2) % IRIAI_NUM_REGEN_REGIMES);
            uint8_t cap = (uint8_t)((c + d) % IRIAI_NUM_CAPACITIES);
            uint8_t rule = (uint8_t)((d + c) % IRIAI_NUM_RULES);
            uint64_t cell_seed = 0x21c05001ULL + (uint64_t)(d * 10 + c) * 0x9e3779b97f4a7c15ULL;
            for (int p = 0; p < IRIAI_NUM_POLICIES; ++p) {
                if (idx >= max_n) return idx;
                out[idx] = (IriaiScenarioSpec){
                    idx, (uint8_t)d, fuel, regen, cap, rule, (uint8_t)p, 0, 0, cell_seed
                };
                ++idx;
            }
        }
    }
    return idx;
}

int iriai_sentinel_cells(IriaiScenarioSpec* out, int max_n) {
    int idx = 0;
    for (int cell = 0; cell < 40; ++cell) {
        int d = cell % IRIAI_NUM_DISRUPTIONS;
        int f = (cell * 3 + 1) % IRIAI_NUM_FUEL_REGIMES;
        int rg = (cell * 2 + 1) % IRIAI_NUM_REGEN_REGIMES;
        int cp = (cell / 10) % IRIAI_NUM_CAPACITIES;
        int rl = cell % IRIAI_NUM_RULES;
        int base_id = ((((d * IRIAI_NUM_FUEL_REGIMES + f) * IRIAI_NUM_REGEN_REGIMES + rg) *
                        IRIAI_NUM_CAPACITIES + cp) * IRIAI_NUM_RULES) + rl;
        for (int p = 0; p < IRIAI_NUM_POLICIES; ++p) {
            if (idx >= max_n) return idx;
            IriaiScenarioSpec sc = iriai_decode_scenario(base_id * IRIAI_NUM_POLICIES + p);
            sc.replicate = (uint8_t)cell;
            out[idx++] = sc;
        }
    }
    return idx;
}
