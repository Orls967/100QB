#pragma once
#include "config.hpp"
#include "dep_graph.hpp"
#include "interaction.hpp"
#include "registry.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace fed {

struct ScenarioParams {
    int sc_num = 0;
    std::string scenario_id;
    int vuln_class = 0;      // 0..7
    int impact_level = 0;    // 0..4
    int disc_policy = 0;     // 0..3
    int patch_cap = 0;       // 0..3
    int interop_regime = 0;  // 0..3
    int lag_profile = 0;     // 0..7
    int policy_id = 0;       // 0..7 (derived or explicit for CRN/policy comparison)
    uint64_t seed = 0;
};

struct ScenarioResult {
    int sc_num = 0;
    std::string scenario_id;
    int vuln_class = 0;
    int impact_level = 0;
    int disc_policy = 0;
    int patch_cap = 0;
    int interop_regime = 0;
    int lag_profile = 0;
    int policy_id = 0;

    // General metrics (fixed-point FP_SCALE = 10000)
    int64_t exposure_duration_fp = 0;
    int64_t disclosure_time_fp = 0;
    int64_t patch_avail_time_fp = 0;
    int64_t patch_prod_time_fp = 0;
    int affected_entities = 0;
    int transitive_vuln_deps = 0;
    int64_t false_positive_rate_fp = 0;
    int blocked_artifacts = 0;
    int64_t availability_fp = FP_SCALE;
    int64_t downtime_fp = 0;
    int64_t cost_fp = 0;
    int64_t max_role_load_fp = 0;

    // 7 Ecosystem-specific metrics
    int64_t e0_patch_avail_step_fp = 0;
    int64_t e1_yank_update_step_fp = 0;
    int64_t e2_held_artifacts_fp = 0;
    int64_t e3_transitive_exposed_fp = 0;
    int64_t e4_images_revoked_fp = 0;
    int64_t e5_detect_step_fp = 0;
    int64_t e6_prod_exposure_fp = 0;

    // Extra ecosystem benchmarks
    int64_t e2_repro_build_rate_fp = FP_SCALE;
    int64_t e3_safe_adopt_rate_fp = FP_SCALE;
    int64_t e4_sig_valid_rate_fp = FP_SCALE;
    int64_t e5_precision_fp = FP_SCALE;
    int64_t e6_patch_rate_fp = FP_SCALE;

    // All-pairs audit
    int directed_pairs_covered = 0;
    int missing_pairs = 0;
    int self_pairs = 0;
    uint64_t total_interactions = 0;
    uint64_t interaction_digest_u64 = 0;
};

ScenarioResult simulate_scenario(
    const ScenarioParams& params,
    const Registry& reg,
    const DepGraph& graph,
    std::vector<InteractionEvent>* trace_out = nullptr);

} // namespace fed
