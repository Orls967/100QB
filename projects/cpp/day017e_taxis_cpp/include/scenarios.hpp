#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace taxis {

constexpr int kNumDisruptions = 10;
constexpr int kNumDemands = 9;
constexpr int kNumDelays = 5;
constexpr int kNumCaps = 4;
constexpr int kNumRules = 6;
constexpr int kNumPolicies = 9;
constexpr int kTotalScenarios = kNumDisruptions * kNumDemands * kNumDelays * kNumCaps * kNumRules * kNumPolicies; // 97,200

struct PolicyConfig {
    uint8_t policy_id = 0;
    bool hub_spare_trainsets = false;   // POL_1
    bool schedule_time_buffer = false;  // POL_2
    bool hold_for_connections = false;  // POL_3
    bool express_priority = false;      // POL_4
    bool relief_crew_pool = false;      // POL_5
    bool freight_slot_window = false;   // POL_6
    bool short_turn_affected = false;   // POL_7
    bool is_placebo = false;
};

struct ScenarioSpec {
    uint32_t id = 0;
    uint8_t disruption = 0;
    uint8_t demand_regime = 0;
    uint8_t delay_regime = 0;
    uint8_t cap_level = 0;
    uint8_t rule = 0;
    uint8_t policy = 0;
    uint64_t seed = 0;
    bool is_sentinel = false;

    uint64_t crn_key() const;
    std::string label() const;
};

extern const std::array<const char*, kNumDisruptions> kDisruptionNames;
extern const std::array<const char*, kNumDemands> kDemandNames;
extern const std::array<const char*, kNumDelays> kDelayNames;
extern const std::array<const char*, kNumCaps> kCapNames;
extern const std::array<const char*, kNumRules> kRuleNames;
extern const std::array<const char*, kNumPolicies> kPolicyNames;

PolicyConfig config_for_policy(uint8_t pol);
std::vector<ScenarioSpec> build_full_grid();
std::vector<ScenarioSpec> build_small_grid();

} // namespace taxis
