#ifndef SHAKKEI_MODEL_H
#define SHAKKEI_MODEL_H

#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int64_t units_offered;
    int64_t units_licensed;
    int64_t units_sublicensed;
    int64_t units_rejected;
    int64_t units_lost;
    int64_t units_queued;
} ShLicenseLedger;

typedef struct {
    ShLicenseLedger ledger;
    int64_t rights_conflict_rejected;
    int64_t territory_rejected;
    int64_t tx_cost_k;
    int64_t royalty_earned_k;
    int64_t dispute_score_bp;
    int64_t leakage_score_bp;
    int64_t owner_platform_conflict_bp;
    uint8_t event_kind; /* 0=licensed, 1=sublicensed, 2=rejected_rights, 3=rejected_territory, 4=queued */
} ShPairEvalResult;

void sh_ledger_add(ShLicenseLedger *dst, const ShLicenseLedger *src, bool *overflow);
bool sh_ledger_is_balanced(const ShLicenseLedger *l);

ShPairEvalResult sh_evaluate_license_transfer(const ShEntity *src, const ShEntity *dst,
                                            uint8_t dis_id, uint8_t qual_id, uint8_t cost_id,
                                            uint8_t cap_id, uint8_t con_id, uint8_t pol_id,
                                            uint64_t pair_noise);

int32_t sh_compute_eco_metric(uint16_t eco_id, const ShLicenseLedger *eco_ledger,
                              int64_t conflict_bp_sum, int64_t count);

bool sh_verify_model_fixtures_and_negatives(bool *fixtures_ok, bool *neg_ctrls_ok);

#endif
