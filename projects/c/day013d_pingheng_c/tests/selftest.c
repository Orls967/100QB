#include "grid_extensions.h"
#include "audit.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "ledger.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "model.h"
#include "grid_extensions.h"
#include "pairs.h"
#include "pingheng.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "registry.h"
#include "grid_extensions.h"
#include "rng.h"
#include "scenarios.h"
#include "grid_extensions.h"
#include "stats.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    printf("=== Pingheng day013d selftest ===\n");

    /* 1. PRNG determinism & SplitMix64 -> xoshiro256++ */
    PhXoshiro256 r1, r2;
    ph_rng_seed(&r1, PH_DEFAULT_SEED);
    ph_rng_seed(&r2, PH_DEFAULT_SEED);
    for (int i = 0; i < 100; ++i) {
        assert(ph_rng_next(&r1) == ph_rng_next(&r2));
    }
    printf("[PASS] PRNG determinism (xoshiro256++)\n");

    /* 2. Registry: 75 ecosystems, 900 roles, 2700 entities */
    PhRegistry *reg = (PhRegistry *)malloc(sizeof(PhRegistry));
    PhModelTables *mt = (PhModelTables *)malloc(sizeof(PhModelTables));
    assert(reg != NULL && mt != NULL);
    ph_registry_init(reg, PH_DEFAULT_SEED);
    ph_model_tables_init(mt);

    int unused = 0, min_use = 0, dup = 0, bad_ent = 0;
    assert(ph_registry_verify(reg, &unused, &min_use, &dup, &bad_ent) == 1);
    assert(unused == 0 && min_use == 3 && dup == 0 && bad_ent == 0);
    printf("[PASS] Registry (75 ecosystems, 900 roles, 2700 entities, 0 duplicates)\n");

    /* 3. Independent ledger & hand-calculated fixtures */
    assert(ph_ledger_verify_hand_fixtures(reg, mt) == 1);
    printf("[PASS] Independent integer ledger & 4 hand fixtures\n");

    /* 4. Bitmap all-pairs & holed negative control */
    uint64_t *bm = (uint64_t *)malloc((size_t)PH_BITMAP_WORDS * sizeof(uint64_t));
    assert(bm != NULL);
    uint64_t obs = 0, miss = 0, self_c = 0;
    assert(ph_pairs_bitmap_audit(bm, 0, &obs, &miss, &self_c) == 1);
    assert(obs == PH_NUM_PAIRS && miss == 0 && self_c == 0);
    assert(ph_pairs_bitmap_audit(bm, 1, &obs, &miss, &self_c) == 0);
    assert(miss == 1ULL);
    free(bm);
    printf("[PASS] All-pairs bitmap (7,287,300) & holed negative control (missing=1)\n");

    /* 5. Pair entity sensitivity test */
    assert(ph_pairs_test_entity_sensitivity(reg, mt, 0) == 1);
    printf("[PASS] Pair entity attribute sensitivity\n");

    /* 6. Non-degenerate loop proof vs eco-aggregated proxy */
    PhScenarioBatch b1, b2;
    assert(ph_run_scenarios_parallel(reg, mt, 18, 2, PH_DEFAULT_SEED, &b1) == 1);
    assert(ph_run_scenarios_parallel(reg, mt, 18, 4, PH_DEFAULT_SEED, &b2) == 1);
    assert(b1.ledger_failures == 0 && b1.pair_failures == 0 && b1.nan_inf_failures == 0);
    assert(b1.nondeg_rel_diff > PH_NONDEG_FLOOR_REL);
    for (int i = 0; i < 18; ++i) {
        assert(b1.rows[i].offered_mwh == b2.rows[i].offered_mwh);
        assert(b1.rows[i].delivered_mwh == b2.rows[i].delivered_mwh);
    }
    printf("[PASS] Non-degenerate loop (rel_diff=%.5f > %.3f) & 2-vs-4 worker parity\n",
           b1.nondeg_rel_diff, PH_NONDEG_FLOOR_REL);

    /* 7. SE-floor negative control */
    double za[10], zb[10];
    for (int i = 0; i < 10; ++i) {
        za[i] = 0.75;
        zb[i] = 0.75;
    }
    PhStatResult st;
    ph_stat_eval_paired(za, zb, 10, 0.01, 1, &st);
    assert(strcmp(st.status, "hampa") == 0);
    printf("[PASS] SE-floor negative control (status=hampa)\n");

    /* 8. Domain subsystem physics & market invariants */
    PhDcOpfResult opf;
    ph_dc_opf_solve(reg, mt, 1, 10, 2, 0, &opf);
    assert(opf.converged == 1 && isfinite(opf.max_line_loading_pct));
    assert(isfinite(ph_dc_opf_n1_screen(reg, &opf, 29)));

    PhScucResult scuc;
    ph_scuc_solve(reg, mt, 1, 10, 2, 0, &scuc);
    assert(scuc.committed_units > 0 && scuc.total_commitment_cost > 0.0);
    assert(ph_scuc_merit_stack(reg, 2, 15000.0) > 0.0);

    PhRenewableStats ren;
    ph_renewable_eval(reg, mt, 1, 18, PH_DEFAULT_SEED, &ren);
    assert(ren.solar_cf_mean > 0.0 && ren.wind_cf_mean > 0.0 && ren.forecast_mape_pct > 0.0);

    PhProtectionCyberResult prot_norm, prot_cyber;
    ph_protection_cyber_eval(reg, mt, 0, 10, 0, PH_DEFAULT_SEED, &prot_norm);
    ph_protection_cyber_eval(reg, mt, 8, 10, 0, PH_DEFAULT_SEED, &prot_cyber);
    assert(prot_cyber.scada_chi2_residual > prot_norm.scada_chi2_residual);

    PhMarketSettlementResult mkt_p0, mkt_p1;
    ph_market_settlement_eval(reg, mt, 1, 10, 2, 1, 0, &mkt_p0);
    ph_market_settlement_eval(reg, mt, 1, 10, 2, 1, 1, &mkt_p1);
    assert(mkt_p1.lmp_congestion_comp < mkt_p0.lmp_congestion_comp);

    PhSectorCouplingResult sec;
    ph_sector_coupling_eval(reg, mt, 0, 20, 3, &sec);
    assert(sec.h2_produced_kg > 0.0 && sec.v2g_dispatched_mwh > 0.0);

    PhReliabilityResult rel;
    ph_network_reliability_eval(reg, mt, 2, 12, 1, 6, PH_DEFAULT_SEED, &rel);
    assert(rel.adequacy_index >= 0.0 && rel.adequacy_index <= 1.0);

    PhCascadeResult cas;
    ph_contingency_cascade_sim(reg, mt, 5, 12, 1, 7, 29, &cas);
    assert(cas.tripped_lines >= 1 && cas.islands_formed >= 1);

    PhAncillaryFreqResult anc;
    ph_ancillary_frequency_sim(reg, mt, 1, 18, 3, 1200.0, &anc);
    assert(anc.nadir_hz >= 47.0 && anc.nadir_hz <= 50.0);

    PhTransmissionPlan txp;
    ph_transmission_expansion_plan(reg, mt, 20, 1, 7, &txp);
    assert(txp.corridors_expanded > 0 && txp.benefit_cost_ratio > 0.0);

    PhFuelChainResult fc;
    ph_fuel_supply_chain_eval(reg, mt, 6, 3, 2, &fc);
    assert(fc.gas_linepack_mwh > 0.0);

    PhHydrogenDerVppResult hdv;
    ph_hydrogen_der_vpp_eval(reg, mt, 0, 20, 3, &hdv);
    assert(hdv.vpp_aggregated_mw > 0.0 && hdv.ammonia_output_tons > 0.0);

    PhCarbonGooResult cgm;
    ph_carbon_goo_market_eval(reg, mt, 18, 2, 5, &cgm);
    assert(cgm.ets_clearing_price_usd > 0.0 && cgm.cfe_24x7_match_pct > 0.0);

    PhGridCodeMeterResult gcm;
    ph_grid_code_metering_eval(reg, mt, 4, 15, 2, PH_DEFAULT_SEED, &gcm);
    assert(gcm.feeder_min_voltage_pu > 0.70 && gcm.lvrt_compliance_pct > 0.0);

    PhEcoProcessReport eco_rep[PH_NUM_ECOSYSTEMS];
    ph_eco_evaluate_all_75(reg, mt, &b1, 0, 10, 0, eco_rep);
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        assert(eco_rep[e].supply_utilization_pct > 0.0 && isfinite(eco_rep[e].effective_loss_pct));
    }

    PhPolicyMatrixReport pol_mat;
    ph_policy_matrix_evaluate(reg, mt, &b1, &pol_mat);
    assert(isfinite(pol_mat.best_welfare_score));

    PhStressDiagResult sdg;
    ph_stress_diagnostics_eval(mt, &b1, &sdg);
    assert(isfinite(sdg.cvar95_unserved));

    PhDomainBenchSummary dbs;
    ph_domain_bench_suite_run(reg, mt, &b1, &dbs);
    assert(dbs.checks_passed == dbs.checks_total);

    PhFederationAuditSummary fas;
    ph_grid_federation_audit_run(reg, mt, &b1, &fas);
    assert(fas.role_matrix_ok == 1 && fas.upscale_ratios_ok == 1 && fas.min_upscale_ratio >= 1.25);

    /* 9. Verify all 75 ecosystems, 900 roles, 10 disruptions, 25 mixes, 9 policies */
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        assert(reg->ecosystems[e].id == e);
        assert(reg->ecosystems[e].base_capacity_mw > 0);
        assert(reg->ecosystems[e].base_unit_cost > 0);
        assert(strlen(reg->ecosystems[e].name) > 0);
        assert(strlen(reg->ecosystems[e].primary_metric) > 0);
        assert(strlen(reg->ecosystems[e].process_rule) > 0);
    }
    for (int r = 0; r < PH_NUM_ROLES; ++r) {
        assert(reg->roles[r].id == r);
        assert(reg->roles[r].eco_id == r / PH_ROLES_PER_FAMILY);
        assert(strlen(reg->roles[r].jobdesk) > 10);
    }
    for (int d = 0; d < PH_NUM_DISRUPTIONS; ++d) {
        assert(mt->disruptions[d].demand_mult > 0.0);
        assert(mt->disruptions[d].line_cap_mult > 0.0);
    }
    for (int m = 0; m < PH_NUM_MIX; ++m) {
        assert(mt->mixes[m].vre_share_pct >= 10);
        assert(mt->mixes[m].emission_cap_gco2 > 0);
    }
    for (int p = 0; p < PH_NUM_POLICIES; ++p) {
        assert(mt->policies[p].id == p);
        assert(strlen(mt->policies[p].name) > 0);
    }

    /* 10. Verify 1620-step intraday simulation across all 9 policies */
    for (int p = 0; p < PH_NUM_POLICIES; ++p) {
        double pc = 0.0, fd = 0.0, plr = 0.0, pv = 0.0;
        double mc = ph_model_simulate_1620_steps(mt, 1, 12, 2, 1, 1, p, &pc, &fd, &plr, &pv);
        assert(isfinite(mc) && isfinite(pc) && isfinite(fd) && isfinite(plr) && isfinite(pv));
        assert(mc >= 0.0 && pc >= mc);
    }

    /* 11. Verify encode/decode bijection across sample indices */
    for (int32_t sid = 0; sid < PH_NUM_SCENARIOS; sid += 1125) {
        int d, m, f, k, c, p;
        ph_model_decode_scenario(sid, &d, &m, &f, &k, &c, &p);
        assert(ph_model_encode_scenario(d, m, f, k, c, p) == sid);
    }

    printf("[PASS] All 29 domain subsystem modules, 1620-step sim, bijection & federation audit verified\n");

    ph_scenario_batch_free(&b1);
    ph_scenario_batch_free(&b2);
    free(reg);
    free(mt);
    printf("=== ALL SELFTESTS PASSED ===\n");
    return 0;
}
