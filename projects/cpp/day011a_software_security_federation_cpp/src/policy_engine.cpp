#include "policy_engine.hpp"
#include <algorithm>
#include <cstdio>
#include <sstream>

namespace fed {

const std::array<PolicyDecisionWeights, NUM_POLICIES>& policy_decision_weights() {
    static const std::array<PolicyDecisionWeights, NUM_POLICIES> w{{
        {0, "P0_NoMitigation", 1000, 9999, 1000, 0, 1000, 1000, 0},
        {1, "P1_CoordinatedDisclosure", 8600, 6200, 4500, 1, 5200, 4000, 7400},
        {2, "P2_RegistryQuarantine", 5400, 2200, 6800, 2, 4100, 6500, 5200},
        {3, "P3_ReachabilityPatch", 7800, 5100, 5600, 4, 6800, 4800, 6400},
        {4, "P4_BuildProvenance", 6200, 3800, 9600, 2, 6200, 5200, 5900},
        {5, "P5_DependencyClamp", 5900, 3200, 5800, 5, 5400, 6100, 5500},
        {6, "P6_UnifiedRollout", 7400, 4400, 7200, 3, 9200, 3400, 8800},
        {7, "P7_BalancedRecovery", 8200, 4100, 8100, 4, 8600, 3100, 9200}
    }};
    return w;
}

std::vector<PolicyAuditRow> summarize_policies(
    const std::vector<ScenarioResult>& results) {

    const auto& pols = policy_specs();
    std::vector<PolicyAuditRow> out(NUM_POLICIES);
    for (int p = 0; p < NUM_POLICIES; ++p) {
        out[p].policy_id = p;
        out[p].code = pols[p].code;
    }

    for (const auto& r : results) {
        auto& row = out[r.policy_id];
        row.count += 1;
        row.mean_exposure += static_cast<double>(r.exposure_duration_fp) / FP_SCALE;
        row.mean_downtime += static_cast<double>(r.downtime_fp) / FP_SCALE;
        row.mean_availability += static_cast<double>(r.availability_fp) / FP_SCALE;
        row.mean_cost += static_cast<double>(r.cost_fp) / FP_SCALE;
        row.mean_fp_rate += static_cast<double>(r.false_positive_rate_fp) / FP_SCALE;
        row.mean_blocked += static_cast<double>(r.blocked_artifacts);
    }

    double base_exp = 1.0;
    for (int p = 0; p < NUM_POLICIES; ++p) {
        double c = std::max(1, out[p].count);
        out[p].mean_exposure /= c;
        out[p].mean_downtime /= c;
        out[p].mean_availability /= c;
        out[p].mean_cost /= c;
        out[p].mean_fp_rate /= c;
        out[p].mean_blocked /= c;
        if (p == 0) base_exp = std::max(1e-6, out[0].mean_exposure);
        double red = std::max(0.0, base_exp - out[p].mean_exposure);
        out[p].efficiency_ratio = (out[p].mean_cost > 1e-6) ? (red / out[p].mean_cost) : 0.0;
    }
    return out;
}

bool is_policy_pareto_dominated(
    const PolicyAuditRow& candidate,
    const std::vector<PolicyAuditRow>& all_rows) {

    for (const auto& other : all_rows) {
        if (other.policy_id == candidate.policy_id) continue;
        bool better_or_eq = (other.mean_exposure <= candidate.mean_exposure) &&
                            (other.mean_downtime <= candidate.mean_downtime) &&
                            (other.mean_cost <= candidate.mean_cost);
        bool strictly_better = (other.mean_exposure < candidate.mean_exposure) ||
                               (other.mean_downtime < candidate.mean_downtime) ||
                               (other.mean_cost < candidate.mean_cost);
        if (better_or_eq && strictly_better) return true;
    }
    return false;
}

std::string format_policy_audit_csv(
    const std::vector<PolicyAuditRow>& rows) {

    std::ostringstream os;
    os << "policy_id,code,count,mean_exposure,mean_downtime,mean_availability,mean_cost,mean_fp_rate,mean_blocked,efficiency_ratio,pareto_dominated\n";
    for (const auto& r : rows) {
        bool dom = is_policy_pareto_dominated(r, rows);
        char buf[256];
        std::snprintf(buf, sizeof(buf),
                      "%d,%s,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.6f,%s\n",
                      r.policy_id, r.code.c_str(), r.count,
                      r.mean_exposure, r.mean_downtime, r.mean_availability,
                      r.mean_cost, r.mean_fp_rate, r.mean_blocked,
                      r.efficiency_ratio, dom ? "true" : "false");
        os << buf;
    }
    return os.str();
}

} // namespace fed
