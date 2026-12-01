#include "analytics.h"
#include "audit.h"
#include "basin_report.h"
#include "contracts.h"
#include "diagnostics.h"
#include "eco_rules.h"
#include "model.h"
#include "pairs.h"
#include "registry.h"
#include "rng.h"
#include "scenarios.h"
#include "validation.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    printf("[selftest] 1. PRNG determinism & checked arithmetic...\n");
    DjXoshiro256 r1, r2;
    dj_xoshiro256_init(&r1, 123456789ULL);
    dj_xoshiro256_init(&r2, 123456789ULL);
    for (int i = 0; i < 16; ++i) {
        assert(dj_xoshiro256_next(&r1) == dj_xoshiro256_next(&r2));
    }
    int64_t tmp = 0;
    assert(dj_add_i64(100, 200, &tmp) && tmp == 300);
    assert(!dj_add_i64(INT64_MAX, 1, &tmp));
    assert(dj_popcount64(0x0f0f0f0f0f0f0f0fULL) == 32U);

    printf("[selftest] 2. Registry 1360 entities, 440 roles, 40 ecosystems...\n");
    DjRegistry *reg = (DjRegistry *)malloc(sizeof(DjRegistry));
    assert(reg != NULL);
    dj_registry_init(reg);
    DjRegistryAudit raud = dj_registry_audit(reg);
    assert(raud.all_ok);
    assert(raud.unused_roles == 0U);
    assert(raud.min_role_entities >= 3U);
    assert(raud.eco_min_entities == 34U && raud.eco_max_entities == 34U);
    assert(raud.duplicate_jobdesks == 0U);

    printf("[selftest] 3. Model hand fixtures, negative controls & 120 eco fixtures...\n");
    assert(dj_verify_model_fixtures_and_negatives());
    assert(dj_verify_ecosystem_fixtures_120(reg));

    printf("[selftest] 4. All-pairs 1,848,240 table, zero loop allocs & holed negative control...\n");
    DjPairTable pt;
    assert(dj_pair_table_build(&pt));
    assert(pt.count == DJ_NUM_PAIRS);

    uint64_t *bitmap = (uint64_t *)malloc(DJ_BITMAP_WORDS * sizeof(uint64_t));
    assert(bitmap != NULL);
    DjScenarioEvalOut eval_out;
    uint64_t loop_allocs = 999ULL;
    dj_evaluate_scenario_pairs(reg, &pt, 0U, 0U, 0U, 0U, 0U, 0U, 0U,
                               bitmap, &eval_out, &loop_allocs);
    assert(loop_allocs == 0ULL);
    assert(eval_out.observed_pairs == DJ_NUM_PAIRS);
    assert(eval_out.missing_pairs == 0U);
    assert(eval_out.self_pairs == 0U);
    assert(eval_out.unbalanced_eco_count == 0U);
    assert(dj_ledger_is_balanced(&eval_out.total));
    free(bitmap);

    uint32_t hole_miss = 0;
    assert(dj_test_holed_pair_table_negative_control(reg, &pt, &hole_miss));
    assert(hole_miss == 1U);

    printf("[selftest] 5. Worker parity (1 vs 2 vs 4) & two-run hash equality...\n");
    DjScenarioJob jobs[DJ_SMALL_SCENARIOS];
    DjScenarioRow rows1[DJ_SMALL_SCENARIOS];
    DjScenarioRow rows2[DJ_SMALL_SCENARIOS];
    DjEcoAgg eco1, eco2;
    uint32_t n = dj_build_factorial_jobs(jobs, true);
    assert(n == DJ_SMALL_SCENARIOS);

    assert(dj_run_factorial_workers(reg, &pt, jobs, n, 1, rows1, &eco1, NULL));
    assert(dj_run_factorial_workers(reg, &pt, jobs, n, 2, rows2, &eco2, NULL));
    uint64_t h1 = dj_hash_scenario_rows(rows1, n);
    uint64_t h2 = dj_hash_scenario_rows(rows2, n);
    assert(h1 == h2);

    assert(dj_run_factorial_workers(reg, &pt, jobs, n, 4, rows2, &eco2, NULL));
    uint64_t h4 = dj_hash_scenario_rows(rows2, n);
    assert(h1 == h4);

    DjAuditSummary aud = dj_audit_all_scenarios(rows1, n);
    assert(aud.pair_mismatch == 0U);
    assert(aud.missing_pairs_total == 0U);
    assert(aud.self_pairs_total == 0U);
    assert(aud.unbalanced_ledger == 0U);
    assert(aud.eco_unbalanced == 0U);
    assert(aud.non_finite == 0U);
    assert(aud.oob == 0U);
    assert(aud.constant_columns == 0U);

    printf("[selftest] 6. 40 ecosystem domain rules, deep analytics & upscale checks...\n");
    assert(dj_verify_all_40_eco_domain_rules(reg));
    DjAnalyticsSummary ana = dj_compute_analytics(reg, rows1, n, &eco1);
    assert(ana.distinct_ecosystems >= 30U);
    DjDeepAnalytics deep;
    dj_compute_deep_analytics(reg, rows1, n, &eco1, &ana, &deep);
    assert(deep.qualities[0].mean_utilization > deep.qualities[DJ_NUM_QUALITIES - 1U].mean_utilization);
    assert(deep.capacities[DJ_NUM_CAPACITIES - 1U].mean_utilization > deep.capacities[0].mean_utilization);
    assert(dj_verify_upscale_vs_12a(DJ_NUM_SCENARIOS, DJ_NUM_SVGS, 144022U, 4350U));
    assert(!dj_verify_upscale_vs_12a(100000U, DJ_NUM_SVGS, 144022U, 4350U));

    DjBasinReport brep;
    dj_build_basin_report(reg, rows1, n, &ana, &deep, &brep);
    assert(dj_verify_basin_report_invariants(&brep, n));

    DjContractReport crep;
    dj_build_contract_report(reg, &pt, &crep);
    assert(dj_verify_contract_report(&crep));

    /* Test -O2 build invariants & diagnostics */
    assert(dj_validate_gallery_html("out/nonexistent.html") == false);
    uint32_t act_cnt[7] = {0};
    assert(dj_check_role_action_coverage(reg, act_cnt));
    assert(dj_check_policy_dominance_sanity(&deep));
    assert(dj_check_factor_sweep_totals(&deep, n));
    assert(dj_check_ledger_conservation_totals(rows1, n));

    printf("[selftest] 7. CRN sentinel & quality sensitivity sanity...\n");
    DjCrnSummary crn;
    assert(dj_run_crn_sentinel_study(reg, &pt, &crn));
    assert(dj_check_crn_invariants(&crn));
    assert(crn.n_sentinels == 48U);
    assert(crn.policies[8].ge_3se);
    assert(crn.policies[7].salt_diff_vs_ctrl < 0.0);
    assert(isfinite(crn.grad_t_stat));

    DjQualitySensitivity qsens;
    assert(dj_run_quality_sensitivity_study(reg, &pt, &qsens));
    assert(qsens.ge_3se);

    /* Test all 12 quality regimes & 10 disruptions in registry */
    for (uint32_t q = 1; q < DJ_NUM_QUALITIES; ++q) {
        assert(reg->qualities[q].treatment_cost_bp > reg->qualities[q - 1U].treatment_cost_bp);
    }
    for (uint32_t d = 0; d < DJ_NUM_DISRUPTIONS; ++d) {
        assert(reg->disruptions[d].supply_bp > 0 && reg->disruptions[d].demand_bp > 0);
    }
    for (uint32_t t = 1; t < DJ_NUM_TARIFFS; ++t) {
        assert(reg->tariffs[t].unit_cost_bp > reg->tariffs[t - 1U].unit_cost_bp);
    }
    for (uint32_t c = 1; c < DJ_NUM_CAPACITIES; ++c) {
        assert(reg->capacities[c].cap_bp > reg->capacities[c - 1U].cap_bp);
    }

    /* Verify FNV-1a avalanche & deterministic scenario seed uniqueness */
    uint64_t s_a = dj_derive_scenario_seed(0U, 0U, 0U, 0U, 0U, 0U, 0U);
    uint64_t s_b = dj_derive_scenario_seed(1U, 0U, 0U, 0U, 0U, 0U, 0U);
    assert(s_a != s_b);
    assert(dj_fnv1a_bytes("dujiangyan", 10) != dj_fnv1a_bytes("dujiangyan!", 11));

    /* Verify ledger overflow-safe clamping & mul_div */
    assert(dj_clamp_i64(-50, 0, 100) == 0);
    assert(dj_clamp_i64(150, 0, 100) == 100);
    assert(dj_mul_div_i64(1000000LL, 2500LL, 10000LL) == 250000LL);

    /* Verify upscale boundary checks against day012a actuals */
    assert(dj_verify_upscale_vs_12a(126563U, 8700U, 137462U, 4350U));
    assert(!dj_verify_upscale_vs_12a(126562U, 8700U, 137462U, 4350U));
    assert(!dj_verify_upscale_vs_12a(135000U, 8699U, 137500U, 4350U));
    assert(!dj_verify_upscale_vs_12a(135000U, 8700U, 137461U, 4350U));
    assert(!dj_verify_upscale_vs_12a(135000U, 8700U, 137500U, 4342U));

    /* Verify FNV-1a u64 chaining */
    uint64_t fh = dj_fnv1a_init();
    uint64_t fh1 = dj_fnv1a_u64(fh, 42ULL);
    uint64_t fh2 = dj_fnv1a_u64(fh, 43ULL);
    assert(fh1 != fh2);

    /* Verify Xoshiro256 zero-seed guard */
    DjXoshiro256 rz;
    dj_xoshiro256_init(&rz, 0ULL);
    assert((rz.s[0] | rz.s[1] | rz.s[2] | rz.s[3]) != 0ULL);
    assert(dj_xoshiro256_next(&rz) != 0ULL);

    dj_pair_table_free(&pt);
    free(reg);
    printf("[selftest] ALL PASSED (hash=%016llx)\n", (unsigned long long)h1);
    return 0;
}
