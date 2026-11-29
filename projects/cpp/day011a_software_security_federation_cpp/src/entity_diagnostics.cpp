#include "entity_diagnostics.hpp"
#include <cstdio>
#include <sstream>

namespace fed {

EntityRiskSummary compute_entity_risk_summary(const Registry& reg) {
    EntityRiskSummary s;
    std::array<int, NUM_ECOSYSTEMS> eco_cnt{};
    for (const auto& e : reg.entities) {
        int ec = e.ecosystem_id;
        s.total_entities_checked += 1;
        eco_cnt[ec] += 1;
        if (e.exposure_weight_fp >= 10000) s.high_exposure_count[ec] += 1;
        if (e.capacity_fp >= 10000) s.high_capacity_count[ec] += 1;
        s.mean_trust[ec] += static_cast<double>(e.trust_score_fp) / FP_SCALE;
        s.mean_patch_skill[ec] += static_cast<double>(e.patch_skill_fp) / FP_SCALE;
    }
    for (int ec = 0; ec < NUM_ECOSYSTEMS; ++ec) {
        if (eco_cnt[ec] > 0) {
            s.mean_trust[ec] /= eco_cnt[ec];
            s.mean_patch_skill[ec] /= eco_cnt[ec];
        }
    }
    for (int r = 0; r < NUM_ROLES; ++r) {
        if (reg.role_usage[r] <= 0) s.unused_roles += 1;
    }
    return s;
}

std::string format_entity_risk_summary_csv(const EntityRiskSummary& s) {
    const auto& ecos = ecosystem_specs();
    std::ostringstream os;
    os << "ecosystem_id,code,high_exposure_cnt,high_capacity_cnt,mean_trust,mean_patch_skill\n";
    for (int ec = 0; ec < NUM_ECOSYSTEMS; ++ec) {
        char buf[160];
        std::snprintf(buf, sizeof(buf), "%d,%s,%d,%d,%.4f,%.4f\n",
                      ec, ecos[ec].code, s.high_exposure_count[ec],
                      s.high_capacity_count[ec], s.mean_trust[ec], s.mean_patch_skill[ec]);
        os << buf;
    }
    return os.str();
}

} // namespace fed
