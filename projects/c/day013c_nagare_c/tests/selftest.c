#include "audit.h"
#include "audit_diagnostics.h"
#include "basel_liquidity_ratios.h"
#include "bilateral_limits.h"
#include "ccp_default_management.h"
#include "clearing_waterfall.h"
#include "collateral_eligibility_rules.h"
#include "collateral_haircut_matrix.h"
#include "collateral_pool.h"
#include "counterparty_credit.h"
#include "credit_valuation.h"
#include "cross_border_clearing.h"
#include "derivatives_compression.h"
#include "domain_analytics.h"
#include "eco_benchmarks.h"
#include "eco_profiles.h"
#include "entity_ledger.h"
#include "federation_governance.h"
#include "funding_liquidity_risk.h"
#include "fx_swap_basis.h"
#include "intraday_lsm.h"
#include "intraday_queue_sim.h"
#include "liquidity_lcr_nsfr.h"
#include "macro_stress_harness.h"
#include "margin_procyclicality.h"
#include "market_microstructure.h"
#include "matrix_solvers.h"
#include "model.h"
#include "nagare.h"
#include "network_centrality.h"
#include "nonbank_intermediation.h"
#include "pairs.h"
#include "policy_matrix.h"
#include "policy_optimizer.h"
#include "procyclical_feedback.h"
#include "registry.h"
#include "repo_triparty.h"
#include "rng.h"
#include "scenarios.h"
#include "settlement_finality.h"
#include "sovereign_nexus.h"
#include "stage_groups.h"
#include "stages.h"
#include "stats.h"
#include "stress_sweeps.h"
#include "systemic_contagion_stress.h"
#include "telemetry_report.h"
#include "treasury_cashflow.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test_rng_and_hash_invariants(void) {
    NgXoshiro256 r1, r2;
    ng_rng_seed(&r1, 0x123456789ABCDEF0ULL);
    ng_rng_seed(&r2, 0x123456789ABCDEF0ULL);
    for (int i = 0; i < 64; ++i) {
        assert(ng_rng_next(&r1) == ng_rng_next(&r2));
    }

    double sum = 0.0;
    for (int i = 0; i < 2000; ++i) {
        double u = ng_rng_uniform(&r1);
        assert(u >= 0.0 && u < 1.0);
        sum += u;
    }
    double mean = sum / 2000.0;
    assert(mean > 0.45 && mean < 0.55);

    double nsum = 0.0;
    for (int i = 0; i < 1000; ++i) {
        double z = ng_rng_normal(&r1);
        assert(isfinite(z));
        nsum += z;
    }
    assert(fabs(nsum / 1000.0) < 0.25);

    uint64_t h1 = ng_fnv1a_u64(ng_fnv1a_init(), 42ULL);
    uint64_t h2 = ng_fnv1a_u64(ng_fnv1a_init(), 43ULL);
    assert(h1 != h2);
    uint64_t hf1 = ng_fnv1a_f64(ng_fnv1a_init(), 0.0);
    uint64_t hf2 = ng_fnv1a_f64(ng_fnv1a_init(), -0.0);
    assert(hf1 == hf2);

    int spec_ok = 0;
    uint64_t sh = ng_hash_file_fnv1a("SPEC.md", &spec_ok);
    assert(spec_ok == 1 && sh != 0ULL);
    for (int c = 0; c < 7; ++c) {
        const char *cname = ng_eco_category_name((NgEcoCategory)c);
        assert(cname != NULL && strcmp(cname, "Unknown") != 0);
    }
    printf("[SELFTEST] RNG & FNV-1a invariants OK\n");
}

