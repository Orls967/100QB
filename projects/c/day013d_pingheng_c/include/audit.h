#ifndef PH_AUDIT_H
#define PH_AUDIT_H

#include "pingheng.h"
#include "scenarios.h"
#include "stats.h"

#define PH_SENTINEL_N 48
#define PH_NUM_HYP 9

typedef struct {
    char id[8];
    char description[128];
    PhStatResult stat;
    double threshold;
    int direction; /* -1: diff < threshold, +1: diff > threshold, 0: neg ctrl |diff| < threshold */
    double drift_n24_n48_pct;
    double secondary_diff;
    double secondary_t;
} PhHypothesisResult;

typedef struct {
    char policy_name[32];
    double mean_delivered;
    double ci95;
    double diff_vs_ctrl;
    double se;
    double t_stat;
    double effect_size;
    int ge_3se;
} PhPolicyCrnRow;

typedef struct {
    char id[40];
    char description[160];
    char status[20];
    char measured[96];
    char threshold[64];
    double se;
    double effect_size;
    int has_stat;
} PhCriterion;

typedef struct {
    PhHypothesisResult hyp[PH_NUM_HYP];
    PhPolicyCrnRow policy_crn[PH_NUM_POLICIES];
    PhStatResult mix_sensitivity;
    PhStatResult vre_vs_dispatch_grad;
    PhStatResult cross_vs_within_grad;
    double emission_rank_corr;
    double seed_robustness_pct;
    double size_robustness_pct;
    double max_convergence_drift_pct;
    int min_sentinel_sd_nonzero;
    int se_floor_neg_ctrl_ok;
    int hole_neg_ctrl_ok;
    int sensitivity_pair_ok;
    int nondeg_ok;
    int hand_fixtures_ok;
    int distinct_ecosystems;
    int constant_columns;
    int vacuous_count;
    char vacuous_flags[256];
} PhAuditBundle;

void ph_audit_run_sentinels(const PhRegistry *reg, const PhModelTables *mt, uint64_t master_seed,
                            PhAuditBundle *bundle);

void ph_audit_evaluate_criteria(const PhRegistry *reg, const PhModelTables *mt,
                                const PhScenarioBatch *batch, const PhAuditBundle *bundle,
                                int spec_lock_ok, int small_repro_ok, int worker_parity_ok,
                                int dual_run_ok, int o0_o2_ok, double peak_rss_mb,
                                int logical_lines, int total_lines,
                                PhCriterion criteria[PH_NUM_CRITERIA]);

#endif /* PH_AUDIT_H */
