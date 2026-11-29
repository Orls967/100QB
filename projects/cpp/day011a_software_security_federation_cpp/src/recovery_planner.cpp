#include "recovery_planner.hpp"
#include "eco_analytics.hpp"
#include <algorithm>
#include <cstdio>
#include <sstream>

namespace fed {

std::vector<RecoveryWave> plan_cross_ecosystem_recovery(
    const std::vector<ScenarioResult>& results) {

    const auto& ecos = ecosystem_specs();
    std::array<double, NUM_ECOSYSTEMS> step_sum{};
    std::array<double, NUM_ECOSYSTEMS> score_sum{};
    double n = static_cast<double>(std::max<size_t>(1, results.size()));

    for (const auto& r : results) {
        step_sum[0] += static_cast<double>(r.e0_patch_avail_step_fp) / FP_SCALE;
        step_sum[1] += static_cast<double>(r.e1_yank_update_step_fp) / FP_SCALE;
        step_sum[2] += static_cast<double>(r.patch_avail_time_fp) / FP_SCALE;
        step_sum[3] += static_cast<double>(r.patch_prod_time_fp) / FP_SCALE;
        step_sum[4] += static_cast<double>(r.patch_prod_time_fp) / FP_SCALE;
        step_sum[5] += static_cast<double>(r.e5_detect_step_fp) / FP_SCALE;
        step_sum[6] += static_cast<double>(r.patch_prod_time_fp) / FP_SCALE;

        score_sum[0] += evaluate_source_forge_readiness(r);
        score_sum[1] += evaluate_registry_index_freshness(r);
        score_sum[2] += evaluate_build_foundry_integrity(r);
        score_sum[3] += evaluate_dep_graph_resilience(r);
        score_sum[4] += evaluate_image_harbor_hygiene(r);
        score_sum[5] += evaluate_disclosure_sentinel_accuracy(r);
        score_sum[6] += evaluate_production_frontline_sla(r);
    }

    static constexpr std::array<int, NUM_ECOSYSTEMS> order{5, 0, 1, 2, 3, 4, 6};
    std::vector<RecoveryWave> waves;
    waves.reserve(NUM_ECOSYSTEMS);
    for (int w = 0; w < NUM_ECOSYSTEMS; ++w) {
        int e = order[w];
        double ms = step_sum[e] / n;
        double sc = score_sum[e] / n;
        waves.push_back({w, e, ecos[e].code, ms, sc, sc >= 0.45});
    }
    return waves;
}

std::string format_recovery_plan_csv(
    const std::vector<RecoveryWave>& waves) {

    std::ostringstream os;
    os << "wave_id,ecosystem_id,ecosystem_code,mean_step,readiness_score,converged\n";
    for (const auto& w : waves) {
        char buf[160];
        std::snprintf(buf, sizeof(buf), "%d,%d,%s,%.4f,%.4f,%s\n",
                      w.wave_id, w.ecosystem_id, w.ecosystem_code.c_str(),
                      w.mean_step, w.readiness_score, w.converged ? "true" : "false");
        os << buf;
    }
    return os.str();
}

} // namespace fed
