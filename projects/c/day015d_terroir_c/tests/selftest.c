#include "audit.h"
#include "eco_rules.h"
#include "model.h"
#include "pairs.h"
#include "registry.h"
#include "rng.h"
#include "scenarios.h"
#include "stats.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void test_prng_determinism(void) {
    TrRng a, b;
    tr_rng_seed(&a, 0xCAFEBABE12345678ULL);
    tr_rng_seed(&b, 0xCAFEBABE12345678ULL);
    for (int i = 0; i < 64; ++i) {
        assert(tr_rng_next(&a) == tr_rng_next(&b));
    }
}

static void test_registry_audit(void) {
    TrRegistry *reg = (TrRegistry *)malloc(sizeof(TrRegistry));
    assert(reg != NULL);
    tr_registry_init(reg);
    uint32_t unused = 99U, min_r = 0U, min_e = 0U, dup = 99U;
    bool ok = tr_registry_audit(reg, &unused, &min_r, &min_e, &dup);
    assert(ok);
    assert(unused == 0U && min_r >= 3U && min_e == TR_ENTITIES_PER_ECO && dup == 0U);
    free(reg);
}

static void test_fixtures_and_ledger(void) {
    bool fix_ok = false, neg_ok = false;
    bool ok = tr_verify_model_fixtures_and_negatives(&fix_ok, &neg_ok);
    assert(ok && fix_ok && neg_ok);
}

static void test_all_pairs_and_controls(void) {
    TrRegistry *reg = (TrRegistry *)malloc(sizeof(TrRegistry));
    assert(reg != NULL);
    tr_registry_init(reg);
    TrPairTable pt;
    assert(tr_pair_table_build(&pt));
    assert(pt.count == TR_EXPECTED_PAIRS);

    TrPairBitmap *bm = (TrPairBitmap *)malloc(sizeof(TrPairBitmap));
    assert(bm != NULL);
    TrScenarioParams sc = {0, 0, 0, 2, 1, 0, 0};
    TrScenarioEval ev;
    tr_hot_loop_alloc_reset();
    tr_run_all_pairs_scenario(reg, &pt, &sc, 0ULL, bm, &ev);
    assert(tr_hot_loop_alloc_count() == 0ULL);
    assert(ev.observed_pairs == TR_EXPECTED_PAIRS);
    assert(ev.missing_pairs == 0U);
    assert(ev.self_pairs == 0U);
    assert(ev.unbalanced_ledgers == 0U);
    free(bm);

    assert(tr_test_hole_negative_control(reg, &pt));
    assert(tr_test_pair_sensitivity(reg, &pt));

    tr_pair_table_free(&pt);
    free(reg);
}

static void test_worker_parity(void) {
    TrRegistry *reg = (TrRegistry *)malloc(sizeof(TrRegistry));
    assert(reg != NULL);
    tr_registry_init(reg);
    TrPairTable pt;
    assert(tr_pair_table_build(&pt));

    const uint32_t cnt = 36U;
    TrScenarioJob *jobs = (TrScenarioJob *)malloc(cnt * sizeof(TrScenarioJob));
    TrScenarioResult *r1 = (TrScenarioResult *)malloc(cnt * sizeof(TrScenarioResult));
    TrScenarioResult *r4 = (TrScenarioResult *)malloc(cnt * sizeof(TrScenarioResult));
    assert(jobs && r1 && r4);
    tr_build_factorial_jobs(jobs, cnt);

    assert(tr_run_factorial_workers(reg, &pt, jobs, cnt, 1, 0ULL, r1));
    assert(tr_run_factorial_workers(reg, &pt, jobs, cnt, 4, 0ULL, r4));
    uint64_t h1 = tr_hash_scenario_results(r1, cnt);
    uint64_t h4 = tr_hash_scenario_results(r4, cnt);
    assert(h1 != 0ULL && h1 == h4);

    free(jobs);
    free(r1);
    free(r4);
    tr_pair_table_free(&pt);
    free(reg);
}

static void test_eco_rules_and_buffer_pool(void) {
    TrRegistry *reg = (TrRegistry *)malloc(sizeof(TrRegistry));
    assert(reg != NULL);
    tr_registry_init(reg);

    for (uint8_t e = 0U; e < TR_NUM_ECOSYSTEMS; ++e) {
        TrEcoPolicyRule pr;
        tr_eco_get_policy_rule(e, 1U, &pr);
        assert(pr.eco_id == e);
        assert(pr.base_buffer_bp >= 1800);
        uint16_t h = tr_eco_permanence_horizon_years(e, 2U);
        assert(h >= 30U);
        int32_t leak0 = tr_eco_leakage_penalty_bp(e, 2U, 0U);
        int32_t leak8 = tr_eco_leakage_penalty_bp(e, 2U, 8U);
        assert(leak8 <= leak0);
        int32_t draw1 = tr_eco_buffer_drawdown_u(1000, 5000, e, 1U);
        int32_t draw0 = tr_eco_buffer_drawdown_u(1000, 5000, e, 0U);
        assert(draw1 >= draw0);
    }

    uint32_t eligible_cnt = 0U;
    for (uint16_t i = 0U; i < TR_NUM_ENTITIES; ++i) {
        if (tr_eco_additionality_ok(&reg->entities[i], 0U)) {
            eligible_cnt++;
        }
    }
    assert(eligible_cnt > 100U && eligible_cnt < TR_NUM_ENTITIES);

    TrBufferPoolState bp;
    tr_buffer_pool_init(&bp, 200);
    int64_t cov1 = tr_buffer_pool_step(&bp, 100, 150);
    assert(cov1 == 150 && bp.pool_balance_u == 150 && bp.insolvent_events == 0U);
    int64_t cov2 = tr_buffer_pool_step(&bp, 0, 300);
    assert(cov2 == 150 && bp.pool_balance_u == 0 && bp.uncovered_claims_u == 150 && bp.insolvent_events == 1U);

    TrLedger acc = {0, 0, 0, 0, 0, 0};
    TrLedger d1 = {100, 60, 15, 10, 10, 5};
    TrLedger d2 = {200, 120, 30, 20, 20, 10};
    bool ov = false;
    assert(tr_ledger_add(&acc, &d1, &ov));
    assert(tr_ledger_add(&acc, &d2, &ov));
    assert(!ov && acc.offered == 300 && tr_ledger_balanced(&acc));

    free(reg);
}

