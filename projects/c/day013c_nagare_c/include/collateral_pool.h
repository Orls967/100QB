#ifndef NG_COLLATERAL_POOL_H
#define NG_COLLATERAL_POOL_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double tier_shares[4];
    double weighted_haircut_bps;
    double wrong_way_penalty_bps;
    double concentration_penalty_bps;
    double rehypothecation_velocity;
    double effective_pledge_value;
    int eligibility_breaches;
} NgCollateralPoolReport;

NgCollateralPoolReport ng_collateral_pool_evaluate(const NgRegistry *reg, const NgModelTables *mt,
                                                   int d, int q, int p);
double ng_collateral_wrong_way_risk_bps(const NgEcoRule *pledger, const NgEcoRule *receiver, int d);
double ng_collateral_concentration_penalty(const double eco_weights[NG_NUM_ECOSYSTEMS]);
int ng_collateral_substitution_pass(const NgRegistry *reg, int q, int p, double *out_gain_bps);
double ng_collateral_pool_stress_sweep(const NgRegistry *reg, const NgModelTables *mt, int p);

#endif /* NG_COLLATERAL_POOL_H */
