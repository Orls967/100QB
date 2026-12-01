#ifndef DJ_STAGE_GROUPS_H
#define DJ_STAGE_GROUPS_H

#include "stages.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    char group_id;
    const char *group_name;
    uint32_t start_stage;
    uint32_t end_stage;
    bool passed;
    uint64_t digest;
    char summary[256];
} DjGroupResult;

bool dj_execute_all_stage_groups(const char *out_dir,
                                 const DjRegistry *reg,
                                 const DjPairTable *pt,
                                 const DjScenarioRow *rows,
                                 uint32_t n_rows,
                                 const DjAuditSummary *aud,
                                 const DjAnalyticsSummary *ana,
                                 const DjDeepAnalytics *deep,
                                 const DjValidationReport *val,
                                 const DjCrnSummary *crn,
                                 const DjQualitySensitivity *qsens,
                                 const DjOutputSummary *out_sum,
                                 const DjRunContext *ctx,
                                 DjGroupResult out_groups[8]);

#endif /* DJ_STAGE_GROUPS_H */
