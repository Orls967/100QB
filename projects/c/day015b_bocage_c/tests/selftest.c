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
    printf("Running Bocage (day015b) selftest...\n");

    /* 1. PRNG determinism & FNV-1a */
    BcRng r1, r2;
    bc_xoshiro256_init(&r1, BC_MASTER_SEED);
    bc_xoshiro256_init(&r2, BC_MASTER_SEED);
    for (int i = 0; i < 64; ++i) {
        assert(bc_xoshiro256_next(&r1) == bc_xoshiro256_next(&r2));
    }
    assert(bc_derive_seed(BC_MASTER_SEED, 1ULL, 2ULL) != bc_derive_seed(BC_MASTER_SEED, 2ULL, 1ULL));
    assert(bc_fnv1a64("bocage_a", 8) != bc_fnv1a64("bocage_b", 8));
    assert(bc_xoshiro256_range(&r1, 10ULL) < 10ULL);

    /* 2. Overflow-safe arithmetic & independent ledger */
    bool ov = false;
    assert(bc_add_i64(100, 200, &ov) == 300 && !ov);
    assert(bc_mul_div_i64(1000, 2500, 10000, &ov) == 250 && !ov);

    /* 3. Registry & 20 distinct ecosystem rules */
    BcRegistry reg;
    bc_registry_init(&reg, BC_MASTER_SEED);
    uint16_t unused = 99U, min_r = 0U, min_e = 0U, dups = 99U, bad = 99U;
    assert(bc_registry_audit(&reg, &unused, &min_r, &min_e, &dups, &bad));
    assert(unused == 0U && min_r >= 3U && min_e == 34U && dups == 0U && bad == 0U);

    uint16_t distinct_eco = 0U;
    assert(bc_verify_all_20_eco_rules(&distinct_eco) && distinct_eco >= 15U);
    for (uint8_t e = 0U; e < BC_NUM_ECOSYSTEMS; ++e) {
        const BcEcosystemSpec *es = bc_get_ecosystem(&reg, e);
        assert(es->id == e && es->hive_cap_u > 0);
    }

    /* 4. Hand-calculated fixtures & negative fixture */
    bool fok = false, nok = false;
    assert(bc_verify_model_fixtures_and_negatives(&fok, &nok) && fok && nok);

    /* 5. All-pairs table, holed negative control, and entity sensitivity */
    BcPairTable pt;
    assert(bc_pair_table_build(&pt) && pt.count == BC_EXPECTED_PAIRS);

    uint64_t missing = 0ULL;
    assert(bc_test_holed_pair_negative_control(&reg, &pt, &missing) && missing == 1ULL);
    assert(bc_test_pair_entity_sensitivity(&reg));

    /* 6. Worker parity 1 vs 4 and 0 hot-loop allocations */
    uint32_t n_test = 16U;
    BcScenarioJob *jobs = (BcScenarioJob *)malloc((size_t)n_test * sizeof(BcScenarioJob));
    BcScenarioResult *res1 = (BcScenarioResult *)malloc((size_t)n_test * sizeof(BcScenarioResult));
    BcScenarioResult *res2 = (BcScenarioResult *)malloc((size_t)n_test * sizeof(BcScenarioResult));
    assert(jobs && res1 && res2);
    bc_build_factorial_jobs(jobs, n_test);

    bc_hot_loop_alloc_reset();
    assert(bc_run_factorial_workers(&reg, &pt, jobs, n_test, 1, 0ULL, res1));
    assert(bc_run_factorial_workers(&reg, &pt, jobs, n_test, 4, 0ULL, res2));
    assert(bc_hot_loop_alloc_count() == 0ULL);

    uint64_t h1 = bc_hash_scenario_results(res1, n_test);
    uint64_t h2 = bc_hash_scenario_results(res2, n_test);
    assert(h1 == h2);
    for (uint32_t i = 0U; i < n_test; ++i) {
        assert(res1[i].observed_pairs == BC_EXPECTED_PAIRS);
        assert(res1[i].missing_pairs == 0U);
        assert(res1[i].self_pairs == 0U);
        assert(res1[i].unbalanced_ledgers == 0U);
    }

    free(jobs);
    free(res1);
    free(res2);
    bc_pair_table_free(&pt);
    printf("Bocage selftest PASSED (hash=%016llx).\n", (unsigned long long)h1);
    return 0;
}
