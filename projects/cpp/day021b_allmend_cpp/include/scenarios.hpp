#pragma once
#include <cstdint>
#include <vector>

namespace allmend {

constexpr int NUM_DISRUPTIONS = 10;
constexpr int NUM_GRAZ_REGIMES = 9;
constexpr int NUM_GROW_REGIMES = 5;
constexpr int NUM_CAPACITIES = 4;
constexpr int NUM_RULES = 6;
constexpr int NUM_POLICIES = 9;
constexpr int TOTAL_SCENARIOS =
    NUM_DISRUPTIONS * NUM_GRAZ_REGIMES * NUM_GROW_REGIMES * NUM_CAPACITIES * NUM_RULES * NUM_POLICIES; // 97,200
constexpr int NUM_TICKS = 630;
constexpr int CYCLE_TICKS = 210;
constexpr int SUMMER_TICKS = 120;

struct ScenarioSpec {
    int id;
    uint8_t disruption;
    uint8_t graz_regime;
    uint8_t grow_regime;
    uint8_t capacity;
    uint8_t rule;
    uint8_t policy;
    bool is_placebo;
    uint8_t replicate;
    uint64_t base_seed;
};

ScenarioSpec decode_scenario(int id);
std::vector<ScenarioSpec> small_grid();
std::vector<ScenarioSpec> sentinel_cells();
const char* policy_name(int pol);

} // namespace allmend
