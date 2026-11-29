#include "advisory_feed.hpp"
#include <algorithm>
#include <cstdio>
#include <sstream>

namespace fed {

std::vector<SyntheticAdvisoryRecord> generate_advisory_feed(
    const std::vector<ScenarioResult>& sample_results) {

    const auto& imp_names = impact_level_names();
    std::vector<SyntheticAdvisoryRecord> feed;
    size_t limit = std::min<size_t>(sample_results.size(), 64);
    feed.reserve(limit);

    for (size_t i = 0; i < limit; ++i) {
        const auto& r = sample_results[i];
        char idbuf[32];
        std::snprintf(idbuf, sizeof(idbuf), "SYNTH-2026-%05d", r.sc_num);
        SyntheticAdvisoryRecord rec;
        rec.cve_synth_id = idbuf;
        rec.vuln_class = r.vuln_class;
        rec.impact_level = r.impact_level;
        rec.disc_policy = r.disc_policy;
        rec.publish_step = static_cast<int>(r.disclosure_time_fp / FP_SCALE);
        rec.patch_step = static_cast<int>(r.patch_avail_time_fp / FP_SCALE);
        rec.severity_label = imp_names[r.impact_level];
        rec.affected_ecosystems = (r.vuln_class == 0) ? "NONE" : "E0|E1|E2|E3|E4|E5|E6";
        rec.confidence_score = static_cast<double>(r.e5_precision_fp) / FP_SCALE;
        feed.push_back(std::move(rec));
    }
    return feed;
}

std::string format_advisory_feed_csv(
    const std::vector<SyntheticAdvisoryRecord>& feed) {

    std::ostringstream os;
    os << "cve_synth_id,vuln_class,impact_level,disc_policy,publish_step,patch_step,severity,ecosystems,confidence\n";
    for (const auto& f : feed) {
        char buf[192];
        std::snprintf(buf, sizeof(buf),
                      "%s,%d,%d,%d,%d,%d,%s,%s,%.4f\n",
                      f.cve_synth_id.c_str(), f.vuln_class, f.impact_level,
                      f.disc_policy, f.publish_step, f.patch_step,
                      f.severity_label.c_str(), f.affected_ecosystems.c_str(),
                      f.confidence_score);
        os << buf;
    }
    return os.str();
}

} // namespace fed
