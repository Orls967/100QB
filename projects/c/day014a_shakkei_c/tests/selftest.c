#include "clearance_queue.h"
#include "contracts.h"
#include "dispute_mediation.h"
#include "eco_benchmarks.h"
#include "eco_rules.h"
#include "model.h"
#include "pairs.h"
#include "piracy_audit.h"
#include "registry.h"
#include "rng.h"
#include "royalty_report.h"
#include "scenarios.h"
#include "stats.h"
#include "territory_matrix.h"
#include "validation.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    printf("Running Shakkei (day014a) selftest...\n");

    /* 1. PRNG determinism & checked integer math */
    ShRng r1, r2;
    sh_xoshiro256_init(&r1, SH_MASTER_SEED);
    sh_xoshiro256_init(&r2, SH_MASTER_SEED);
    for (int i = 0; i < 64; ++i) {
        assert(sh_xoshiro256_next(&r1) == sh_xoshiro256_next(&r2));
    }
    bool ov = false;
    assert(sh_add_i64(100, 200, &ov) == 300 && !ov);
    assert(sh_mul_div_i64(1000, 2500, 10000, &ov) == 250 && !ov);

    /* 2. Registry: 1360 entities, 440 roles, 40 ecosystems, unique jobdesks */
    ShRegistry reg;
    sh_registry_init(&reg, SH_MASTER_SEED);
    uint16_t unused = 99, min_r = 0, min_e = 0, dups = 99, bad = 99;
    bool reg_ok = sh_registry_audit(&reg, &unused, &min_r, &min_e, &dups, &bad);
    assert(reg_ok && unused == 0 && min_r >= 3 && min_e == 34 && dups == 0 && bad == 0);

    uint16_t distinct_eco = 0;
    assert(sh_verify_all_40_eco_rules(&distinct_eco) && distinct_eco >= 35);

    /* 3. Hand-calculated model fixtures & negative controls */
    bool fok = false, nok = false;
    assert(sh_verify_model_fixtures_and_negatives(&fok, &nok) && fok && nok);

    /* 4. All-pairs table, bitmap audit, holed negative control, pair sensitivity */
    ShPairTable pt;
    assert(sh_pair_table_build(&pt));
    assert(pt.count == SH_EXPECTED_PAIRS);

    uint64_t missing = 0;
    assert(sh_test_holed_pair_negative_control(&reg, &pt, &missing));
    assert(missing == 1ULL);
    assert(sh_test_pair_entity_sensitivity(&reg));

    /* 5. Two-run determinism & worker parity (1 vs 4 threads) */
    uint32_t n_test = 16U;
    ShScenarioJob *jobs = (ShScenarioJob *)malloc(n_test * sizeof(ShScenarioJob));
    ShScenarioResult *res1 = (ShScenarioResult *)malloc(n_test * sizeof(ShScenarioResult));
    ShScenarioResult *res2 = (ShScenarioResult *)malloc(n_test * sizeof(ShScenarioResult));
    assert(jobs && res1 && res2);
    sh_build_factorial_jobs(jobs, n_test);

    sh_hot_loop_alloc_reset();
    assert(sh_run_factorial_workers(&reg, &pt, jobs, n_test, 1, 0, res1));
    assert(sh_run_factorial_workers(&reg, &pt, jobs, n_test, 4, 0, res2));
    assert(sh_hot_loop_alloc_count() == 0ULL);

    uint64_t h1 = sh_hash_scenario_results(res1, n_test);
    uint64_t h2 = sh_hash_scenario_results(res2, n_test);
    assert(h1 == h2);
    for (uint32_t i = 0; i < n_test; ++i) {
        assert(res1[i].observed_pairs == SH_EXPECTED_PAIRS);
        assert(res1[i].missing_pairs == 0ULL);
        assert(res1[i].self_pairs == 0ULL);
        assert(res1[i].ledger_balanced);
    }

    assert(sh_verify_baseline_vs_13a());

    ShRoyaltyReport rr = sh_build_royalty_report(res1, n_test, &reg, &pt);
    assert(sh_verify_royalty_report_invariants(&rr));
    ShContractReport cr = sh_build_contract_report(res1, n_test, &reg, &pt);
    assert(sh_verify_contract_report(&cr));
    ShClearanceQueueReport cq = sh_build_clearance_queue_report(res1, n_test, &reg, &pt);
    assert(sh_verify_clearance_queue_invariants(&cq));
    ShPiracyAuditReport pa = sh_build_piracy_audit_report(res1, n_test);
    assert(sh_verify_piracy_audit_invariants(&pa));
    ShTerritoryMatrixReport tm = sh_build_territory_matrix(&reg, &pt);
    assert(sh_verify_territory_matrix_invariants(&tm));
    ShDisputeMediationReport dm = sh_build_dispute_mediation_report(res1, n_test, &reg, &pt);
    assert(sh_verify_dispute_mediation_invariants(&dm));
    ShEcoBenchmarkReport eb = sh_build_eco_benchmarks(&reg, &pt);
    assert(sh_verify_eco_benchmarks_120(&eb));
    double dummy_eco[SH_NUM_ECOSYSTEMS];
    for (int e = 0; e < SH_NUM_ECOSYSTEMS; ++e) dummy_eco[e] = 0.5 + 0.01 * (double)e;
    double dummy_crn[8] = {0.1, 0.12, 0.11, 0.13, 0.12, 0.14, 0.11, 0.12};
    ShStatsReport sr = sh_build_stats_report(dummy_eco, dummy_crn, 8);
    assert(sh_verify_stats_invariants(&sr));

    /* 6. Hand-calculated statistical & Gini checks */
    double sx[5] = {1.0, 2.0, 3.0, 4.0, 5.0};
    double sy[5] = {10.0, 20.0, 30.0, 40.0, 50.0};
    double rho = sh_stats_spearman_rho(sx, sy, 5);
    assert(rho > 0.999);
    int64_t eq_vals[4] = {100, 100, 100, 100};
    assert(sh_compute_gini(eq_vals, 4) < 1e-9);
    int64_t uneq_vals[4] = {0, 0, 0, 400};
    assert(sh_compute_gini(uneq_vals, 4) > 0.70);
    double drift = sh_stats_replication_drift_pct(sx, 4);
    assert(drift > 30.0);

    free(jobs);
    free(res1);
    free(res2);
    sh_pair_table_free(&pt);
    printf("All selftests PASSED (distinct_eco=%u, hash=%016llx).\n",
           distinct_eco, (unsigned long long)h1);
    return 0;
}
