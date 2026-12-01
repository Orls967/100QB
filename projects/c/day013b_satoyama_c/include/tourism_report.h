#ifndef SY_TOURISM_REPORT_H
#define SY_TOURISM_REPORT_H

#include "analytics.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    double mean_resilience;
    double mean_overcrowd;
    double mean_conflict;
    uint32_t count;
} SyCrossCell;

typedef struct {
    uint16_t family_id;
    uint32_t role_count;
    uint32_t entity_count;
    double mean_auth_ph;
    double mean_strict_bp;
} SyRoleFamilySummary;

typedef struct {
    SyCrossCell pol_x_dis[SY_NUM_POLICIES][SY_NUM_DISRUPTIONS];
    SyCrossCell pol_x_qual[SY_NUM_POLICIES][SY_NUM_QUALITIES];
    SyRoleFamilySummary families[SY_NUM_FAMILIES];
    double atkinson_eps05;
    double theil_t_idx;
    uint32_t pareto_count;
    uint16_t best_policy_id;
    uint16_t worst_disruption_id;
    uint16_t worst_quality_id;
} SyTourismReport;

void sy_build_tourism_report(const SyRegistry *reg,
                             const SyScenarioRow *rows,
                             uint32_t n_rows,
                             const SyAnalyticsSummary *ana,
                             const SyDeepAnalytics *deep,
                             SyTourismReport *out);

bool sy_verify_tourism_report_invariants(const SyTourismReport *rep,
                                         uint32_t n_rows);

#endif /* SY_TOURISM_REPORT_H */
