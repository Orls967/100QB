#ifndef NG_TREASURY_CASHFLOW_H
#define NG_TREASURY_CASHFLOW_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

#define NG_TENOR_BUCKETS 8

typedef struct {
    double net_gap[NG_TENOR_BUCKETS];
    double cumulative_gap[NG_TENOR_BUCKETS];
    double survival_horizon_days;
    int cfp_level; /* 0=Normal, 1=Amber, 2=Red, 3=Emergency */
} NgTreasuryLadderReport;

NgTreasuryLadderReport ng_treasury_cashflow_eval(const NgRegistry *reg, const NgModelTables *mt,
                                                 int d, int f, int p);

#endif /* NG_TREASURY_CASHFLOW_H */
