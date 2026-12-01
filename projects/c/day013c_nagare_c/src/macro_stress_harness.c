#include "macro_stress_harness.h"
#include "basel_liquidity_ratios.h"
#include "ccp_default_management.h"
#include "clearing_waterfall.h"
#include "collateral_eligibility_rules.h"
#include "collateral_pool.h"
#include "counterparty_credit.h"
#include "credit_valuation.h"
#include "cross_border_clearing.h"
#include "derivatives_compression.h"
#include "domain_analytics.h"
#include "eco_profiles.h"
#include "federation_governance.h"
#include "funding_liquidity_risk.h"
#include "fx_swap_basis.h"
#include "intraday_lsm.h"
#include "liquidity_lcr_nsfr.h"
#include "margin_procyclicality.h"
#include "market_microstructure.h"
#include "matrix_solvers.h"
#include "nonbank_intermediation.h"
#include "procyclical_feedback.h"
#include "repo_triparty.h"
#include "settlement_finality.h"
#include "sovereign_nexus.h"
#include "systemic_contagion_stress.h"
#include "treasury_cashflow.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static double clamp_mh(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double evaluate_disruption_composite(const NgRegistry *reg, const NgPairTable *pt,
                                            const NgModelTables *mt, int d, int p, int *out_ok) {
    NgDomainMetric hc = ng_analyze_collateral_haircut(reg, mt, d, 10, p);
    NgDomainMetric cg = ng_analyze_contagion_graph(reg, mt, d, p);
    NgDomainMetric rt = ng_analyze_rtgs_rails(reg, mt, d, 2, p);
    NgDomainMetric rp = ng_analyze_repo_markets(reg, mt, d, 2, p);
    NgDomainMetric lb = ng_analyze_liquidity_buffers(reg, mt, d, 10, p);
    NgDomainMetric rr = ng_analyze_resolution_regimes(reg, mt, d, p);
    NgDomainMetric ss = ng_analyze_supervisory_stress(reg, mt, d, p);

    NgBaselLiquidityReport blr = ng_basel_liquidity_evaluate(reg, mt, d, 10, 2, p);
    NgClearingVectorReport en = ng_solve_eisenberg_noe_60(reg, pt, mt, d, p);
    NgSystemicContagionReport scs = ng_systemic_contagion_run(reg, pt, mt, d, 10, p);
    NgDmpReport dmp = ng_ccp_dmp_simulate(reg, mt, d, 2, p, 2);
    NgFeedbackReport fb = ng_procyclical_feedback_run(reg, mt, d, 10, p, 6);
    NgCounterpartyCreditReport cc = ng_counterparty_credit_eval(reg, mt, d, 10, p);
    NgFundingRiskReport fl = ng_funding_liquidity_risk_eval(reg, mt, d, 2, p);
    NgMicrostructureReport mm = ng_market_microstructure_eval(reg, mt, d, 10, p);
    NgGovernanceReport gv = ng_federation_governance_audit(reg, mt, d, 2, p);

    int ok = (hc.passed && cg.passed && rt.passed && rp.passed && lb.passed && rr.passed && ss.passed &&
              isfinite(blr.basel_lcr) && isfinite(en.total_cleared) && isfinite(scs.total_systemic_loss_pct) &&
              isfinite(dmp.auction_recovery_pct) && isfinite(fb.margin_spiral_amp) &&
              isfinite(cc.mean_pd_bps) && isfinite(fl.wholesale_rollover_cliff_pct) &&
              isfinite(mm.mean_bid_ask_bps) && gv.compliant_ecosystems == NG_NUM_ECOSYSTEMS);
    if (out_ok) *out_ok = ok;

    double comp = 0.25 * ss.stress_score +
                  0.20 * (scs.total_systemic_loss_pct / 40.0) +
                  0.15 * (1.0 - clamp_mh(blr.basel_lcr / 1.5, 0.0, 1.0)) +
                  0.15 * (en.shortfall / (en.total_obligations + 1e-9)) +
                  0.15 * (1.0 - dmp.auction_recovery_pct) +
                  0.10 * clamp_mh((fb.margin_spiral_amp - 1.0) * 0.5, 0.0, 1.0);
    return clamp_mh(comp, 0.0, 1.0);
}

static void evaluate_category_vulnerabilities(const NgRegistry *reg, const NgModelTables *mt,
                                            double out_vuln[7]) {
    double sum[7] = {0.0};
    int cnt = 0;
    for (int d = 1; d < NG_NUM_DISRUPTIONS; d += 2) {
        NgCategoryProfile cats[7];
        ng_eco_profiles_compute(reg, mt, d, 0, cats);
        for (int c = 0; c < 7; ++c) {
            sum[c] += (1.0 - cats[c].category_resilience);
        }
        cnt++;
    }
    for (int c = 0; c < 7; ++c) {
        out_vuln[c] = (cnt > 0) ? (sum[c] / (double)cnt) : 0.0;
    }
}

