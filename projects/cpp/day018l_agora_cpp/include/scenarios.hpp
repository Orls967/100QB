#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace agora {

inline constexpr std::size_t kNumDisruptions = 10;
inline constexpr std::size_t kNumFootRegimes = 9;
inline constexpr std::size_t kNumPermitRegimes = 5;
inline constexpr std::size_t kNumCapLevels = 4;
inline constexpr std::size_t kNumRules = 6;
inline constexpr std::size_t kNumPolicies = 9;
inline constexpr std::size_t kTotalScenarios =
    kNumDisruptions * kNumFootRegimes * kNumPermitRegimes * kNumCapLevels * kNumRules * kNumPolicies; // 97200

struct CapacitySpec {
    int64_t total_slots;
    int64_t lane_cap;
    int64_t patrol_cap;
    int64_t init_vacant_slots;
    int64_t init_browsing_cust;
    int64_t init_valid_permits;
};

struct ScenarioConfig {
    std::size_t scenario_id;
    std::size_t crn_base_id;
    std::size_t disruption;
    std::size_t foot_regime;
    std::size_t permit_regime;
    std::size_t cap_level;
    std::size_t rule;
    std::size_t policy;
    bool is_sentinel;
};

const char* DisruptionName(std::size_t idx);
const char* FootRegimeName(std::size_t idx);
const char* PermitRegimeName(std::size_t idx);
const char* CapLevelName(std::size_t idx);
const char* RuleName(std::size_t idx);
const char* PolicyName(std::size_t idx);

CapacitySpec GetCapacitySpec(std::size_t cap_level);
ScenarioConfig DecodeScenario(std::size_t scenario_id);
uint64_t CrnSeed(std::size_t crn_base_id);
std::vector<std::size_t> BuildSmallGrid();

} // namespace agora
