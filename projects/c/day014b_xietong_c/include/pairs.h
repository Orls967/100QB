#ifndef XIETONG_PAIRS_H
#define XIETONG_PAIRS_H

#include "model.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t *src;
    uint16_t *dst;
    uint16_t *step;
    uint32_t count;
} XtPairTable;

typedef struct {
    uint32_t scenario_id;
    uint8_t dis_id;
    uint8_t sig_id;
    uint8_t cost_id;
    uint8_t cap_id;
    uint8_t con_id;
    uint8_t pol_id;
    uint64_t expected_pairs;
    uint64_t observed_pairs;
    uint64_t missing_pairs;
    uint64_t self_pairs;
    bool ledger_balanced;
    XtChannelLedger ledger;
    int64_t interference_rejected;
    int64_t coord_cost_k;
    double used_ratio;
    double shared_ratio;
    double rejection_ratio;
    double loss_ratio;
    double stored_ratio;
    double interference_reject_ratio;
    double interference_idx;
    double dispute_idx;
    double spectrum_gini;
} XtScenarioResult;

bool xt_pair_table_build(XtPairTable *pt);
void xt_pair_table_free(XtPairTable *pt);

void xt_audit_bitmap_counts(const uint64_t *bitmap, uint64_t *observed_pairs,
                            uint64_t *missing_pairs, uint64_t *self_pairs);

XtScenarioResult xt_evaluate_scenario_pairs(const XtRegistry *reg, const XtPairTable *pt,
                                            uint64_t *worker_bitmap,
                                            uint32_t scenario_id, uint32_t rep_id,
                                            uint8_t dis_id, uint8_t sig_id, uint8_t cost_id,
                                            uint8_t cap_id, uint8_t con_id, uint8_t pol_id,
                                            XtChannelLedger *eco_ledgers_out,
                                            int64_t *eco_interf_sum_out,
                                            int64_t *eco_pair_cnt_out);

double xt_compute_gini(const int64_t *vals, int n);
bool xt_test_holed_pair_negative_control(const XtRegistry *reg, const XtPairTable *pt,
                                         uint64_t *missing_out);
bool xt_test_pair_entity_sensitivity(const XtRegistry *reg);

#endif
