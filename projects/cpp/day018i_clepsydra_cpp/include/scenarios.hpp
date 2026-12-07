#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace clepsydra {

inline constexpr std::size_t NUM_DISRUPTIONS = 10;
inline constexpr std::size_t NUM_DEMAND_REGIMES = 9;
inline constexpr std::size_t NUM_ENERGY_REGIMES = 5;
inline constexpr std::size_t NUM_CAP_LEVELS = 4;
inline constexpr std::size_t NUM_RULES = 6;
inline constexpr std::size_t NUM_POLICIES = 9;
inline constexpr std::size_t TOTAL_SCENARIOS =
    NUM_DISRUPTIONS * NUM_DEMAND_REGIMES * NUM_ENERGY_REGIMES * NUM_CAP_LEVELS * NUM_RULES * NUM_POLICIES;

struct CapacitySpec {
    std::int64_t desal_cap;
    std::int64_t tank_cap;
    std::int64_t outfall_cap;
    std::int64_t battery_cap;
    std::int64_t reuse_cap;
};

struct ScenarioParams {
    std::size_t scenario_id;
    std::size_t disruption;
    std::size_t demand_regime;
    std::size_t energy_regime;
    std::size_t cap_level;
    std::size_t rule;
    std::size_t policy;
    std::size_t crn_base_id;
    bool is_sentinel;
};

ScenarioParams decode_scenario(std::size_t scenario_id);
CapacitySpec capacity_spec(std::size_t cap_level);
std::uint64_t crn_seed(std::size_t crn_base_id);
std::vector<std::size_t> small_grid();

const char* disruption_name(std::size_t d);
const char* demand_regime_name(std::size_t d);
const char* energy_regime_name(std::size_t e);
const char* cap_level_name(std::size_t c);
const char* rule_name(std::size_t r);
const char* policy_name(std::size_t p);

} // namespace clepsydra
