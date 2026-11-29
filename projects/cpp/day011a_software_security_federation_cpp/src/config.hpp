#pragma once
#include <array>
#include <cstdint>
#include <string>

namespace fed {

inline constexpr int NUM_ENTITIES = 256;
inline constexpr int NUM_ROLES = 78;
inline constexpr int NUM_ROLE_GROUPS = 13;
inline constexpr int ROLES_PER_GROUP = 6;
inline constexpr int NUM_ECOSYSTEMS = 7;
inline constexpr int NUM_STEPS = 144;
inline constexpr int DIRECTED_PAIRS = NUM_ENTITIES * (NUM_ENTITIES - 1); // 65,280
inline constexpr int NUM_VULN_CLASSES = 8;
inline constexpr int NUM_IMPACT_LEVELS = 5;
inline constexpr int NUM_DISC_POLICIES = 4;
inline constexpr int NUM_PATCH_CAPS = 4;
inline constexpr int NUM_INTEROP_REGIMES = 4;
inline constexpr int NUM_LAG_PROFILES = 8;
inline constexpr int NUM_SCENARIOS = 20480; // 8 * 5 * 4 * 4 * 4 * 8
inline constexpr int NUM_POLICIES = 8;
inline constexpr int NUM_SENTINELS = 32;
inline constexpr int CRN_REPS = 128;
inline constexpr int64_t FP_SCALE = 10000;

enum class EcosystemId : int {
    SourceForge = 0,
    RegistryIndex = 1,
    BuildFoundry = 2,
    DependencyGraph = 3,
    ImageHarbor = 4,
    DisclosureSentinel = 5,
    ProductionFrontline = 6
};

struct EcosystemSpec {
    int id;
    const char* code;
    const char* name;
    int entity_count;
    const char* primary_metric;
    const char* benchmark_goal;
    int64_t base_latency_fp;
    int64_t base_capacity_fp;
    int64_t base_coupling_fp;
};

struct VulnClassSpec {
    int id;
    const char* code;
    const char* name;
    int64_t severity_fp;
    int64_t stealth_fp;
    int64_t fanout_fp;
    int64_t patch_complexity_fp;
    bool zero_control;
};

struct PolicySpec {
    int id;
    const char* code;
    const char* name;
    int64_t disclosure_accel_fp;
    int64_t quarantine_strength_fp;
    int64_t reach_priority_fp;
    int64_t build_gate_fp;
    int64_t dep_clamp_fp;
    int64_t rollout_sync_fp;
    int64_t recovery_balance_fp;
    int64_t base_cost_fp;
    int64_t false_positive_risk_fp;
};

const std::array<EcosystemSpec, NUM_ECOSYSTEMS>& ecosystem_specs();
const std::array<VulnClassSpec, NUM_VULN_CLASSES>& vuln_class_specs();
const std::array<PolicySpec, NUM_POLICIES>& policy_specs();
const std::array<const char*, NUM_IMPACT_LEVELS>& impact_level_names();
const std::array<const char*, NUM_DISC_POLICIES>& disclosure_policy_names();
const std::array<const char*, NUM_PATCH_CAPS>& patch_capacity_names();
const std::array<const char*, NUM_INTEROP_REGIMES>& interop_regime_names();
const std::array<const char*, NUM_LAG_PROFILES>& lag_profile_names();

} // namespace fed
