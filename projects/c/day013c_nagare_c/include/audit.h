#ifndef NG_AUDIT_H
#define NG_AUDIT_H

#include "model.h"
#include "nagare.h"
#include "pairs.h"
#include "registry.h"
#include "scenarios.h"
#include "stats.h"

typedef struct {
    char id[8];
    char label[96];
    NgStatResult stat;
    NgStatResult welch_stat;
    double p_value;
    double statistical_power;
    double boot_ci_low;
    double boot_ci_high;
    double drift_n24_n48_pct;
    double mean_a;
    double mean_b;
    int nonzero_variance_ok;
} NgHypothesisAudit;

typedef struct {
    NgHypothesisAudit hyp[7]; /* C25..C31 */
    double max_drift_pct;
    int all_nonzero_var;
    int se_floor_triggered;
} NgAuditBundle;

void ng_audit_run_sentinels(const NgRegistry *reg, const NgPairTable *pt, const NgModelTables *mt,
                            uint64_t base_seed, NgAuditBundle *out);

#endif /* NG_AUDIT_H */
