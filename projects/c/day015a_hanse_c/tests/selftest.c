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
    printf("Running Hanse (day015a) selftest...\n");

    /* 1. PRNG determinism & FNV-1a */
    HsRng r1, r2;
    hs_xoshiro256_init(&r1, HS_MASTER_SEED);
    hs_xoshiro256_init(&r2, HS_MASTER_SEED);
    for (int i = 0; i < 64; ++i) {
        assert(hs_xoshiro256_next(&r1) == hs_xoshiro256_next(&r2));
    }
    assert(hs_derive_seed(HS_MASTER_SEED, 1ULL, 2ULL) != hs_derive_seed(HS_MASTER_SEED, 2ULL, 1ULL));
    assert(hs_fnv1a64("hanse_a", 7) != hs_fnv1a64("hanse_b", 7));
    assert(hs_xoshiro256_range(&r1, 10ULL) < 10ULL);

    /* 2. Overflow-safe arithmetic & independent ledger */
    bool ov = false;
    assert(hs_add_i64(100, 200, &ov) == 300 && !ov);
    assert(hs_mul_div_i64(1000, 2500, 10000, &ov) == 250 && !ov);

    /* 3. Registry & 20 distinct ecosystem rules */
    HsRegistry reg;
    hs_registry_init(&reg, HS_MASTER_SEED);
    uint16_t unused = 99U, min_r = 0U, min_e = 0U, dups = 99U, bad = 99U;
    assert(hs_registry_audit(&reg, &unused, &min_r, &min_e, &dups, &bad));
    assert(unused == 0U && min_r >= 3U && min_e == 34U && dups == 0U && bad == 0U);

    uint16_t distinct_eco = 0U;
    assert(hs_verify_all_20_eco_rules(&distinct_eco) && distinct_eco >= 15U);
    for (uint8_t e = 0U; e < HS_NUM_ECOSYSTEMS; ++e) {
        const HsEcosystemSpec *es = hs_get_ecosystem(&reg, e);
        assert(es->id == e && es->slot_cap_u > 0);
    }

    /* 4. Hand-calculated fixtures & negative fixture */
    bool fok = false, nok = false;
    assert(hs_verify_model_fixtures_and_negatives(&fok, &nok) && fok && nok);

    /* 5. All-pairs table, holed negative control, and entity sensitivity */
    HsPairTable pt;
    assert(hs_pair_table_build(&pt) && pt.count == HS_EXPECTED_PAIRS);

    uint64_t missing = 0ULL;
    assert(hs_test_holed_pair_negative_control(&reg, &pt, &missing) && missing == 1ULL);
    assert(hs_test_pair_entity_sensitivity(&reg));

    /* 6. Worker parity 1 vs 4 and 0 hot-loop allocations */
    uint32_t n_test = 16U;
    HsScenarioJob *jobs = (HsScenarioJob *)malloc((size_t)n_test * sizeof(HsScenarioJob));
    HsScenarioResult *res1 = (HsScenarioResult *)malloc((size_t)n_test * sizeof(HsScenarioResult));
    HsScenarioResult *res2 = (HsScenarioResult *)malloc((size_t)n_test * sizeof(HsScenarioResult));
    assert(jobs && res1 && res2);
    hs_build_factorial_jobs(jobs, n_test);

    hs_hot_loop_alloc_reset();
    assert(hs_run_factorial_workers(&reg, &pt, jobs, n_test, 1, 0ULL, res1));
    assert(hs_run_factorial_workers(&reg, &pt, jobs, n_test, 4, 0ULL, res2));
    assert(hs_hot_loop_alloc_count() == 0ULL);

    uint64_t h1 = hs_hash_scenario_results(res1, n_test);
    uint64_t h2 = hs_hash_scenario_results(res2, n_test);
    assert(h1 == h2);
    for (uint32_t i = 0U; i < n_test; ++i) {
        assert(res1[i].observed_pairs == HS_EXPECTED_PAIRS);
        assert(res1[i].missing_pairs == 0U);
        assert(res1[i].self_pairs == 0U);
        assert(res1[i].unbalanced_ledgers == 0U);
    }

    free(jobs);
    free(res1);
    free(res2);
    hs_pair_table_free(&pt);
    printf("Hanse selftest PASSED (hash=%016llx).\n", (unsigned long long)h1);
    return 0;
}