static void test_stats_and_audit(void) {
    double vals[5] = {10.0, 2.0, 4.0, 8.0, 6.0};
    TrMedianMad mm = tr_compute_median_mad(vals, 5U);
    assert(mm.median == 6.0 && mm.mad == 2.0);

    TrRegistry *reg = (TrRegistry *)malloc(sizeof(TrRegistry));
    assert(reg != NULL);
    tr_registry_init(reg);
    TrPairTable pt;
    assert(tr_pair_table_build(&pt));

    double mat[TR_NUM_DISTURBANCES][TR_NUM_POLICIES];
    uint32_t wins = tr_run_disturbance_policy_matrix(reg, &pt, mat);
    assert(wins == TR_NUM_DISTURBANCES);

    const uint32_t cnt = 18U;
    TrScenarioJob *jobs = (TrScenarioJob *)malloc(cnt * sizeof(TrScenarioJob));
    TrScenarioResult *res = (TrScenarioResult *)malloc(cnt * sizeof(TrScenarioResult));
    assert(jobs && res);
    tr_build_factorial_jobs(jobs, cnt);
    assert(tr_run_factorial_workers(reg, &pt, jobs, cnt, 2, 0ULL, res));

    TrGlobalAudit audit;
    tr_audit_scenarios(res, cnt, &audit);
    assert(audit.checked_scenarios == cnt);
    assert(audit.ledger_failures == 0U);
    assert(tr_audit_policy_conservation(&audit));

    for (uint8_t d = 0U; d < TR_NUM_DISTURBANCES; ++d) {
        assert(tr_disturbance_name(d)[0] == 'D');
    }
    for (uint8_t r = 0U; r < TR_NUM_REVERSALS; ++r) {
        assert(tr_reversal_regime_name(r)[0] == 'R');
    }
    for (uint8_t p = 0U; p < TR_NUM_PRICES; ++p) {
        assert(tr_price_regime_name(p)[0] == 'P');
    }
    for (uint8_t u = 0U; u < TR_NUM_RULES; ++u) {
        assert(tr_rule_name(u)[0] == 'V');
    }

    free(jobs);
    free(res);
    tr_pair_table_free(&pt);
    free(reg);
}

static void test_factorial_axes_and_bounds(void) {
    TrRegistry *reg = (TrRegistry *)malloc(sizeof(TrRegistry));
    assert(reg != NULL);
    tr_registry_init(reg);

    for (uint8_t rev = 0U; rev < TR_NUM_REVERSALS; ++rev) {
        for (uint8_t prc = 0U; prc < TR_NUM_PRICES; ++prc) {
            for (uint8_t cap = 0U; cap < TR_NUM_CAPS; ++cap) {
                for (uint8_t rule = 0U; rule < TR_NUM_RULES; ++rule) {
                    TrScenarioParams sc = {0, 2U, rev, prc, cap, rule, 8U};
                    TrPairOutcome o = tr_eval_pair(&reg->entities[0], &reg->entities[34], &sc, 0x9999ULL);
                    TrLedger lg = {o.offered_u, o.issued_u, o.buffered_u,
                                   o.rejected_u, o.reversed_u, o.stored_u};
                    assert(tr_ledger_balanced(&lg));
                    assert(o.offered_u >= 14);
                    assert(o.credit_price_cents >= 400);
                    assert(o.uncovered_rev_bp >= 120 && o.uncovered_rev_bp <= 9500);
                }
            }
        }
    }

    for (uint16_t r = 0U; r < TR_NUM_ROLES; ++r) {
        assert(reg->roles[r].auth_cap_u >= 48U);
        assert((reg->roles[r].action_mask & TR_ACT_OFFER) != 0U);
        assert(reg->roles[r].id_str[0] == 'R');
    }
    free(reg);
}

int main(void) {
    test_prng_determinism();
    test_registry_audit();
    test_fixtures_and_ledger();
    test_eco_rules_and_buffer_pool();
    test_all_pairs_and_controls();
    test_worker_parity();
    test_stats_and_audit();
    test_factorial_axes_and_bounds();
    printf("SELFTEST_PASSED (all 8 suites OK, loop_allocs=0)\n");
    return 0;
}
