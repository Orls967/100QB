#include "analytics.h"
#include "audit.h"
#include "community_equity.h"
#include "contracts.h"
#include "cross_validation.h"
#include "diagnostics.h"
#include "diversion_graph.h"
#include "eco_capacity.h"
#include "eco_rules.h"
#include "experience_index.h"
#include "heritage_buffers.h"
#include "model.h"
#include "pairs.h"
#include "pareto_frontier.h"
#include "permit_clearing.h"
#include "policy_matrix.h"
#include "quota_forecast.h"
#include "registry.h"
#include "rng.h"
#include "safety_audit.h"
#include "sanitation_waste.h"
#include "scenarios.h"
#include "seasonality.h"
#include "tourism_report.h"
#include "transport_hubs.h"
#include "validation.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    printf("[selftest] 1. PRNG determinism & checked arithmetic...\n");
    SyXoshiro256 r1, r2;
    sy_xoshiro256_init(&r1, 987654321ULL);
    sy_xoshiro256_init(&r2, 987654321ULL);
    for (int i = 0; i < 16; ++i) {
        assert(sy_xoshiro256_next(&r1) == sy_xoshiro256_next(&r2));
    }
    SyXoshiro256 rz;
    sy_xoshiro256_init(&rz, 0ULL);
    assert((rz.s[0] | rz.s[1] | rz.s[2] | rz.s[3]) != 0ULL);
    int64_t tmp = 0;
    assert(sy_add_i64(100, 200, &tmp) && tmp == 300);
    assert(!sy_add_i64(INT64_MAX, 1, &tmp));
    assert(sy_popcount64(0x0f0f0f0f0f0f0f0fULL) == 32U);

    printf("[selftest] 2. Registry 1700 entities, 550 roles, 50 ecosystems...\n");
    SyRegistry *reg = (SyRegistry *)malloc(sizeof(SyRegistry));
    assert(reg != NULL);
    sy_registry_init(reg);
    SyRegistryAudit raud = sy_registry_audit(reg);
    assert(raud.all_ok);
    assert(raud.unused_roles == 0U);
    assert(raud.min_role_entities >= 3U);
    assert(raud.eco_min_entities == 34U && raud.eco_max_entities == 34U);
    assert(raud.duplicate_jobdesks == 0U);

    printf("[selftest] 3. Model hand fixtures, negative controls & 150 eco fixtures...\n");
    assert(sy_verify_model_fixtures_and_negatives());
    assert(sy_verify_ecosystem_fixtures_150(reg));

    printf("[selftest] 4. All-pairs 2,888,300 table, zero loop allocs & holed negative control...\n");
    SyPairTable pt;
    assert(sy_pair_table_build(&pt));
    assert(pt.count == SY_NUM_PAIRS);

    uint64_t *bitmap = (uint64_t *)malloc(SY_BITMAP_WORDS * sizeof(uint64_t));
    assert(bitmap != NULL);
    SyScenarioEvalOut eval_out;
    uint64_t loop_allocs = 999ULL;
    sy_evaluate_scenario_pairs(reg, &pt, 0U, 0U, 0U, 0U, 0U, 0U, 0U,
                               bitmap, &eval_out, &loop_allocs);
    assert(loop_allocs == 0ULL);
    assert(eval_out.observed_pairs == SY_NUM_PAIRS);
    assert(eval_out.missing_pairs == 0U);
    assert(eval_out.self_pairs == 0U);
    assert(eval_out.unbalanced_eco_count == 0U);
    assert(sy_ledger_is_balanced(&eval_out.total));
    free(bitmap);

    uint32_t hole_miss = 0;
    assert(sy_test_holed_pair_table_negative_control(reg, &pt, &hole_miss));
    assert(hole_miss == 1U);

    printf("[selftest] 5. Worker parity (1 vs 2 vs 4) & two-run hash equality...\n");
    SyScenarioJob jobs[SY_SMALL_SCENARIOS];
    SyScenarioRow rows1[SY_SMALL_SCENARIOS];
    SyScenarioRow rows2[SY_SMALL_SCENARIOS];
    SyEcoAgg eco1, eco2;
    uint32_t n = sy_build_factorial_jobs(jobs, true);
    assert(n == SY_SMALL_SCENARIOS);

    assert(sy_run_factorial_workers(reg, &pt, jobs, n, 1, rows1, &eco1, NULL));
    assert(sy_run_factorial_workers(reg, &pt, jobs, n, 2, rows2, &eco2, NULL));
    uint64_t h1 = sy_hash_scenario_rows(rows1, n);
    uint64_t h2 = sy_hash_scenario_rows(rows2, n);
    assert(h1 == h2);

    assert(sy_run_factorial_workers(reg, &pt, jobs, n, 4, rows2, &eco2, NULL));
    uint64_t h4 = sy_hash_scenario_rows(rows2, n);
    assert(h1 == h4);

    SyAuditSummary aud = sy_audit_all_scenarios(rows1, n);
    assert(aud.pair_mismatch == 0U);
    assert(aud.missing_pairs_total == 0U);
    assert(aud.self_pairs_total == 0U);
    assert(aud.unbalanced_ledger == 0U);
    assert(aud.eco_unbalanced == 0U);
    assert(aud.non_finite == 0U);
    assert(aud.oob == 0U);
    assert(aud.constant_columns == 0U);

    printf("[selftest] 6. 50 eco domain rules, deep analytics & upscale checks...\n");
    assert(sy_verify_all_50_eco_domain_rules(reg));
    SyAnalyticsSummary ana = sy_compute_analytics(reg, rows1, n, &eco1);
    assert(ana.distinct_ecosystems >= 38U);
    SyDeepAnalytics deep;
    sy_compute_deep_analytics(reg, rows1, n, &eco1, &ana, &deep);
    assert(sy_check_factor_sweep_totals(&deep, n));
    assert(sy_check_ledger_conservation_totals(rows1, n));

    assert(sy_verify_upscale_vs_13a(SY_NUM_SCENARIOS, SY_NUM_SVGS, 183914U, 5665U));
    assert(!sy_verify_upscale_vs_13a(160000U, SY_NUM_SVGS, 183914U, 5665U));

    SyTourismReport trep;
    sy_build_tourism_report(reg, rows1, n, &ana, &deep, &trep);
    assert(sy_verify_tourism_report_invariants(&trep, n));

    SyContractReport crep;
    sy_build_contract_report(reg, &pt, &crep);
    assert(sy_verify_contract_report(&crep));

    uint32_t act_cnt[7] = {0};
    assert(sy_check_role_action_coverage(reg, act_cnt));

    printf("[selftest] 7. CRN sentinel & quality sensitivity sanity...\n");
    SyCrnSummary crn;
    assert(sy_run_crn_sentinel_study(reg, &pt, &crn));
    assert(sy_check_crn_invariants(&crn));
    assert(crn.policies[8].ge_3se);

    SyQualitySensitivity qsens;
    assert(sy_run_quality_sensitivity_study(reg, &pt, &qsens));
    assert(qsens.ge_3se);

    printf("[selftest] 8. Transport hubs, seasonality, eco-capacity & policy matrix...\n");
    SyHubNetworkReport hub_rep;
    sy_analyze_hub_network(reg, &eco1, &ana, &hub_rep);
    assert(sy_verify_hub_network_invariants(&hub_rep));

    SySeasonalityReport seas_rep;
    sy_analyze_seasonality(reg, &pt, &crn, &seas_rep);
    assert(sy_verify_seasonality_invariants(&seas_rep));

    SyEcoCapacityReport cap_rep;
    sy_analyze_eco_capacity(reg, &ana, &eco1, &cap_rep);
    assert(sy_verify_eco_capacity_invariants(&cap_rep));

    SyPolicyMatrix pm_rep;
    sy_build_policy_matrix(rows1, n, &pm_rep);
    assert(sy_verify_policy_matrix_invariants(&pm_rep, n));

    SySafetyAuditReport saf_rep;
    sy_analyze_safety_audit(reg, &ana, &eco1, &saf_rep);
    assert(sy_verify_safety_audit_invariants(&saf_rep));

    SyCommunityEquityReport com_rep;
    sy_analyze_community_equity(reg, &ana, &eco1, &com_rep);
    assert(sy_verify_community_equity_invariants(&com_rep));

    SyParetoReport par_rep;
    sy_analyze_pareto_and_regret(&ana, &trep, &par_rep);
    assert(sy_verify_pareto_report_invariants(&par_rep));

    SyDiversionGraphReport div_rep;
    sy_analyze_diversion_graph(reg, &eco1, &ana, &div_rep);
    assert(sy_verify_diversion_graph_invariants(&div_rep));

    SyExperienceReport exp_rep;
    sy_analyze_experience_index(rows1, n, &deep, &exp_rep);
    assert(sy_verify_experience_report_invariants(&exp_rep));

    SyQuotaForecastReport qf_rep;
    sy_analyze_quota_forecast(reg, &eco1, &deep, &qf_rep);
    assert(sy_verify_quota_forecast_invariants(&qf_rep));

    SyCrossValidationReport cv_rep;
    sy_analyze_cross_validation(&deep, n, &cv_rep);
    assert(sy_verify_cross_validation_invariants(&cv_rep));

    SyPermitClearingReport pc_rep;
    sy_analyze_permit_clearing(reg, &pc_rep);
    assert(sy_verify_permit_clearing_invariants(&pc_rep));

    SySanitationWasteReport sw_rep;
    sy_analyze_sanitation_waste(reg, &eco1, &ana, &sw_rep);
    assert(sy_verify_sanitation_waste_invariants(&sw_rep));

    SyHeritageBufferReport hb_rep;
    sy_analyze_heritage_buffers(reg, &eco1, &ana, &hb_rep);
    assert(sy_verify_heritage_buffer_invariants(&hb_rep));

    assert(sy_verify_all_extended_reports(&hub_rep, &seas_rep, &cap_rep, &pm_rep,
                                          &saf_rep, &com_rep, &par_rep, &div_rep,
                                          &exp_rep, &qf_rep, &cv_rep, &pc_rep,
                                          &sw_rep, &hb_rep, n));

    sy_pair_table_free(&pt);
    free(reg);
    printf("[selftest] ALL PASSED (hash=%016llx)\n", (unsigned long long)h1);
    return 0;
}