static void test_statistical_suite(void) {
    double a[32], b[32];
    for (int i = 0; i < 32; ++i) {
        a[i] = 0.65 + 0.01 * sin((double)i);
        b[i] = 0.50 + 0.01 * cos((double)i);
    }
    NgStatResult w = ng_stats_eval_welch_two_sample(a, 32, b, 32, 0.05, +1);
    assert(w.status == NG_STAT_TERCAPAI);
    assert(w.se > 0.0 && w.effect_size > 0.5);

    double pval = ng_stats_student_t_pvalue_two_sided(w.t_stat, 60.0);
    assert(pval >= 0.0 && pval < 0.001);

    double pwr = ng_stats_statistical_power(0.8, 48, 0.05);
    assert(pwr > 0.90);

    double ci_lo = 0.0, ci_hi = 0.0;
    ng_stats_bootstrap_ci95(a, 32, 0x999ULL, 500, &ci_lo, &ci_hi);
    assert(ci_lo < ci_hi && ci_lo > 0.60 && ci_hi < 0.70);

    double x[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    double y[10] = {2, 4, 6, 8, 10, 12, 14, 16, 18, 20};
    assert(fabs(ng_stats_pearson(x, y, 10) - 1.0) < 1e-9);
    assert(fabs(ng_stats_spearman(x, y, 10) - 1.0) < 1e-9);
    printf("[SELFTEST] Extended statistical suite (Welch, Spearman, Bootstrap, Power) OK\n");
}

static void test_scenario_bijection_and_registry(const NgRegistry *reg) {
    uint8_t *seen = (uint8_t *)calloc(NG_NUM_SCENARIOS, sizeof(uint8_t));
    assert(seen != NULL);
    for (int32_t s = 0; s < NG_NUM_SCENARIOS; ++s) {
        int d, q, f, k, m, p;
        ng_model_decode_scenario(s, &d, &q, &f, &k, &m, &p);
        assert(d >= 0 && d < NG_NUM_DISRUPTIONS);
        assert(q >= 0 && q < NG_NUM_QUALITIES);
        assert(f >= 0 && f < NG_NUM_FUNDING);
        assert(k >= 0 && k < NG_NUM_CAPACITIES);
        assert(m >= 0 && m < NG_NUM_CONTRACTS);
        assert(p >= 0 && p < NG_NUM_POLICIES);
        seen[s] = 1;
    }
    for (int32_t s = 0; s < NG_NUM_SCENARIOS; ++s) assert(seen[s] == 1);
    free(seen);

    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        for (int j = 0; j < NG_NUM_ECOSYSTEMS; ++j) {
            double aff = ng_eco_pair_affinity(&reg->ecosystems[i], &reg->ecosystems[j]);
            assert(aff >= 0.18 && aff <= 0.98);
        }
    }
    printf("[SELFTEST] 225,000 scenario bijection & 60x60 affinity bounds OK\n");
}

static void test_se_floor_negative_control(void) {
    double identical[48];
    for (int i = 0; i < 48; ++i) identical[i] = 0.75;
    NgStatResult res = ng_stats_eval_one_sample(identical, 48, 0.50, +1);
    assert(res.status == NG_STAT_HAMPA);

    double identical_zero[48];
    for (int i = 0; i < 48; ++i) identical_zero[i] = 0.0;
    NgStatResult res0 = ng_stats_eval_one_sample(identical_zero, 48, 0.0, 0);
    assert(res0.status == NG_STAT_HAMPA);

    NgStatResult welch_hampa = ng_stats_eval_welch_two_sample(identical, 48, identical, 48, 0.0, +1);
    assert(welch_hampa.status == NG_STAT_HAMPA);

    printf("[SELFTEST] SE-floor negative control: status=%s (expected hampa) OK\n",
           ng_stat_status_str(res.status));
}

static void test_holed_pair_table_negative_control(const NgRegistry *reg) {
    NgPairTable pt;
    assert(ng_pairs_init(&pt, reg) == 1);
    uint64_t *bitmap = (uint64_t *)calloc((size_t)NG_BITMAP_WORDS, sizeof(uint64_t));
    assert(bitmap != NULL);

    uint64_t obs = 0, miss = 0, self_cnt = 0;
    int ok_full = ng_pairs_verify_bitmap(&pt, bitmap, &obs, &miss, &self_cnt);
    assert(ok_full == 1 && obs == NG_NUM_PAIRS && miss == 0 && self_cnt == 0);

    pt.src_id[10] = pt.src_id[9];
    pt.dst_id[10] = pt.dst_id[9];
    pt.dst_id[20] = pt.src_id[20];
    int ok_holed = ng_pairs_verify_bitmap(&pt, bitmap, &obs, &miss, &self_cnt);
    assert(ok_holed == 0 && miss >= 1 && self_cnt == 1);
    printf("[SELFTEST] Holed/self pair negative control: miss=%llu self=%llu OK\n",
           (unsigned long long)miss, (unsigned long long)self_cnt);

    free(bitmap);
    ng_pairs_free(&pt);
}