NgMacroStressReport ng_macro_stress_harness_run(const NgRegistry *reg, const NgPairTable *pt,
                                                const NgModelTables *mt) {
    NgMacroStressReport rep;
    memset(&rep, 0, sizeof(rep));

    double p0_sum = 0.0;
    for (int d = 0; d < NG_NUM_DISRUPTIONS; ++d) {
        int ok = 0;
        double sev = evaluate_disruption_composite(reg, pt, mt, d, 0, &ok);
        rep.disruption_severity[d] = sev;
        p0_sum += sev;
        if (ok) rep.checks_passed++;
        if (sev > rep.worst_case_shortfall) rep.worst_case_shortfall = sev;
    }
    double p0_mean = p0_sum / (double)NG_NUM_DISRUPTIONS;

    int best_p = 0;
    double best_mit = -1.0;
    for (int p = 0; p < NG_NUM_POLICIES; ++p) {
        double p_sum = 0.0;
        for (int d = 0; d < NG_NUM_DISRUPTIONS; ++d) {
            int ok = 0;
            double sev = evaluate_disruption_composite(reg, pt, mt, d, p, &ok);
            p_sum += sev;
            if (ok) rep.checks_passed++;
        }
        double p_mean = p_sum / (double)NG_NUM_DISRUPTIONS;
        double mit = p0_mean - p_mean;
        rep.policy_mitigation[p] = mit;
        if (mit > best_mit) {
            best_mit = mit;
            best_p = p;
        }
    }
    rep.best_case_mitigation = best_mit;
    rep.most_effective_policy = best_p;

    evaluate_category_vulnerabilities(reg, mt, rep.category_vulnerability);
    int worst_c = 0;
    for (int c = 1; c < 7; ++c) {
        if (rep.category_vulnerability[c] > rep.category_vulnerability[worst_c]) worst_c = c;
    }
    rep.most_vulnerable_category = worst_c;
    return rep;
}

int ng_macro_stress_verify_policy_dominance(const NgMacroStressReport *rep) {
    if (!rep) return 0;
    if (rep->checks_passed < NG_NUM_DISRUPTIONS * (NG_NUM_POLICIES + 1)) return 0;
    if (rep->best_case_mitigation <= 0.0) return 0;
    if (rep->policy_mitigation[8] <= 0.0) return 0;
    return 1;
}

int ng_macro_stress_check_all_pillars(const NgRegistry *reg, const NgModelTables *mt, int d, int p) {
    NgLcrNsfrReport lcr = ng_lcr_nsfr_evaluate(reg, mt, d, 10, p);
    NgMarginProcyclicalReport mp = ng_margin_procyclicality_eval(reg, mt, d, 10, 2, p);
    NgSettlementFinalityReport sf = ng_settlement_finality_eval(reg, mt, d, 2, p);
    NgXvaReport xva = ng_credit_valuation_eval(reg, mt, d, 2, 2, p);
    NgTreasuryLadderReport tl = ng_treasury_cashflow_eval(reg, mt, d, 2, p);
    NgSovereignNexusReport sn = ng_sovereign_nexus_eval(reg, mt, d, 2, p);
    NgCompressionReport dc = ng_derivatives_compression_eval(reg, mt, 2, p);
    NgNbfiReport nb = ng_nonbank_intermediation_eval(reg, mt, d, 10, p);
    NgCrossBorderReport cb = ng_cross_border_clearing_eval(reg, mt, d, 2, p);
    NgCollateralPoolReport cp = ng_collateral_pool_evaluate(reg, mt, d, 10, p);
    NgWaterfallResult wf = ng_clearing_waterfall_run(reg, mt, d, 2, p, 2);
    NgEligibilityReport elg = ng_collateral_eligibility_audit(reg, mt, d, 10, p);
    NgRepoTripartyReport rp = ng_repo_triparty_eval(reg, mt, d, 10, p);
    NgFxSwapReport fx = ng_fx_swap_basis_eval(reg, mt, d, 2, p);
    NgLsmReport lsm = ng_intraday_lsm_solve(reg, mt, d, 2, p);

    int ok = (lcr.lcr_ratio > 0.0 && mp.raw_im > 0.0 && sf.dvp_model3_rate > 0.0 &&
              isfinite(xva.total_xva_bps) && tl.survival_horizon_days > 0.0 &&
              sn.doom_loop_multiplier >= 1.0 && dc.compressed_notional > 0.0 &&
              nb.gate_probability >= 0.0 && cb.pooling_efficiency > 0.0 &&
              cp.effective_pledge_value > 0.0 && wf.defaulter_im_used >= 0.0 &&
              elg.bilateral_eligible_count > 0 && rp.gc_basket_fill_pct > 0.0 &&
              fx.pvp_settled_ratio > 0.0 && lsm.throughput_pct > 0.0) ? 1 : 0;
    return ok;
}

int ng_macro_stress_write_summary(const char *path, const NgMacroStressReport *rep) {
    if (!path || !rep) return 0;
    FILE *fp = fopen(path, "w");
    if (!fp) return 0;
    fprintf(fp, "{\n  \"worst_case_shortfall\": %.5f,\n  \"best_case_mitigation\": %.5f,\n",
            rep->worst_case_shortfall, rep->best_case_mitigation);
    fprintf(fp, "  \"most_effective_policy\": \"P%d\",\n  \"most_vulnerable_category\": %d,\n",
            rep->most_effective_policy, rep->most_vulnerable_category);
    fprintf(fp, "  \"checks_passed\": %d\n}\n", rep->checks_passed);
    fclose(fp);
    return 1;
}
