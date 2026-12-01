#ifndef SY_PAIRS_H
#define SY_PAIRS_H

#include "model.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t *src;
    uint16_t *dst;
    uint16_t *step;
    uint32_t count;
} SyPairTable;

typedef struct {
    SyQuotaLedger total;
    SyQuotaLedger eco[SY_NUM_ECOSYSTEMS];
    int64_t eco_drej_ph[SY_NUM_ECOSYSTEMS];
    int64_t eco_conflict[SY_NUM_ECOSYSTEMS];
    int64_t eco_peak_density_bp[SY_NUM_ECOSYSTEMS];
    uint32_t observed_pairs;
    uint32_t missing_pairs;
    uint32_t self_pairs;
    int64_t overcrowding_sum;
    int64_t eco_damage_sum;
    int64_t conflict_sum;
    int64_t cost_k_sum;
    int64_t exp_quality_sum;
    int64_t cross_offered_ph;
    int64_t cross_rejected_ph;
    int64_t within_offered_ph;
    int64_t within_rejected_ph;
    double equity_gini;
    double satoyama_resilience;
    uint32_t unbalanced_eco_count;
} SyScenarioEvalOut;

bool sy_pair_table_build(SyPairTable *pt);
void sy_pair_table_free(SyPairTable *pt);

void sy_audit_bitmap_counts(const uint64_t *bitmap,
                            uint32_t *covered_off_diag,
                            uint32_t *self_pairs);

void sy_evaluate_scenario_pairs(const SyRegistry *reg,
                                const SyPairTable *pt,
                                uint32_t sc_id,
                                uint16_t dis_id,
                                uint16_t qual_id,
                                uint16_t prc_id,
                                uint16_t cap_id,
                                uint16_t con_id,
                                uint16_t pol_id,
                                uint64_t *bitmap,
                                SyScenarioEvalOut *out,
                                uint64_t *loop_allocs_out);

double sy_compute_gini(const double *vals, uint32_t n);
bool sy_test_holed_pair_table_negative_control(const SyRegistry *reg,
                                               const SyPairTable *pt,
                                               uint32_t *missing_out);

#endif /* SY_PAIRS_H */
