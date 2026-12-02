#ifndef GONGSHENG_MODEL_H
#define GONGSHENG_MODEL_H

#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int64_t units_offered;
    int64_t units_occupied;
    int64_t units_sublet;
    int64_t units_rejected;
    int64_t units_lost;
    int64_t units_stored;
} GsHousingLedger;

typedef struct {
    GsHousingLedger ledger;
    int64_t hab_rejected;
    int64_t arrears_bp;
    int64_t eviction_risk_bp;
    uint8_t event_kind; /* 0=occupied, 1=sublet, 2=rej_hab, 3=rej_permit, 4=stored */
} GsPairEvalResult;

void gs_ledger_add(GsHousingLedger *dst, const GsHousingLedger *src, bool *overflow);
bool gs_ledger_is_balanced(const GsHousingLedger *l);

GsPairEvalResult gs_evaluate_housing_transfer(const GsEntity *src, const GsEntity *dst,
                                              uint8_t dis_id, uint8_t hab_id, uint8_t cost_id,
                                              uint8_t cap_id, uint8_t con_id, uint8_t pol_id,
                                              uint64_t pair_noise);

int32_t gs_compute_eco_metric(uint16_t eco_id, const GsHousingLedger *eco_ledger,
                              int64_t evict_bp_sum, int64_t count);

bool gs_verify_model_fixtures_and_negatives(bool *fixtures_ok, bool *neg_ctrls_ok);

#endif
