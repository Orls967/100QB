#include "domain_analytics.h"
#include "basel_liquidity_ratios.h"
#include "clearing_waterfall.h"
#include "collateral_pool.h"
#include "fx_swap_basis.h"
#include "intraday_lsm.h"
#include "matrix_solvers.h"

#include <math.h>

static double clamp_ss(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double countercyclical_buffer_recommendation_bps(double ewi, double vuln) {
    double raw = (ewi * 180.0 + vuln * 120.0);
    return clamp_ss(raw, 0.0, 250.0);
}

static double eval_pillar_collateral_capital(const NgRegistry *reg, const NgModelTables *mt, int d, int p) {
    NgDomainMetric hc = ng_analyze_collateral_haircut(reg, mt, d, 10, p);
    NgCollateralPoolReport cp = ng_collateral_pool_evaluate(reg, mt, d, 10, p);
    double hc_stress = hc.stress_score;
    double pledge_drag = 1.0 - clamp_ss(cp.effective_pledge_value / 6500.0, 0.0, 1.0);
    return clamp_ss(0.60 * hc_stress + 0.40 * pledge_drag, 0.0, 1.0);
}

static double eval_pillar_liquidity_lcr(const NgRegistry *reg, const NgModelTables *mt, int d, int p) {
    NgDomainMetric lb = ng_analyze_liquidity_buffers(reg, mt, d, 10, p);
    NgBaselLiquidityReport blr = ng_basel_liquidity_evaluate(reg, mt, d, 10, 2, p);
    double lcr_gap = fmax(0.0, 1.2 - blr.basel_lcr);
    return clamp_ss(0.55 * lb.stress_score + 0.45 * lcr_gap, 0.0, 1.0);
}

static double eval_pillar_clearing_ccp(const NgRegistry *reg, const NgModelTables *mt, int d, int p) {
    NgDomainMetric cm = ng_analyze_ccp_margin(reg, mt, d, 2, p);
    double c2 = ng_clearing_cover2_adequacy(reg, mt, d, 2, p);
    double c2_gap = fmax(0.0, 1.5 - c2) * 0.4;
    return clamp_ss(0.65 * cm.stress_score + 0.35 * c2_gap, 0.0, 1.0);
}

static double eval_pillar_rtgs_payments(const NgRegistry *reg, const NgModelTables *mt, int d, int p) {
    NgDomainMetric rt = ng_analyze_rtgs_rails(reg, mt, d, 2, p);
    NgLsmReport lsm = ng_intraday_lsm_solve(reg, mt, d, 2, p);
    double q_drag = 1.0 - clamp_ss(lsm.throughput_pct, 0.0, 1.0);
    return clamp_ss(0.60 * rt.stress_score + 0.40 * q_drag, 0.0, 1.0);
}

static double eval_pillar_cross_border_fx(const NgRegistry *reg, const NgModelTables *mt, int d, int p) {
    NgDomainMetric tf = ng_analyze_trade_finance(reg, mt, d, 2, p);
    NgFxSwapReport fx = ng_fx_swap_basis_eval(reg, mt, d, 2, p);
    double pvp_gap = 1.0 - clamp_ss(fx.pvp_settled_ratio, 0.0, 1.0);
    return clamp_ss(0.50 * tf.stress_score + 0.50 * pvp_gap, 0.0, 1.0);
}

static double eval_pillar_resolution_contagion(const NgRegistry *reg, const NgModelTables *mt, int d, int p) {
    NgDomainMetric cg = ng_analyze_contagion_graph(reg, mt, d, p);
    NgDomainMetric rr = ng_analyze_resolution_regimes(reg, mt, d, p);
    return clamp_ss(0.60 * cg.stress_score + 0.40 * rr.stress_score, 0.0, 1.0);
}

NgDomainMetric ng_analyze_supervisory_stress(const NgRegistry *reg, const NgModelTables *mt, int d, int p) {
    NgDomainMetric out = {0.0, 0.0, 0.0, 0.0, 0};
    double p1 = eval_pillar_collateral_capital(reg, mt, d, p);
    double p2 = eval_pillar_liquidity_lcr(reg, mt, d, p);
    double p3 = eval_pillar_clearing_ccp(reg, mt, d, p);
    double p4 = eval_pillar_rtgs_payments(reg, mt, d, p);
    double p5 = eval_pillar_cross_border_fx(reg, mt, d, p);
    double p6 = eval_pillar_resolution_contagion(reg, mt, d, p);

    double ewi = 0.20 * p1 + 0.20 * p2 + 0.15 * p3 + 0.15 * p4 + 0.12 * p5 + 0.18 * p6;
    double vuln = fmax(fmax(p1, p2), fmax(p3, p6));
    double ccyb = countercyclical_buffer_recommendation_bps(ewi, vuln);
    double resilience = clamp_ss(1.0 - ewi, 0.0, 1.0);

    out.metric_a = ewi;
    out.metric_b = vuln;
    out.metric_c = resilience + ccyb * 0.0001;
    out.stress_score = ewi;
    out.passed = (isfinite(ewi) && isfinite(vuln) && ewi >= 0.0 && ewi <= 1.0) ? 1 : 0;
    return out;
}
