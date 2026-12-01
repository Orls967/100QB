#ifndef NG_BASEL_LIQUIDITY_RATIOS_H
#define NG_BASEL_LIQUIDITY_RATIOS_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double l1_unadjusted;
    double l2a_adjusted;
    double l2b_adjusted;
    double l2b_cap_haircut;
    double l2_total_cap_haircut;
    double total_hqla_capped;
    double gross_outflows;
    double gross_inflows;
    double capped_inflows;
    double net_outflows;
    double basel_lcr;
    double basel_nsfr;
    double leverage_ratio_pct;
    int lcr_compliant_count;
    int nsfr_compliant_count;
} NgBaselLiquidityReport;

NgBaselLiquidityReport ng_basel_liquidity_evaluate(const NgRegistry *reg, const NgModelTables *mt,
                                                   int d, int q, int f, int p);
double ng_basel_asf_factor(const NgEcoRule *er, const NgPolicySpec *ps);
double ng_basel_rsf_factor(const NgEcoRule *er, const NgDisruptionProfile *dp);
int ng_basel_category_breakdown(const NgRegistry *reg, const NgModelTables *mt, int d, int q, int p,
                                double out_cat_lcr[7], double out_cat_nsfr[7]);

#endif /* NG_BASEL_LIQUIDITY_RATIOS_H */
