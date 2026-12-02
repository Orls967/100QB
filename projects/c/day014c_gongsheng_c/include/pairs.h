#ifndef GONGSHENG_PAIRS_H
#define GONGSHENG_PAIRS_H

#include "model.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t *src;
    uint16_t *dst;
    uint16_t *step;
    uint32_t count;
} GsPairTable;

typedef struct {
    uint32_t scenario_id;
    uint8_t dis_id;
    uint8_t hab_id;
    uint8_t cost_id;
    uint8_t cap_id;
    uint8_t con_id;
    uint8_t pol_id;
    uint64_t expected_pairs;
    uint64_t observed_pairs;
    uint64_t missing_pairs;
    uint64_t self_pairs;
    bool ledger_balanced;
    GsHousingLedger ledger;
    int64_t hab_rejected;
    double occupied_ratio;
    double sublet_ratio;
    double rejection_ratio;
    double loss_ratio;
    double stored_ratio;
    double habitability_reject_ratio;
    double arrears_idx;
    double eviction_risk_idx;
    double housing_gini;
} GsScenarioResult;

bool gs_pair_table_build(GsPairTable *pt);
void gs_pair_table_free(GsPairTable *pt);

void gs_audit_bitmap_counts(const uint64_t *bitmap, uint64_t *observed_pairs,
                            uint64_t *missing_pairs, uint64_t *self_pairs);

GsScenarioResult gs_evaluate_scenario_pairs(const GsRegistry *reg, const GsPairTable *pt,
                                            uint64_t *worker_bitmap,
                                            uint32_t scenario_id, uint32_t rep_id,
                                            uint8_t dis_id, uint8_t hab_id, uint8_t cost_id,
                                            uint8_t cap_id, uint8_t con_id, uint8_t pol_id,
                                            GsHousingLedger *eco_ledgers_out,
                                            int64_t *eco_evict_sum_out,
                                            int64_t *eco_pair_cnt_out);

double gs_compute_gini(const int64_t *vals, int n);
bool gs_test_holed_pair_negative_control(const GsRegistry *reg, const GsPairTable *pt,
                                         uint64_t *missing_out);
bool gs_test_pair_entity_sensitivity(const GsRegistry *reg);

#endif
