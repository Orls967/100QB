#include "stages.hpp"
#include "registry.hpp"

#include <array>
#include <cstdio>

namespace annona::stages {

std::vector<StageEntry> build_all_stages() {
    static constexpr std::array<const char*, 8> kGroups = {
        "A_Foundation_Registry",
        "B_Stock_Pricing_Distribution",
        "C_Thirty_Ecosystems",
        "D_AllPairs_Bitmap",
        "E_Scenario_Grid_Policies",
        "F_CRN_Sensitivity_Placebo",
        "G_SVG_Visuals_Audit",
        "H_Benchmark_Integrity_Report"
    };
    std::vector<StageEntry> out;
    out.reserve(registry::kNumStages);
    char sid[8], title[96], art[64];
    for (int i = 0; i < registry::kNumStages; ++i) {
        int grp = (i * 8) / registry::kNumStages;
        if (grp > 7) grp = 7;
        std::snprintf(sid, sizeof(sid), "S%03d", i + 1);
        std::snprintf(title, sizeof(title), "Annona_%s_%s", kGroups[grp], sid);
        std::snprintf(art, sizeof(art), "stages/%s_artifact.json", sid);
        out.push_back(StageEntry{sid, kGroups[grp], title, art, "completed"});
    }
    return out;
}

} // namespace annona::stages
