#ifndef DJ_PAIRS_H
#define DJ_PAIRS_H

#include "model.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t *src;
    uint16_t *dst;
    uint16_t *step;
    uint32_t count;
} DjPairTable;

typedef struct {
    DjWaterLedger total;
    DjWaterLedger eco[DJ_NUM_ECOSYSTEMS];
    int64_t eco_qrej_kl[DJ_NUM_ECOSYSTEMS];
    int64_t eco_conflict[DJ_NUM_ECOSYSTEMS];
    uint32_t observed_pairs;
    uint32_t missing_pairs;
    uint32_t self_pairs;
    int64_t salt_impact_sum;
    int64_t crop_fail_sum;
    int64_t conflict_sum;
    int64_t cost_k_sum;
    int64_t quality_ok_kl;
    int64_t quality_rej_kl;
    double equity_gini;
    double basin_resilience_score;
    uint32_t unbalanced_eco_count;
} DjScenarioEvalOut;

bool dj_pair_table_build(DjPairTable *pt);
void dj_pair_table_free(DjPairTable *pt);

void dj_audit_bitmap_counts(const uint64_t *bitmap,
                            uint32_t *covered_off_diag,
                            uint32_t *self_pairs);

void dj_evaluate_scenario_pairs(const DjRegistry *reg,
                                const DjPairTable *pt,
                                uint32_t sc_id,
                                uint16_t dis_id,
                                uint16_t qual_id,
                                uint16_t tar_id,
                                uint16_t cap_id,
                                uint16_t con_id,
                                uint16_t pol_id,
                                uint64_t *bitmap,
                                DjScenarioEvalOut *out,
                                uint64_t *loop_allocs_out);

double dj_compute_gini(const double *vals, uint32_t n);
bool dj_test_holed_pair_table_negative_control(const DjRegistry *reg,
                                               const DjPairTable *pt,
                                               uint32_t *missing_out);

#endif /* DJ_PAIRS_H */
