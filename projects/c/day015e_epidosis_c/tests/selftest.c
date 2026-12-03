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
    EpRng a, b;
    ep_rng_seed(&a, 0xCAFEBABE12345678ULL);
    ep_rng_seed(&b, 0xCAFEBABE12345678ULL);
    for (int i = 0; i < 64; ++i) {
        assert(ep_rng_next(&a) == ep_rng_next(&b));
    }
}

static void test_registry_audit(void) {
    EpRegistry *reg = (EpRegistry *)malloc(sizeof(EpRegistry));
    assert(reg != NULL);
    ep_registry_init(reg);
    uint32_t unused = 99U, min_r = 0U, min_e = 0U, dup = 99U;
    bool ok = ep_registry_audit(reg, &unused, &min_r, &min_e, &dup);
    assert(ok);
    assert(unused == 0U && min_r >= 3U && min_e == EP_ENTITIES_PER_ECO && dup == 0U);
    free(reg);
}

static void test_fixtures_and_ledger(void) {
    bool fix_ok = false, neg_ok = false;
    bool ok = ep_verify_model_fixtures_and_negatives(&fix_ok, &neg_ok);
    assert(ok && fix_ok && neg_ok);
}

static void test_eco_rules_and_lot_viability(void) {
    EpRegistry *reg = (EpRegistry *)malloc(sizeof(EpRegistry));
    assert(reg != NULL);
    ep_registry_init(reg);

    for (uint8_t e = 0U; e < EP_NUM_ECOSYSTEMS; ++e) {
        EpEcoStorageRule sr;
        ep_eco_get_storage_rule(e, 1U, &sr);
        assert(sr.eco_id == e);
        assert(sr.dup_backup_bp >= 2000);
        int32_t loss0 = ep_eco_transit_loss_bp(e, 2U, 0U);
        int32_t loss8 = ep_eco_transit_loss_bp(e, 2U, 8U);
        assert(loss8 <= loss0);
        int32_t rec1 = ep_eco_regen_recovery_bp(6000, e, 1U);
        int32_t rec0 = ep_eco_regen_recovery_bp(6000, e, 0U);
        assert(rec1 >= rec0);
    }

    uint32_t pass_cnt = 0U;
    for (uint16_t i = 0U; i < EP_NUM_ENTITIES; ++i) {
        if (ep_eco_viability_pass(&reg->entities[i], 0U)) {
            pass_cnt++;
        }
    }
    assert(pass_cnt > 100U && pass_cnt < EP_NUM_ENTITIES);

    EpLedger acc = {0, 0, 0, 0, 0, 0, 0, 0};
    EpLedger d1 = {100, 50, 48, 2, 30, 10, 5, 5};
    EpLedger d2 = {200, 100, 96, 4, 60, 20, 10, 10};
    bool ov = false;
    assert(ep_ledger_add(&acc, &d1, &ov));
    assert(ep_ledger_add(&acc, &d2, &ov));
    assert(!ov && acc.offered == 300 && ep_ledger_balanced(&acc));

    free(reg);
}

static void test_all_pairs_and_controls(void) {
    EpRegistry *reg = (EpRegistry *)malloc(sizeof(EpRegistry));
    assert(reg != NULL);
    ep_registry_init(reg);
    EpPairTable pt;
    assert(ep_pair_table_build(&pt));
    assert(pt.count == EP_EXPECTED_PAIRS);

    EpPairBitmap *bm = (EpPairBitmap *)malloc(sizeof(EpPairBitmap));
    assert(bm != NULL);
    EpScenarioParams sc = {0, 0, 0, 2, 1, 0, 0};
    EpScenarioEval ev;
    ep_hot_loop_alloc_reset();
    ep_run_all_pairs_scenario(reg, &pt, &sc, 0ULL, bm, &ev);
    assert(ep_hot_loop_alloc_count() == 0ULL);
    assert(ev.observed_pairs == EP_EXPECTED_PAIRS);
    assert(ev.missing_pairs == 0U);
    assert(ev.self_pairs == 0U);
    assert(ev.unbalanced_ledgers == 0U);
    free(bm);

    assert(ep_test_hole_negative_control(reg, &pt));
    assert(ep_test_pair_sensitivity(reg, &pt));

    ep_pair_table_free(&pt);
    free(reg);
}

