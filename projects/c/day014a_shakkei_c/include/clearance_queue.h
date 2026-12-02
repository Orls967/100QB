#ifndef SHAKKEI_CLEARANCE_QUEUE_H
#define SHAKKEI_CLEARANCE_QUEUE_H

#include "pairs.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

#define SH_QUEUE_TIERS 5

typedef struct {
    int64_t cap_tier_offered[SH_NUM_CAPACITIES];
    int64_t cap_tier_licensed[SH_NUM_CAPACITIES];
    int64_t cap_tier_sublicensed[SH_NUM_CAPACITIES];
    int64_t cap_tier_queued[SH_NUM_CAPACITIES];
    double cap_tier_queue_ratio[SH_NUM_CAPACITIES];
    double pol_queue_ratio[SH_NUM_POLICIES];
    double eco_queue_pressure[SH_NUM_ECOSYSTEMS];
    double mean_queue_wait_steps;
    double backlog_clearing_rate;
    uint32_t congested_ecosystems;
    bool queue_invariants_ok;
} ShClearanceQueueReport;

ShClearanceQueueReport sh_build_clearance_queue_report(const ShScenarioResult *results, uint32_t n_jobs,
                                                       const ShRegistry *reg, const ShPairTable *pt);
bool sh_verify_clearance_queue_invariants(const ShClearanceQueueReport *cq);
bool sh_write_clearance_queue_json(const char *out_dir, const ShClearanceQueueReport *cq);

#endif
