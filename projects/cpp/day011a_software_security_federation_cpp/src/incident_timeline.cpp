#include "incident_timeline.hpp"
#include <cstdio>
#include <sstream>

namespace fed {

std::vector<TimelineMilestone> build_sentinel_timelines(
    const std::vector<SentinelDef>& sentinels,
    const Registry& reg,
    const DepGraph& graph) {

    const auto& vspecs = vuln_class_specs();
    const auto& pols = policy_specs();
    std::vector<TimelineMilestone> out;
    out.reserve(sentinels.size());

    for (const auto& s : sentinels) {
        ScenarioParams p = s.base_params;
        p.policy_id = s.idx % NUM_POLICIES;
        ScenarioResult r = simulate_scenario(p, reg, graph, nullptr);
        TimelineMilestone tm;
        tm.sentinel_id = s.id;
        tm.vuln_code = vspecs[p.vuln_class].code;
        tm.policy_code = pols[p.policy_id].code;
        tm.detect_step = static_cast<double>(r.e5_detect_step_fp) / FP_SCALE;
        tm.disclosure_step = static_cast<double>(r.disclosure_time_fp) / FP_SCALE;
        tm.patch_step = static_cast<double>(r.patch_avail_time_fp) / FP_SCALE;
        tm.yank_step = static_cast<double>(r.e1_yank_update_step_fp) / FP_SCALE;
        tm.prod_rollout_step = static_cast<double>(r.patch_prod_time_fp) / FP_SCALE;
        tm.exposure_duration = static_cast<double>(r.exposure_duration_fp) / FP_SCALE;
        tm.downtime = static_cast<double>(r.downtime_fp) / FP_SCALE;
        out.push_back(std::move(tm));
    }
    return out;
}

std::string format_sentinel_timelines_csv(
    const std::vector<TimelineMilestone>& rows) {

    std::ostringstream os;
    os << "sentinel_id,vuln_code,policy_code,detect_step,disclosure_step,patch_step,yank_step,prod_rollout_step,exposure_duration,downtime\n";
    for (const auto& t : rows) {
        char buf[224];
        std::snprintf(buf, sizeof(buf),
                      "%s,%s,%s,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
                      t.sentinel_id.c_str(), t.vuln_code.c_str(), t.policy_code.c_str(),
                      t.detect_step, t.disclosure_step, t.patch_step, t.yank_step,
                      t.prod_rollout_step, t.exposure_duration, t.downtime);
        os << buf;
    }
    return os.str();
}

} // namespace fed
