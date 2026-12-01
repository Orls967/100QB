#include "stage_groups.h"

#include <stdio.h>
#include <string.h>

int ng_stage_groups_summarize(const NgStageRecord stages[NG_NUM_STAGES],
                              NgStageGroupSummary out_groups[16], int max_groups) {
    int num_groups = 0;
    for (int i = 0; i < NG_NUM_STAGES; ++i) {
        int found = -1;
        for (int g = 0; g < num_groups; ++g) {
            if (strcmp(out_groups[g].group_name, stages[i].group) == 0) {
                found = g;
                break;
            }
        }
        if (found < 0 && num_groups < max_groups) {
            found = num_groups++;
            memset(&out_groups[found], 0, sizeof(NgStageGroupSummary));
            snprintf(out_groups[found].group_name, sizeof(out_groups[found].group_name), "%s", stages[i].group);
        }
        if (found >= 0) {
            out_groups[found].total_count++;
            if (stages[i].passed) out_groups[found].passed_count++;
            out_groups[found].mean_metric += stages[i].metric;
        }
    }
    for (int g = 0; g < num_groups; ++g) {
        if (out_groups[g].total_count > 0) {
            out_groups[g].mean_metric /= (double)out_groups[g].total_count;
        }
    }
    return num_groups;
}
