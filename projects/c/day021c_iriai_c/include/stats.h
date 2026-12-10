#ifndef IRIAI_STATS_H
#define IRIAI_STATS_H

#include "audit.h"
#include "model.h"
#include "scenarios.h"

typedef struct {
    int policy_id;
    const char* policy_name;
    int n;
    double mean_harvested;
    double mean_poached;
    double mean_supplied;
    double mean_permit_wait;
    double mean_hearth_wait;
    double mean_patrol_wait;
    double mean_no_show;
    double mean_offseason_idle;
    double diff_poach_vs_ctrl;
    double se_poach;
    double ci95_low;
    double ci95_high;
    double t_stat;
    double cohens_d;
} IriaiPolicyCRN;

typedef struct {
    const char* id;
    int passed;
    int vacuous;
    double effect_pct_a;
    double effect_pct_b;
    double se;
    double t_stat;
    char detail[128];
} IriaiHypothesis;

typedef struct {
    const char* id;
    const char* description;
    const char* status;
    char measured[96];
    const char* threshold;
} IriaiCriterion;

void iriai_compute_policy_crn(
    const IriaiScenarioResult* results,
    int n_results,
    IriaiPolicyCRN out[IRIAI_NUM_POLICIES],
    char vac_flags[16][96],
    int* vac_count
);

void iriai_evaluate_hypotheses(
    const IriaiScenarioResult* results,
    int n_results,
    IriaiHypothesis hyps[3],
    char vac_flags[16][96],
    int* vac_count
);

void iriai_evaluate_criteria(
    int unused_roles, int min_role_use, int eco_distinct,
    const IriaiPairAuditSum* audit_sum,
    int trace_valid, int run_parity, int workers_parity,
    int row_count, int svg_count, int svg_types, int max_svg_bytes, int manifest_entries,
    const IriaiHypothesis hyps[3], int vac_count,
    int archive_verified, int spec_hash_len, int portability_ok, int logic_non_catalog,
    int fixtures_ok,
    IriaiCriterion out[15]
);

#endif
