#ifndef SY_ECO_CAPACITY_H
#define SY_ECO_CAPACITY_H

#include "audit.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t eco_id;
    double recovery_margin;
    double conflict_headroom;
    double benchmark_gap_bp;
    bool fragile_alert;
} SyEcoCapacityProfile;

typedef struct {
    SyEcoCapacityProfile profiles[SY_NUM_ECOSYSTEMS];
    uint32_t fragile_alert_count;
    uint32_t benchmark_pass_count;
    double mean_recovery_margin;
    double mean_conflict_headroom;
    double nature_mean_gap_bp;
    double culture_mean_gap_bp;
    double hub_mean_gap_bp;
} SyEcoCapacityReport;

void sy_analyze_eco_capacity(const SyRegistry *reg,
                             const SyAnalyticsSummary *ana,
                             const SyEcoAgg *eco_agg,
                             SyEcoCapacityReport *out);

bool sy_verify_eco_capacity_invariants(const SyEcoCapacityReport *rep);

#endif /* SY_ECO_CAPACITY_H */
