#ifndef NG_SETTLEMENT_FINALITY_H
#define NG_SETTLEMENT_FINALITY_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double dvp_model1_rate;
    double dvp_model2_rate;
    double dvp_model3_rate;
    double fail_chain_amplification;
    double buyin_penalty_bps;
    double finality_lag_hours;
    int t0_eligible_ecos;
} NgSettlementFinalityReport;

NgSettlementFinalityReport ng_settlement_finality_eval(const NgRegistry *reg, const NgModelTables *mt,
                                                       int d, int k, int p);

#endif /* NG_SETTLEMENT_FINALITY_H */
