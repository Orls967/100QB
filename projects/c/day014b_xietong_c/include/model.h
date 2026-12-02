#ifndef XIETONG_MODEL_H
#define XIETONG_MODEL_H

#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int64_t units_offered;
    int64_t units_used;
    int64_t units_shared;
    int64_t units_rejected;
    int64_t units_lost;
    int64_t units_stored;
} XtChannelLedger;

typedef struct {
    XtChannelLedger ledger;
    int64_t interference_rejected;
    int64_t coord_cost_k;
    int64_t interference_bp;
    int64_t dispute_bp;
    uint8_t event_kind; /* 0=used, 1=shared, 2=rej_interf, 3=rej_rights, 4=stored */
} XtPairEvalResult;

void xt_ledger_add(XtChannelLedger *dst, const XtChannelLedger *src, bool *overflow);
bool xt_ledger_is_balanced(const XtChannelLedger *l);

XtPairEvalResult xt_evaluate_channel_transfer(const XtEntity *src, const XtEntity *dst,
                                              uint8_t dis_id, uint8_t sig_id, uint8_t cost_id,
                                              uint8_t cap_id, uint8_t con_id, uint8_t pol_id,
                                              uint64_t pair_noise);

int32_t xt_compute_eco_metric(uint16_t eco_id, const XtChannelLedger *eco_ledger,
                              int64_t interf_bp_sum, int64_t count);

bool xt_verify_model_fixtures_and_negatives(bool *fixtures_ok, bool *neg_ctrls_ok);

#endif