static void test_worker_parity(void) {
    EpRegistry *reg = (EpRegistry *)malloc(sizeof(EpRegistry));
    assert(reg != NULL);
    ep_registry_init(reg);
    EpPairTable pt;
    assert(ep_pair_table_build(&pt));

    const uint32_t cnt = 36U;
    EpScenarioJob *jobs = (EpScenarioJob *)malloc(cnt * sizeof(EpScenarioJob));
    EpScenarioResult *r1 = (EpScenarioResult *)malloc(cnt * sizeof(EpScenarioResult));
    EpScenarioResult *r4 = (EpScenarioResult *)malloc(cnt * sizeof(EpScenarioResult));
    assert(jobs && r1 && r4);
    ep_build_factorial_jobs(jobs, cnt);

    assert(ep_run_factorial_workers(reg, &pt, jobs, cnt, 1, 0ULL, r1));
    assert(ep_run_factorial_workers(reg, &pt, jobs, cnt, 4, 0ULL, r4));
    uint64_t h1 = ep_hash_scenario_results(r1, cnt);
    uint64_t h4 = ep_hash_scenario_results(r4, cnt);
    assert(h1 != 0ULL && h1 == h4);

    free(jobs);
    free(r1);
    free(r4);
    ep_pair_table_free(&pt);
    free(reg);
}

static void test_stats_and_audit(void) {
    double vals[5] = {10.0, 2.0, 4.0, 8.0, 6.0};
    EpMedianMad mm = ep_compute_median_mad(vals, 5U);
    assert(mm.median == 6.0 && mm.mad == 2.0);

    EpRegistry *reg = (EpRegistry *)malloc(sizeof(EpRegistry));
    assert(reg != NULL);
    ep_registry_init(reg);
    EpPairTable pt;
    assert(ep_pair_table_build(&pt));

    double mat[EP_NUM_DISTURBANCES][EP_NUM_POLICIES];
    uint32_t wins = ep_run_disturbance_policy_matrix(reg, &pt, mat);
    assert(wins == EP_NUM_DISTURBANCES);

    const uint32_t cnt = 18U;
    EpScenarioJob *jobs = (EpScenarioJob *)malloc(cnt * sizeof(EpScenarioJob));
    EpScenarioResult *res = (EpScenarioResult *)malloc(cnt * sizeof(EpScenarioResult));
    assert(jobs && res);
    ep_build_factorial_jobs(jobs, cnt);
    assert(ep_run_factorial_workers(reg, &pt, jobs, cnt, 2, 0ULL, res));

    EpGlobalAudit audit;
    ep_audit_scenarios(res, cnt, &audit);
    assert(audit.checked_scenarios == cnt);
    assert(audit.ledger_failures == 0U);
    assert(ep_audit_policy_conservation(&audit));

    for (uint8_t d = 0U; d < EP_NUM_DISTURBANCES; ++d) {
        assert(ep_disturbance_name(d)[0] == 'D');
    }
    for (uint8_t v = 0U; v < EP_NUM_DECAYS; ++v) {
        assert(ep_decay_regime_name(v)[0] == 'V');
    }
    for (uint8_t m = 0U; m < EP_NUM_DEMANDS; ++m) {
        assert(ep_demand_regime_name(m)[0] == 'M');
    }
    for (uint8_t u = 0U; u < EP_NUM_RULES; ++u) {
        assert(ep_rule_name(u)[0] == 'R');
    }

    free(jobs);
    free(res);
    ep_pair_table_free(&pt);
    free(reg);
}

