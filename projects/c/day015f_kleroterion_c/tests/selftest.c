#include "audit.h"
#include "eco_rules.h"
#include "model.h"
#include "pairs.h"
#include "registry.h"
#include "rng.h"
#include "scenarios.h"
#include "stages.h"
#include "stats.h"
#include "validation.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    printf("Running Kleroterion C11 selftest...\n");

    /* 1. PRNG determinism */
    kl_rng_t r1, r2;
    kl_rng_seed(&r1, 20261204ULL);
    kl_rng_seed(&r2, 20261204ULL);
    for (int i = 0; i < 64; i++) {
        assert(kl_rng_next(&r1) == kl_rng_next(&r2));
    }
    double b = kl_rng_beta(&r1, 3.2, 1.8);
    double ln = kl_rng_lognormal(&r1, 1.65, 0.42);
    double wb = kl_rng_weibull(&r1, 2.10, 9.50);
    assert(isfinite(b) && b > 0.0 && b < 1.0);
    assert(isfinite(ln) && ln > 0.0);
    assert(isfinite(wb) && wb > 0.0);

    /* 2. Registry & bipartite topology */
    kl_registry_t *reg = malloc(sizeof(kl_registry_t));
    assert(reg != NULL);
    kl_registry_init(reg);
    int unused = -1, min_r = 0, eco_min = 0, dup_j = -1;
    assert(kl_registry_audit(reg, &unused, &min_r, &eco_min, &dup_j) == 1);
    assert(unused == 0 && min_r >= 3 && eco_min == 34 && dup_j == 0);
    assert(reg->source_count == 510 && reg->recipient_count == 510);

    /* 3. Ecosystem rules & distinctness */
    assert(kl_eco_verify_all_rules() == 1);
    assert(kl_eco_distinct_count() >= 20);

    /* 4. Hand-calculated fixtures & negative controls */
    assert(kl_verify_model_fixtures_and_negatives(reg) == 1);

    /* 5. All-pairs bitmap, hole negative control, and pair sensitivity */
    assert(kl_test_hole_negative_control(reg) == 1);
    assert(kl_test_pair_sensitivity(reg) == 1);

    /* 6. Worker 1 vs 4 parity & zero hot-loop allocations */
    kl_hot_loop_alloc_reset();
    uint64_t h1 = 0, h4 = 0;
    assert(kl_check_worker_parity(reg, 1, &h1) == 1);
    assert(kl_check_worker_parity(reg, 4, &h4) == 1);
    assert(h1 != 0 && h1 == h4);
    assert(kl_hot_loop_alloc_count() == 0);

    /* 7. Stages */
    kl_stage_info_t stages[KL_NUM_STAGES];
    int total_man = 0;
    kl_run_stages(stages, &total_man);
    assert(total_man >= 105470);

    /* 8. CRN study & hypotheses */
    kl_crn_study_t crn;
    kl_run_crn_study(reg, &crn);
    assert(crn.h1_pol2_expired.se >= 1e-6);
    assert(crn.h2_pol4_far_fulfill.se >= 1e-6);
    assert(crn.h3_pol1_low_match.se >= 1e-6);
    assert(crn.h4_placebo_ctrl.passed == 1);

    /* 9. Policy conservation audit on small batch */
    kl_scenario_cfg_t *sjobs = calloc(36, sizeof(kl_scenario_cfg_t));
    kl_scenario_res_t *sres = calloc(36, sizeof(kl_scenario_res_t));
    assert(sjobs && sres);
    kl_build_factorial_jobs(sjobs, 36);
    kl_run_factorial_workers(reg, sjobs, 36, 4, sres, NULL, 0, NULL);
    kl_policy_audit_row_t prows[KL_NUM_POL];
    kl_audit_policy_conservation(sres, 36, prows);
    for (int p = 0; p < KL_NUM_POL; p++) {
        assert(prows[p].unbalanced == 0);
    }
    free(sjobs);
    free(sres);

    /* 10. Disturbance profiles, AR(1) seasonal demand & bipartite gate coverage */
    assert(kl_verify_disturbance_profiles() == 1);
    assert(kl_verify_demand_ar1_seasonality() == 1);
    assert(kl_verify_bipartite_gate_coverage(reg) == 1);
    assert(kl_verify_all_policies_distinct(reg) == 1);
    assert(kl_verify_spec_hash_len("5a920453a6490c190508cf9aed2e89f9b270ef98c1d1c3c94bd1b547b03616bb") == 1);
    assert(kl_verify_spec_hash_len("invalid") == 0);
    assert(kl_verify_csv_header_and_rows("nonexistent.csv", 0) == 0);
    assert(kl_verify_svg_xml_header("nonexistent.svg") == 0);

    /* 11. Verify deterministic FNV-1a & seed derivation */
    uint64_t sd1 = kl_derive_seed(123ULL, 456ULL, 789ULL, 10ULL);
    uint64_t sd2 = kl_derive_seed(123ULL, 456ULL, 789ULL, 10ULL);
    uint64_t sd3 = kl_derive_seed(123ULL, 456ULL, 789ULL, 11ULL);
    assert(sd1 == sd2 && sd1 != sd3);
    const char *tag = "Kleroterion_S06";
    assert(kl_fnv1a64(tag, 15, 14695981039346656037ULL) != 0);

    free(reg);
    printf("All Kleroterion selftests PASSED (parity=%016llx, manifest=%d).\n",
           (unsigned long long)h1, total_man);
    return 0;
}
