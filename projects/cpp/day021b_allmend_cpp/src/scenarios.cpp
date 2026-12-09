#include "scenarios.hpp"

namespace allmend {

const char* policy_name(int pol) {
    static const char* names[NUM_POLICIES] = {
        "POL_0_Control",
        "POL_1_DynamicFee",
        "POL_2_StrictRestRotation",
        "POL_3_WaterAndReserve",
        "POL_4_ExpandPatrol",
        "POL_5_PrebookPermit",
        "POL_6_SmallFlockPriority",
        "POL_7_WinterHaySubsidy",
        "POL_8_PackagePOL2POL3"
    };
    if (pol < 0 || pol >= NUM_POLICIES) return "POL_UNKNOWN";
    return names[pol];
}

ScenarioSpec decode_scenario(int id) {
    int rem = id;
    uint8_t pol = static_cast<uint8_t>(rem % NUM_POLICIES);
    rem /= NUM_POLICIES;
    uint8_t rule = static_cast<uint8_t>(rem % NUM_RULES);
    rem /= NUM_RULES;
    uint8_t cap = static_cast<uint8_t>(rem % NUM_CAPACITIES);
    rem /= NUM_CAPACITIES;
    uint8_t grow = static_cast<uint8_t>(rem % NUM_GROW_REGIMES);
    rem /= NUM_GROW_REGIMES;
    uint8_t graz = static_cast<uint8_t>(rem % NUM_GRAZ_REGIMES);
    rem /= NUM_GRAZ_REGIMES;
    uint8_t disr = static_cast<uint8_t>(rem % NUM_DISRUPTIONS);

    uint64_t cell_id = static_cast<uint64_t>(id / NUM_POLICIES);
    uint64_t base_tag = 0x21b09720ULL;
    uint64_t seed = base_tag * 6364136223846793005ULL + cell_id * 1442695040888963407ULL + 1ULL;

    return {id, disr, graz, grow, cap, rule, pol, false, 0, seed};
}

std::vector<ScenarioSpec> small_grid() {
    std::vector<ScenarioSpec> out;
    out.reserve(180);
    int idx = 0;
    for (int d = 0; d < NUM_DISRUPTIONS; ++d) {
        for (int c = 0; c < 2; ++c) {
            uint8_t graz = static_cast<uint8_t>((d * 3 + c * 2) % NUM_GRAZ_REGIMES);
            uint8_t grow = static_cast<uint8_t>((d + c * 2) % NUM_GROW_REGIMES);
            uint8_t cap = static_cast<uint8_t>((c + d) % NUM_CAPACITIES);
            uint8_t rule = static_cast<uint8_t>((d + c) % NUM_RULES);
            uint64_t cell_seed = 0x21b05001ULL + static_cast<uint64_t>(d * 10 + c) * 0x9e3779b97f4a7c15ULL;
            for (int p = 0; p < NUM_POLICIES; ++p) {
                out.push_back({idx, static_cast<uint8_t>(d), graz, grow, cap, rule,
                               static_cast<uint8_t>(p), false, 0, cell_seed});
                ++idx;
            }
        }
    }
    return out;
}

std::vector<ScenarioSpec> sentinel_cells() {
    std::vector<ScenarioSpec> out;
    out.reserve(40 * NUM_POLICIES);
    for (int cell = 0; cell < 40; ++cell) {
        int d = cell % NUM_DISRUPTIONS;
        int g = (cell * 3 + 1) % NUM_GRAZ_REGIMES;
        int w = (cell * 2 + 1) % NUM_GROW_REGIMES;
        int cp = (cell / 10) % NUM_CAPACITIES;
        int rl = cell % NUM_RULES;
        int base_id = ((((d * NUM_GRAZ_REGIMES + g) * NUM_GROW_REGIMES + w) * NUM_CAPACITIES + cp) * NUM_RULES) + rl;
        for (int p = 0; p < NUM_POLICIES; ++p) {
            auto sc = decode_scenario(base_id * NUM_POLICIES + p);
            sc.replicate = static_cast<uint8_t>(cell);
            out.push_back(sc);
        }
    }
    return out;
}

} // namespace allmend
