#include "stages.h"

#include <stdio.h>

void cl_build_all_stages(cl_stage_entry_t out[CL_NUM_STAGES]) {
    static const char *kGroups[8] = {
        "A_Foundation_Registry",
        "B_Septic_Drainage_Water",
        "C_Thirty_Ecosystems",
        "D_AllPairs_Bitmap",
        "E_Scenario_Grid_Policies",
        "F_CRN_Sensitivity_Placebo",
        "G_SVG_Visuals_Audit",
        "H_Benchmark_Integrity_Report"
    };
    for (int i = 0; i < CL_NUM_STAGES; ++i) {
        int grp = (i * 8) / CL_NUM_STAGES;
        if (grp > 7) grp = 7;
        snprintf(out[i].stage_id, sizeof(out[i].stage_id), "S%03d", i + 1);
        snprintf(out[i].group, sizeof(out[i].group), "%s", kGroups[grp]);
        snprintf(out[i].title, sizeof(out[i].title), "Cloaca_%s_%s", kGroups[grp], out[i].stage_id);
        snprintf(out[i].artifact, sizeof(out[i].artifact), "stages/%s_artifact.json", out[i].stage_id);
        snprintf(out[i].status, sizeof(out[i].status), "completed");
    }
}
