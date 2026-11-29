#include "crn_analysis.hpp"
#include "stats.hpp"
#include <cstdio>
#include <sstream>

namespace fed {

std::vector<CrnContrastSummary> compute_global_crn_contrasts(
    const std::vector<SentinelDef>& sentinels,
    const std::vector<CrnRecord>& records,
    int reps) {

    const auto& pols = policy_specs();
    std::vector<CrnContrastSummary> out;
    out.reserve(NUM_POLICIES - 1);

    for (int pid = 1; pid < NUM_POLICIES; ++pid) {
        CrnContrastSummary cs;
        cs.policy_id = pid;
        cs.policy_code = pols[pid].code;
        std::vector<double> exp_diffs;
        std::vector<double> down_diffs;
        std::vector<double> cost_diffs;
        exp_diffs.reserve(sentinels.size() * static_cast<size_t>(reps));
        down_diffs.reserve(sentinels.size() * static_cast<size_t>(reps));
        cost_diffs.reserve(sentinels.size() * static_cast<size_t>(reps));

        for (size_t si = 0; si < sentinels.size(); ++si) {
            double s_sum = 0.0;
            for (int r = 0; r < reps; ++r) {
                size_t idx0 = (si * static_cast<size_t>(reps) + static_cast<size_t>(r)) * NUM_POLICIES;
                size_t idxp = idx0 + static_cast<size_t>(pid);
                double de = static_cast<double>(records[idxp].prod_exposure_fp - records[idx0].prod_exposure_fp) / FP_SCALE;
                double dd = static_cast<double>(records[idxp].downtime_fp - records[idx0].downtime_fp) / FP_SCALE;
                double dc = static_cast<double>(records[idxp].cost_fp - records[idx0].cost_fp) / FP_SCALE;
                exp_diffs.push_back(de);
                down_diffs.push_back(dd);
                cost_diffs.push_back(dc);
                s_sum += de;
            }
            if (s_sum < -1e-6) cs.sentinels_improved += 1;
            else if (s_sum > 1e-6) cs.sentinels_worsened += 1;
        }
        SummaryStats st_e = compute_summary(exp_diffs);
        SummaryStats st_d = compute_summary(down_diffs);
        SummaryStats st_c = compute_summary(cost_diffs);
        cs.mean_diff_exposure = st_e.mean;
        cs.ci95_lo = st_e.ci95_lo;
        cs.ci95_hi = st_e.ci95_hi;
        cs.mean_diff_downtime = st_d.mean;
        cs.mean_diff_cost = st_c.mean;
        out.push_back(std::move(cs));
    }
    return out;
}

std::string format_global_crn_contrasts_csv(
    const std::vector<CrnContrastSummary>& rows) {

    std::ostringstream os;
    os << "policy_id,policy_code,mean_diff_exposure,ci95_lo,ci95_hi,mean_diff_downtime,mean_diff_cost,sentinels_improved,sentinels_worsened\n";
    for (const auto& r : rows) {
        char buf[224];
        std::snprintf(buf, sizeof(buf),
                      "%d,%s,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d\n",
                      r.policy_id, r.policy_code.c_str(),
                      r.mean_diff_exposure, r.ci95_lo, r.ci95_hi,
                      r.mean_diff_downtime, r.mean_diff_cost,
                      r.sentinels_improved, r.sentinels_worsened);
        os << buf;
    }
    return os.str();
}

} // namespace fed
