#ifndef NG_COLLATERAL_ELIGIBILITY_RULES_H
#define NG_COLLATERAL_ELIGIBILITY_RULES_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    int cb_eligible_count;
    int ccp_eligible_count;
    int bilateral_eligible_count;
    int rejected_count;
    double mean_effective_haircut_bps;
    double cross_border_accept_rate;
} NgEligibilityReport;

NgEligibilityReport ng_collateral_eligibility_audit(const NgRegistry *reg, const NgModelTables *mt,
                                                    int d, int q, int p);

#endif /* NG_COLLATERAL_ELIGIBILITY_RULES_H */
