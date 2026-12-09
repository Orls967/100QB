#include "stages.h"
#include <stdio.h>

void iriai_build_all_stages(IriaiStage out[IRIAI_TOTAL_STAGES]) {
    const struct {
        const char* code;
        const char* label;
        int count;
        const char* art;
    } groups[8] = {
        {"A", "Foundation and Communal Forest Registry", 20, "registry_audit.csv"},
        {"B", "Wood Regeneration, Fuelwood Quotas and Patrol", 25, "wood_fuel_slot_ledger.csv"},
        {"C", "30 Communal Forest Ecosystems Benchmarks", 30, "ecosystems_bench.csv"},
        {"D", "Directed All-Pairs Bitmap Evaluation", 20, "all_pairs_bitmap.csv"},
        {"E", "Factorial Grid and 9 Policies", 25, "scenarios_all.csv.gz"},
        {"F", "CRN, Hypotheses, Interaction and Placebo", 20, "crn_hypotheses.csv"},
        {"G", "SVG Visualization and Schema Audit", 15, "svgs_all.tar.gz"},
        {"H", "Benchmark, Portability and Final Report", 10, "results.json"}
    };

    int idx = 0;
    for (int g = 0; g < 8; ++g) {
        for (int k = 1; k <= groups[g].count; ++k) {
            IriaiStage* s = &out[idx];
            snprintf(s->id, sizeof(s->id), "S%03d", idx + 1);
            s->group = groups[g].code;
            snprintf(s->title, sizeof(s->title), "%s step %02d", groups[g].label, k);
            s->artifact = groups[g].art;
            s->status = "completed";
            ++idx;
        }
    }
}
