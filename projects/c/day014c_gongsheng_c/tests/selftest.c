#include "eco_rules.h"
#include "model.h"
#include "pairs.h"
#include "registry.h"
#include "rng.h"
#include "scenarios.h"
#include "stats.h"
#include "validation.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    printf("Running Gongsheng (day014c) selftest...\n");

    GsRng r1, r2;
    gs_xoshiro256_init(&r1, GS_MASTER_SEED);
    gs_xoshiro256_init(&r2, GS_MASTER_SEED);
    for (int i = 0; i < 64; ++i) assert(gs_xoshiro256_next(&r1) == gs_xoshiro256_next(&r2));

    bool ov = false;
    assert(gs_add_i64(100, 200, &ov) == 300 && !ov);
    assert(gs_mul_div_i64(1000, 2500, 10000, &ov) == 250 && !ov);

    GsRegistry reg;
    gs_registry_init(&reg, GS_MASTER_SEED);
    uint16_t unused = 99, min_r = 0, min_e = 0, dups = 99, bad = 99;
    assert(gs_registry_audit(&reg, &unused, &min_r, &min_e, &dups, &bad));
    assert(unused == 0 && min_r >= 3 && min_e == 34 && dups == 0 && bad == 0);

    uint16_t distinct_eco = 0;
    assert(gs_verify_all_20_eco_rules(&distinct_eco) && distinct_eco >= 15);

    bool fok = false, nok = false;
    assert(gs_verify_model_fixtures_and_negatives(&fok, &nok) && fok && nok);

    GsPairTable pt;
    assert(gs_pair_table_build(&pt) && pt.count == GS_EXPECTED_PAIRS);

    uint64_t missing = 0;
    assert(gs_test_holed_pair_negative_control(&reg, &pt, &missing) && missing == 1ULL);
    assert(gs_test_pair_entity_sensitivity(&reg));

    uint32_t n_test = 16U;
    GsScenarioJob *jobs = (GsScenarioJob *)malloc(n_test * sizeof(GsScenarioJob));
    GsScenarioResult *res1 = (GsScenarioResult *)malloc(n_test * sizeof(GsScenarioResult));
    GsScenarioResult *res2 = (GsScenarioResult *)malloc(n_test * sizeof(GsScenarioResult));
    assert(jobs && res1 && res2);
    gs_build_factorial_jobs(jobs, n_test);

    gs_hot_loop_alloc_reset();
    assert(gs_run_factorial_workers(&reg, &pt, jobs, n_test, 1, 0, res1));
    assert(gs_run_factorial_workers(&reg, &pt, jobs, n_test, 4, 0, res2));
    assert(gs_hot_loop_alloc_count() == 0ULL);

    uint64_t h1 = gs_hash_scenario_results(res1, n_test);
    uint64_t h2 = gs_hash_scenario_results(res2, n_test);
    assert(h1 == h2);
    for (uint32_t i = 0; i < n_test; ++i) {
        assert(res1[i].observed_pairs == GS_EXPECTED_PAIRS);
        assert(res1[i].missing_pairs == 0ULL);
        assert(res1[i].self_pairs == 0ULL);
        assert(res1[i].ledger_balanced);
    }

    assert(gs_verify_baseline_vs_11e());

    double sx[5] = {1.0, 2.0, 3.0, 4.0, 5.0}, sy[5] = {10.0, 20.0, 30.0, 40.0, 50.0};
    assert(gs_stats_spearman_rho(sx, sy, 5) > 0.999);
    int64_t eq[4] = {50, 50, 50, 50};
    assert(gs_compute_gini(eq, 4) < 1e-9);

    free(jobs); free(res1); free(res2);
    gs_pair_table_free(&pt);
    printf("All selftests PASSED (distinct_eco=%u, hash=%016llx).\n", distinct_eco, (unsigned long long)h1);
    return 0;
}
