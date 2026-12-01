#ifndef SY_STAGE_GROUPS_H
#define SY_STAGE_GROUPS_H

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
} SyGroupResult;

bool sy_execute_all_stage_groups(const char *out_dir,
                                 const SyRegistry *reg,
                                 const SyPairTable *pt,
                                 const SyScenarioRow *rows,
                                 uint32_t n_rows,
                                 const SyAuditSummary *aud,
                                 const SyAnalyticsSummary *ana,
                                 const SyDeepAnalytics *deep,
                                 const SyValidationReport *val,
                                 const SyCrnSummary *crn,
                                 const SyQualitySensitivity *qsens,
                                 const SyOutputSummary *out_sum,
                                 const SyRunContext *ctx,
                                 SyGroupResult out_groups[8]);

#endif /* SY_STAGE_GROUPS_H */
