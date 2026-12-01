#ifndef NG_FUNDING_LIQUIDITY_RISK_H
#define NG_FUNDING_LIQUIDITY_RISK_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double wholesale_rollover_cliff_pct;
    double deposit_outflow_pct;
    double discount_window_draw;
    double funding_gap_ratio;
} NgFundingRiskReport;

NgFundingRiskReport ng_funding_liquidity_risk_eval(const NgRegistry *reg, const NgModelTables *mt,
                                                   int d, int f, int p);

#endif /* NG_FUNDING_LIQUIDITY_RISK_H */