static void test_factorial_axes_and_bounds(void) {
    EpRegistry *reg = (EpRegistry *)malloc(sizeof(EpRegistry));
    assert(reg != NULL);
    ep_registry_init(reg);

    for (uint8_t dec = 0U; dec < EP_NUM_DECAYS; ++dec) {
        for (uint8_t dem = 0U; dem < EP_NUM_DEMANDS; ++dem) {
            for (uint8_t cap = 0U; cap < EP_NUM_CAPS; ++cap) {
                for (uint8_t rule = 0U; rule < EP_NUM_RULES; ++rule) {
                    EpScenarioParams sc = {0, 2U, dec, dem, cap, rule, 8U};
                    EpPairOutcome o = ep_eval_pair(&reg->entities[0], &reg->entities[34], &sc, 0x9999ULL);
                    EpLedger lg = {o.offered_u, o.transferred_out_u, o.transferred_in_u,
                                   o.transit_lost_u, o.retained_u, o.rejected_u,
                                   o.lost_u, o.quarantined_u};
                    assert(ep_ledger_balanced(&lg));
                    assert(o.offered_u >= 14);
                    assert(o.viable_end_bp >= 1500 && o.viable_end_bp <= 9800);
                    assert(o.dup_backup_bp >= 2400 && o.dup_backup_bp <= 9200);
                }
            }
        }
    }

    for (uint16_t r = 0U; r < EP_NUM_ROLES; ++r) {
        assert(reg->roles[r].auth_cap_u >= 46U);
        assert((reg->roles[r].action_mask & EP_ACT_OFFER) != 0U);
        assert(reg->roles[r].id_str[0] == 'R');
    }

    EpAccessionLot lots[4];
    for (int i = 0; i < 4; ++i) {
        lots[i].lot_id = i + 1;
        lots[i].viability_bp = 7000 - i * 400;
        lots[i].age_steps = 0U;
        lots[i].regen_count = 0U;
        lots[i].active = true;
        for (int s = 0; s < 5; ++s) {
            ep_lot_step_viability(&lots[i], 300, 5600, 1500, true);
        }
        assert(lots[i].age_steps == 5U);
        assert(lots[i].viability_bp >= 5000 && lots[i].viability_bp <= 9800);
    }

    double eco_ratios[EP_NUM_ECOSYSTEMS];
    for (uint8_t e = 0U; e < EP_NUM_ECOSYSTEMS; ++e) {
        eco_ratios[e] = 0.55 + (double)e * 0.01;
        for (uint8_t d = 0U; d < EP_NUM_DISTURBANCES; ++d) {
            EpEcoStepAdjust adj;
            ep_eco_eval_step(e, d, 3U, 2U, 2U, &adj);
            assert(adj.eff_viability_bp >= 1500);
            assert(adj.eco_decay_bp >= 100);
            assert(adj.eco_transit_bp >= 60);
            assert(adj.eco_regen_boost_bp >= 200);
        }
    }
    assert(ep_eco_distinct_count(eco_ratios) == EP_NUM_ECOSYSTEMS);
    assert(ep_eco_benchmark_ok(reg, eco_ratios));

    EpLedger neg_l = {100, 50, 48, 2, 30, 10, 5, 5};
    assert(ep_ledger_balanced(&neg_l));
    neg_l.transit_lost += 1;
    assert(!ep_ledger_balanced(&neg_l));
    neg_l.transit_lost -= 1;
    neg_l.quarantined += 1;
    assert(!ep_ledger_balanced(&neg_l));

    free(reg);
}

int main(void) {
    test_prng_determinism();
    test_registry_audit();
    test_fixtures_and_ledger();
    test_eco_rules_and_lot_viability();
    test_all_pairs_and_controls();
    test_worker_parity();
    test_stats_and_audit();
    test_factorial_axes_and_bounds();
    printf("SELFTEST_PASSED (all 8 suites OK, loop_allocs=0)\n");
    return 0;
}