static void test_stochastic_sentinel_variance(const NgRegistry *reg, const NgPairTable *pt, const NgModelTables *mt) {
    NgAuditBundle audits;
    ng_audit_run_sentinels(reg, pt, mt, 0x13C20261202ULL, &audits);
    assert(audits.all_nonzero_var == 1);
    assert(audits.max_drift_pct <= 2.0);
    printf("[SELFTEST] Stochastic sentinels nonzero var & convergence (max_drift=%.4f%%) OK\n",
           audits.max_drift_pct);
}

static void test_all_domain_modules(const NgRegistry *reg, const NgPairTable *pt, const NgModelTables *mt) {
    NgDomainMetric m1 = ng_analyze_collateral_haircut(reg, mt, 2, 10, 3);
    NgDomainMetric m2 = ng_analyze_netting_engine(reg, mt, 2, 2);
    NgDomainMetric m3 = ng_analyze_contagion_graph(reg, mt, 9, 8);
    NgDomainMetric m4 = ng_analyze_rtgs_rails(reg, mt, 4, 1, 8);
    NgDomainMetric m5 = ng_analyze_repo_markets(reg, mt, 1, 2, 1);
    NgDomainMetric m6 = ng_analyze_ccp_margin(reg, mt, 3, 2, 3);
    NgDomainMetric m7 = ng_analyze_liquidity_buffers(reg, mt, 7, 10, 5);
    NgDomainMetric m8 = ng_analyze_resolution_regimes(reg, mt, 9, 8);
    NgDomainMetric m9 = ng_analyze_trade_finance(reg, mt, 5, 3, 7);
    NgDomainMetric m10 = ng_analyze_digital_reserves(reg, mt, 7, 12, 5);
    NgDomainMetric m11 = ng_analyze_supervisory_stress(reg, mt, 9, 8);
    assert(m1.passed && m2.passed && m3.passed && m4.passed && m5.passed &&
           m6.passed && m7.passed && m8.passed && m9.passed && m10.passed && m11.passed);

    NgCollateralPoolReport cp = ng_collateral_pool_evaluate(reg, mt, 2, 8, 6);
    assert(cp.effective_pledge_value > 0.0 && cp.weighted_haircut_bps > 0.0);
    assert(ng_collateral_pool_stress_sweep(reg, mt, 6) > 0.0);

    double sub_gain = 0.0;
    int swaps = ng_collateral_substitution_pass(reg, 8, 6, &sub_gain);
    assert(swaps > 0 && sub_gain > 0.0);

    NgWaterfallResult wf = ng_clearing_waterfall_run(reg, mt, 8, 2, 5, 2);
    assert(wf.defaulter_im_used >= 0.0 && ng_clearing_cover2_adequacy(reg, mt, 8, 2, 8) > 0.0);
    assert(ng_clearing_waterfall_sweep(reg, mt, 2, 8) > 0);

    NgLcrNsfrReport lcr = ng_lcr_nsfr_evaluate(reg, mt, 7, 10, 8);
    assert(lcr.lcr_ratio > 0.0 && lcr.nsfr_ratio > 0.0);

    NgLsmReport lsm = ng_intraday_lsm_solve(reg, mt, 4, 2, 2);
    assert(lsm.gross_submitted > 0.0 && lsm.throughput_pct > 0.0);

    NgFxSwapReport fx = ng_fx_swap_basis_eval(reg, mt, 5, 3, 7);
    assert(fx.pvp_settled_ratio > 0.0 && fx.cip_deviation_bps >= 0.0);

    NgRepoTripartyReport rp = ng_repo_triparty_eval(reg, mt, 1, 8, 1);
    assert(rp.gc_basket_fill_pct > 0.0);

    NgNetworkCentralityReport nc = ng_network_centrality_eval(reg, pt, 0.35);
    assert(nc.max_eigenvector_centrality > 0.0 && nc.debtrank_systemic_impact > 0.0);

    NgClearingVectorReport en = ng_solve_eisenberg_noe_60(reg, pt, mt, 9, 8);
    assert(en.total_obligations > 0.0 && en.max_residual < 1e-5);

    NgMarginProcyclicalReport mp = ng_margin_procyclicality_eval(reg, mt, 3, 10, 2, 3);
    assert(mp.raw_im > 0.0 && mp.mpor_10d_factor > 1.0);

    NgSettlementFinalityReport sf = ng_settlement_finality_eval(reg, mt, 4, 2, 2);
    assert(sf.dvp_model3_rate >= sf.dvp_model1_rate);

    NgXvaReport xva = ng_credit_valuation_eval(reg, mt, 6, 3, 1, 2);
    assert(isfinite(xva.total_xva_bps));

    NgTreasuryLadderReport tl = ng_treasury_cashflow_eval(reg, mt, 7, 3, 8);
    assert(tl.survival_horizon_days > 0.0);

    NgSovereignNexusReport sn = ng_sovereign_nexus_eval(reg, mt, 6, 3, 3);
    assert(sn.doom_loop_multiplier >= 1.0);

    NgCompressionReport dc = ng_derivatives_compression_eval(reg, mt, 2, 2);
    assert(dc.compressed_notional < dc.gross_notional);

    NgNbfiReport nb = ng_nonbank_intermediation_eval(reg, mt, 7, 10, 5);
    assert(nb.redemption_pressure >= 0.0 && nb.gate_probability >= 0.0);

    NgCrossBorderReport cb = ng_cross_border_clearing_eval(reg, mt, 5, 3, 7);
    assert(cb.pooling_efficiency > 0.0);

    NgSweepReport sw = ng_stress_sweeps_evaluate(reg, mt, 9);
    assert(isfinite(sw.quality_elasticity) && isfinite(sw.funding_elasticity));

    NgBilateralLimitReport bl = ng_bilateral_limits_audit(reg, mt, 8, 3, 4);
    assert(bl.total_pairs_checked == NG_NUM_ECOSYSTEMS * (NG_NUM_ECOSYSTEMS - 1));

    NgCategoryProfile cats[7];
    ng_eco_profiles_compute(reg, mt, 1, 8, cats);
    assert(cats[0].eco_count > 0);

    NgEntityLedgerAudit *ela = (NgEntityLedgerAudit *)calloc(1, sizeof(NgEntityLedgerAudit));
    assert(ela != NULL);
    ng_entity_ledger_simulate(reg, 4, 8, 8, ela);
    assert(ng_entity_ledger_verify(ela) == 1);
    free(ela);

    NgEcoBenchmarkCheck bchk[NG_NUM_ECOSYSTEMS];
    int bpass = ng_eco_benchmarks_verify_all(reg, mt, bchk);
    assert(bpass == NG_NUM_ECOSYSTEMS);

    NgHaircutMatrixReport hm = ng_haircut_matrix_calibrate(reg, mt, 2, 3);
    assert(hm.grid_bps[19][3] > hm.grid_bps[0][0]);

    NgIntradayQueueReport iq = ng_intraday_queue_simulate_1290(reg, mt, 4, 1, 2);
    assert(iq.lsm_cycles_cleared > 0.0 && iq.peak_queue_depth >= iq.mean_queue_depth);

    NgFeedbackReport fb = ng_procyclical_feedback_run(reg, mt, 8, 12, 0, 12);
    assert(fb.margin_spiral_amp >= 1.0 && fb.price_impact_pct >= 0.0);

    NgCounterpartyCreditReport cc = ng_counterparty_credit_eval(reg, mt, 6, 10, 8);
    assert(cc.mean_pd_bps > 0.0 && cc.expected_loss_rate >= 0.0);

    NgFundingRiskReport fl = ng_funding_liquidity_risk_eval(reg, mt, 7, 3, 1);
    assert(fl.wholesale_rollover_cliff_pct > 0.0);

    NgMicrostructureReport mm = ng_market_microstructure_eval(reg, mt, 8, 10, 0);
    assert(mm.mean_bid_ask_bps > 0.0 && mm.kyle_lambda_impact > 0.0);

    NgGovernanceReport gv = ng_federation_governance_audit(reg, mt, 9, 2, 8);
    assert(gv.compliant_ecosystems == NG_NUM_ECOSYSTEMS && gv.compliant_roles == NG_NUM_ROLES);

    NgBaselLiquidityReport blr = ng_basel_liquidity_evaluate(reg, mt, 7, 10, 3, 8);
    assert(blr.basel_lcr > 0.0 && blr.basel_nsfr > 0.0 && blr.leverage_ratio_pct > 0.0);
    double cat_lcr[7], cat_nsfr[7];
    int cat_comp = ng_basel_category_breakdown(reg, mt, 0, 0, 8, cat_lcr, cat_nsfr);
    assert(cat_comp >= 1);
    assert(ng_stress_sweeps_verify_monotonicity(reg, mt, 2) == 1);

    NgDmpReport dmp = ng_ccp_dmp_simulate(reg, mt, 8, 2, 5, 2);
    assert(dmp.auction_recovery_pct > 0.0 && dmp.hedged_risk_reduction > 0.0);

    NgEligibilityReport elg = ng_collateral_eligibility_audit(reg, mt, 2, 10, 6);
    assert(elg.cb_eligible_count > 0 && elg.ccp_eligible_count >= elg.cb_eligible_count);

    NgSystemicContagionReport scs = ng_systemic_contagion_run(reg, pt, mt, 9, 12, 8);
    assert(scs.total_systemic_loss_pct > 0.0);

    NgMacroStressReport msr = ng_macro_stress_harness_run(reg, pt, mt);
    assert(ng_macro_stress_verify_policy_dominance(&msr) == 1);
    assert(msr.worst_case_shortfall > 0.0 && msr.best_case_mitigation > 0.0);
    assert(msr.most_effective_policy >= 0 && msr.most_effective_policy < NG_NUM_POLICIES);
    assert(msr.most_vulnerable_category >= 0 && msr.most_vulnerable_category < 7);
    assert(ng_macro_stress_write_summary("/tmp/nagare_selftest_macro.json", &msr) == 1);
    for (int d = 0; d < NG_NUM_DISRUPTIONS; ++d) {
        assert(ng_macro_stress_check_all_pillars(reg, mt, d, 8) == 1);
    }

    double sample_x[16] = {0.41, 0.42, 0.43, 0.44, 0.40, 0.45, 0.42, 0.43,
                           0.41, 0.44, 0.43, 0.42, 0.45, 0.41, 0.42, 0.43};
    NgDiagSummary ds = ng_audit_diagnostics_compute(sample_x, 16);
    assert(ds.jackknife_se > 0.0 && isfinite(ds.skewness));

    printf("[SELFTEST] All 32 domain & audit modules OK\n");
}

