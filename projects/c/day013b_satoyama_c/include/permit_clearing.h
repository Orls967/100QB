#ifndef SY_PERMIT_CLEARING_H
#define SY_PERMIT_CLEARING_H

#include "registry.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t family_id;
    int64_t total_auth_ph;
    double mean_strict_bp;
    uint32_t entity_count;
    double auth_per_entity;
} SyPermitFamilyStat;

typedef struct {
    SyPermitFamilyStat families[SY_NUM_FAMILIES];
    int64_t basin_total_auth_ph;
    double mean_strictness_bp;
    uint32_t total_entities_checked;
} SyPermitClearingReport;

void sy_analyze_permit_clearing(const SyRegistry *reg,
                                SyPermitClearingReport *out);

bool sy_verify_permit_clearing_invariants(const SyPermitClearingReport *rep);

#endif /* SY_PERMIT_CLEARING_H */
