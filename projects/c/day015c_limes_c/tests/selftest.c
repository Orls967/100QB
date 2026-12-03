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
    printf("Running Limes (day015c) selftest...\n");

    /* 1. PRNG determinism & FNV-1a */
    LmRng r1, r2;
    lm_xoshiro256_init(&r1, LM_MASTER_SEED);
    lm_xoshiro256_init(&r2, LM_MASTER_SEED);
    for (int i = 0; i < 64; ++i) {
        assert(lm_xoshiro256_next(&r1) == lm_xoshiro256_next(&r2));
    }
    assert(lm_derive_seed(LM_MASTER_SEED, 1ULL, 2ULL) != lm_derive_seed(LM_MASTER_SEED, 2ULL, 1ULL));
    assert(lm_fnv1a64("limes_a", 7) != lm_fnv1a64("limes_b", 7));
    assert(lm_xoshiro256_range(&r1, 10ULL) < 10ULL);

    /* 2. Overflow-safe arithmetic & independent ledger */
    bool ov = false;
    assert(lm_add_i64(100, 200, &ov) == 300 && !ov);
    assert(lm_mul_div_i64(1000, 2500, 10000, &ov) == 250 && !ov);

    /* 3. Registry & 20 distinct ecosystem rules */
    LmRegistry reg;
    lm_registry_init(&reg, LM_MASTER_SEED);
    uint16_t unused = 99U, min_r = 0U, min_e = 0U, dups = 99U, bad = 99U;
    assert(lm_registry_audit(&reg, &unused, &min_r, &min_e, &dups, &bad));
    assert(unused == 0U && min_r >= 3U && min_e == 34U && dups == 0U && bad == 0U);

    uint16_t distinct_eco = 0U;
    assert(lm_verify_all_20_eco_rules(&distinct_eco) && distinct_eco >= 15U);
    for (uint8_t e = 0U; e < LM_NUM_ECOSYSTEMS; ++e) {
        const LmEcosystemSpec *es = lm_get_ecosystem(&reg, e);
        assert(es->id == e && es->tank_cap_u > 0);
    }

    /* 4. Hand-calculated fixtures & negative fixture */
    bool fok = false, nok = false;
    assert(lm_verify_model_fixtures_and_negatives(&fok, &nok) && fok && nok);

    /* 5. All-pairs table, holed negative control, and entity sensitivity */
    LmPairTable pt;
    assert(lm_pair_table_build(&pt) && pt.count == LM_EXPECTED_PAIRS);

    uint64_t missing = 0ULL;
    assert(lm_test_holed_pair_negative_control(&reg, &pt, &missing) && missing == 1ULL);
    assert(lm_test_pair_entity_sensitivity(&reg));

    /* 6. Worker parity 1 vs 4 and 0 hot-loop allocations */
    uint32_t n_test = 16U;
    LmScenarioJob *jobs = (LmScenarioJob *)malloc((size_t)n_test * sizeof(LmScenarioJob));
    LmScenarioResult *res1 = (LmScenarioResult *)malloc((size_t)n_test * sizeof(LmScenarioResult));
    LmScenarioResult *res2 = (LmScenarioResult *)malloc((size_t)n_test * sizeof(LmScenarioResult));
    assert(jobs && res1 && res2);
    lm_build_factorial_jobs(jobs, n_test);

    lm_hot_loop_alloc_reset();
    assert(lm_run_factorial_workers(&reg, &pt, jobs, n_test, 1, 0ULL, res1));
    assert(lm_run_factorial_workers(&reg, &pt, jobs, n_test, 4, 0ULL, res2));
    assert(lm_hot_loop_alloc_count() == 0ULL);

    uint64_t h1 = lm_hash_scenario_results(res1, n_test);
    uint64_t h2 = lm_hash_scenario_results(res2, n_test);
    assert(h1 == h2);
    for (uint32_t i = 0U; i < n_test; ++i) {
        assert(res1[i].observed_pairs == LM_EXPECTED_PAIRS);
        assert(res1[i].missing_pairs == 0U);
        assert(res1[i].self_pairs == 0U);
        assert(res1[i].unbalanced_ledgers == 0U);
    }

    free(jobs);
    free(res1);
    free(res2);
    lm_pair_table_free(&pt);
    printf("Limes selftest PASSED (hash=%016llx).\n", (unsigned long long)h1);
    return 0;
}