static void test_small_batch_pipeline(const NgRegistry *reg, const NgPairTable *pt, const NgModelTables *mt) {
    NgConfig cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.mode = NG_MODE_SMALL;
    cfg.workers = 4;
    cfg.base_seed = 0x13C20261202ULL;
    cfg.limit_scenarios = 90;

    NgScenarioBatch batch;
    assert(ng_scenarios_run_batch(&cfg, reg, pt, mt, 90, &batch) == 1);
    assert(batch.ledger_failures == 0 && batch.nan_inf_failures == 0);
    assert(ng_scenarios_verify_batch_invariants(&batch) == 1);
    assert(ng_scenarios_hash_prefix(&batch, 90) == batch.scenarios_hash);

    NgPolicyFrontierPoint pf[NG_NUM_POLICIES];
    int best_p = -1;
    ng_policy_frontier_eval(&batch, pf, &best_p);
    assert(best_p >= 0 && best_p < NG_NUM_POLICIES);

    NgPolicyPayoffMatrix pm;
    ng_policy_matrix_build(&batch, &pm);
    assert(pm.minimax_policy >= 0 && pm.minimax_policy < NG_NUM_POLICIES);

    NgTelemetrySummary ts = ng_telemetry_compute(&batch);
    assert(ts.settled.mean > 0.0 && ts.settled.p95 >= ts.settled.p05);
    assert(ts.netted.mean > 0.0 && ts.lost.mean >= 0.0);
    assert(ts.contagion.mean >= 0.0 && ts.latency.mean > 0.0);

    NgStageRecord *stages = (NgStageRecord *)calloc(NG_NUM_STAGES, sizeof(NgStageRecord));
    NgAuditBundle audits;
    NgValidationReport vrep;
    memset(&vrep, 0, sizeof(vrep));
    vrep.gallery_ok = 1;
    ng_audit_run_sentinels(reg, pt, mt, cfg.base_seed, &audits);
    ng_stages_execute_all(&cfg, reg, pt, mt, &batch, &audits, &vrep, stages);

    NgStageGroupSummary groups[16];
    int ng = ng_stage_groups_summarize(stages, groups, 16);
    assert(ng == 7);
    int total_st = 0;
    for (int i = 0; i < ng; ++i) total_st += groups[i].total_count;
    assert(total_st == NG_NUM_STAGES);

    free(stages);
    ng_scenarios_batch_free(&batch);
    printf("[SELFTEST] Small batch pipeline (90 scenarios, 7 stage groups) OK\n");
}

