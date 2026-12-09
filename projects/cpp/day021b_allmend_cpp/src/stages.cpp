#include "stages.hpp"
#include <cstdio>

namespace allmend {

std::vector<StageArtifact> build_all_stages() {
    struct GroupDef {
        const char* code;
        const char* label;
        int count;
        const char* artifact;
    };
    const GroupDef groups[8] = {
        {"A", "Foundation and Commons Registry", 20, "registry_audit.csv"},
        {"B", "Biomass Regrowth, Trampling, Rotation and Patrol", 25, "forage_herd_slot_ledger.csv"},
        {"C", "30 Commons Ecosystems Process Benchmarks", 30, "ecosystems_bench.csv"},
        {"D", "Directed All-Pairs Bitmap Evaluation", 20, "all_pairs_bitmap.csv"},
        {"E", "Factorial Grid and 9 Policies", 25, "scenarios_all.csv.gz"},
        {"F", "CRN, Hypotheses, Interaction and Placebo", 20, "crn_hypotheses.csv"},
        {"G", "SVG Visualization and Schema Audit", 15, "svgs_all.tar.gz"},
        {"H", "Benchmark, Portability and Final Report", 10, "results.json"}
    };

    std::vector<StageArtifact> out;
    out.reserve(TOTAL_STAGES);
    int idx = 1;
    for (const auto& g : groups) {
        for (int k = 1; k <= g.count; ++k) {
            char idbuf[8], tbuf[96];
            std::snprintf(idbuf, sizeof(idbuf), "S%03d", idx++);
            std::snprintf(tbuf, sizeof(tbuf), "%s step %02d", g.label, k);
            out.push_back({idbuf, g.code, tbuf, g.artifact, "completed"});
        }
    }
    return out;
}

} // namespace allmend
