#ifndef NG_STAGE_GROUPS_H
#define NG_STAGE_GROUPS_H

#include "nagare.h"

typedef struct {
    char group_name[48];
    int total_count;
    int passed_count;
    double mean_metric;
} NgStageGroupSummary;

int ng_stage_groups_summarize(const NgStageRecord stages[NG_NUM_STAGES],
                              NgStageGroupSummary out_groups[16], int max_groups);

#endif /* NG_STAGE_GROUPS_H */
