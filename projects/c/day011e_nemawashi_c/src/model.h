#ifndef DAY011E_MODEL_H
#define DAY011E_MODEL_H

#include <stdint.h>

typedef struct {
    int64_t flow_in;
    int64_t aligned_reused;
    int64_t recovered;
    int64_t rejected;
    int64_t rule_lost;
    int64_t stored;
} FlowLedger;

FlowLedger evaluate_flow_lot(
    int32_t offered,
    int32_t noise_ppm,
    int32_t tol_ppm,
    int32_t yield_bp,
    int32_t degrade_bp,
    int32_t avail_cap,
    int32_t direct_align_bp
);

int flow_ledger_is_balanced(const FlowLedger *l);
int verify_model_fixtures_and_negatives(void);

#endif
