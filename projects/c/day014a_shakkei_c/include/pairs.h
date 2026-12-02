#ifndef SHAKKEI_PAIRS_H
#define SHAKKEI_PAIRS_H

#include "model.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t *src;
    uint16_t *dst;
    uint16_t *step;
    uint32_t count;
} ShPairTable;

typedef struct {
    uint32_t scenario_id;
    uint8_t dis_id;
    uint8_t qual_id;
    uint8_t cost_id;
    uint8_t cap_id;
    uint8_t con_id;
    uint8_t pol_id;
    uint64_t expected_pairs;
    uint64_t observed_pairs;
    uint64_t missing_pairs;
    uint64_t self_pairs;
    bool ledger_balanced;
    ShLicenseLedger ledger;
    int64_t rights_conflict_rejected;
    int64_t tx_cost_k;
    int64_t royalty_earned_k;
    double licensed_ratio;
    double sublicense_ratio;
    double rejection_ratio;
    double loss_ratio;
    double queued_ratio;
    double rights_conflict_reject_ratio;
    double royalty_leakage_idx;
    double dispute_idx;
    double owner_platform_conflict_idx;
    double transaction_cost_k;
    double royalty_gini;
    double federation_health_score;
} ShScenarioResult;

bool sh_pair_table_build(ShPairTable *pt);
void sh_pair_table_free(ShPairTable *pt);

void sh_audit_bitmap_counts(const uint64_t *bitmap, uint64_t *observed_pairs,
                            uint64_t *missing_pairs, uint64_t *self_pairs);

ShScenarioResult sh_evaluate_scenario_pairs(const ShRegistry *reg, const ShPairTable *pt,
                                            uint64_t *worker_bitmap,
                                            uint32_t scenario_id, uint32_t rep_id,
                                            uint8_t dis_id, uint8_t qual_id, uint8_t cost_id,
                                            uint8_t cap_id, uint8_t con_id, uint8_t pol_id,
                                            ShLicenseLedger *eco_ledgers_out,
                                            int64_t *eco_conflict_sum_out,
                                            int64_t *eco_pair_cnt_out);

double sh_compute_gini(const int64_t *vals, int n);
bool sh_test_holed_pair_negative_control(const ShRegistry *reg, const ShPairTable *pt,
                                         uint64_t *missing_out);
bool sh_test_pair_entity_sensitivity(const ShRegistry *reg);

#endif
