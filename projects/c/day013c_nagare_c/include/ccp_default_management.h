#ifndef NG_CCP_DEFAULT_MANAGEMENT_H
#define NG_CCP_DEFAULT_MANAGEMENT_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double hedged_risk_reduction;
    double auction_recovery_pct;
    double bid_shading_discount_bps;
    double non_default_member_penalty;
    double tear_up_notional;
    int auctions_cleared;
    int tear_up_triggered;
} NgDmpReport;

NgDmpReport ng_ccp_dmp_simulate(const NgRegistry *reg, const NgModelTables *mt,
                                int d, int m, int p, int defaulted_members);

#endif /* NG_CCP_DEFAULT_MANAGEMENT_H */
