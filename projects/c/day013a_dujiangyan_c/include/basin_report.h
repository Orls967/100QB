#ifndef DJ_BASIN_REPORT_H
#define DJ_BASIN_REPORT_H

#include "analytics.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    double mean_resilience;
    double mean_salt_idx;
    double mean_conflict;
    uint32_t count;
} DjCrossCell;

typedef struct {
    uint16_t family_id;
    uint32_t role_count;
    uint32_t entity_count;
    double mean_auth_kl;
    double mean_strict_bp;
} DjRoleFamilySummary;

typedef struct {
    DjCrossCell pol_x_dis[DJ_NUM_POLICIES][DJ_NUM_DISRUPTIONS];
    DjCrossCell pol_x_qual[DJ_NUM_POLICIES][DJ_NUM_QUALITIES];
    DjRoleFamilySummary families[DJ_NUM_FAMILIES];
    double atkinson_eps05;
    double theil_t_idx;
    uint32_t pareto_count;
    uint16_t best_policy_id;
    uint16_t worst_disruption_id;
    uint16_t worst_quality_id;
} DjBasinReport;

void dj_build_basin_report(const DjRegistry *reg,
                           const DjScenarioRow *rows,
                           uint32_t n_rows,
                           const DjAnalyticsSummary *ana,
                           const DjDeepAnalytics *deep,
                           DjBasinReport *out);

bool dj_write_basin_report_files(const char *out_dir,
                                 const DjRegistry *reg,
                                 const DjBasinReport *rep);

bool dj_verify_basin_report_invariants(const DjBasinReport *rep,
                                       uint32_t n_rows);

#endif /* DJ_BASIN_REPORT_H */