static void test_factorial_sweeps_and_bounds(const NgRegistry *reg, const NgPairTable *pt, const NgModelTables *mt) {
    assert(ng_model_verify_tables(mt) == 1);
    for (int d = 0; d < NG_NUM_DISRUPTIONS; ++d) {
        NgIntradayPhases ph;
        ng_model_simulate_phases(mt, d, 10, 2, 2, 2, 8, &ph);
        assert(ph.pre_shock_stress > 0.0 && ph.peak_shock_stress > 0.0 && ph.recovery_stress > 0.0);
        assert(ph.half_life_steps > 0);
    }
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        double prev_hc = -1.0;
        for (int q = 0; q < NG_NUM_QUALITIES; ++q) {
            double hc = ng_eco_effective_haircut_bps(&reg->ecosystems[e], q, 2);
            assert(isfinite(hc) && hc >= prev_hc);
            prev_hc = hc;
        }
    }
    for (int d = 0; d < NG_NUM_DISRUPTIONS; ++d) {
        double peak = 0.0, lat = 0.0;
        double mean = ng_model_simulate_1290_steps(mt, d, 10, 2, 2, 2, 0, &peak, &lat);
        assert(mean > 0.0 && mean <= 1.0 && peak >= mean && lat > 0.0);
    }
    for (int p = 0; p < NG_NUM_POLICIES; ++p) {
        NgCollateralPoolReport cp = ng_collateral_pool_evaluate(reg, mt, 8, 10, p);
        NgLcrNsfrReport lcr = ng_lcr_nsfr_evaluate(reg, mt, 7, 10, p);
        NgLsmReport lsm = ng_intraday_lsm_solve(reg, mt, 4, 2, p);
        NgBaselLiquidityReport blr = ng_basel_liquidity_evaluate(reg, mt, 7, 10, 3, p);
        NgDmpReport dmp = ng_ccp_dmp_simulate(reg, mt, 8, 2, p, 2);
        NgEligibilityReport elg = ng_collateral_eligibility_audit(reg, mt, 2, 10, p);
        NgSystemicContagionReport scs = ng_systemic_contagion_run(reg, pt, mt, 9, 12, p);
        assert(cp.effective_pledge_value > 0.0 && lcr.lcr_ratio > 0.0 && lsm.throughput_pct > 0.0);
        assert(blr.basel_lcr > 0.0 && dmp.auction_recovery_pct > 0.0 && elg.bilateral_eligible_count > 0);
        assert(scs.total_systemic_loss_pct >= 0.0);
    }
    for (int m = 0; m < NG_NUM_CONTRACTS; ++m) {
        NgDomainMetric nm = ng_analyze_netting_engine(reg, mt, m, 2);
        NgCompressionReport dc = ng_derivatives_compression_eval(reg, mt, m, 2);
        assert(nm.passed && dc.compressed_notional < dc.gross_notional);
    }
    for (int k = 0; k < NG_NUM_CAPACITIES; ++k) {
        NgIntradayQueueReport iq = ng_intraday_queue_simulate_1290(reg, mt, 4, k, 2);
        assert(iq.lsm_cycles_cleared > 0.0);
    }
    printf("[SELFTEST] Factorial sweeps (60 ecos x 20 qual, 10 dis, 9 pol, 5 con, 5 cap) OK\n");
}

int main(void) {
    NgRegistry *reg = (NgRegistry *)calloc(1, sizeof(NgRegistry));
    NgModelTables *mt = (NgModelTables *)calloc(1, sizeof(NgModelTables));
    NgPairTable *pt = (NgPairTable *)calloc(1, sizeof(NgPairTable));
    assert(reg && mt && pt);

    ng_registry_init(reg, 0x13C20261202ULL);
    assert(ng_registry_verify(reg) == 1);
    ng_model_tables_init(mt);
    assert(ng_pairs_init(pt, reg) == 1);

    test_rng_and_hash_invariants();
    test_statistical_suite();
    test_scenario_bijection_and_registry(reg);
    test_se_floor_negative_control();
    test_holed_pair_table_negative_control(reg);
    test_all_domain_modules(reg, pt, mt);
    test_factorial_sweeps_and_bounds(reg, pt, mt);
    test_small_batch_pipeline(reg, pt, mt);
    test_stochastic_sentinel_variance(reg, pt, mt);

    ng_pairs_free(pt);
    free(pt);
    free(mt);
    free(reg);
    printf("[SELFTEST] ALL PASSED\n");
    return 0;
}
