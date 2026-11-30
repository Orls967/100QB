#include "selftest.h"
#include "config.h"
#include "eco_fixtures_60.h"
#include "ecosystems.h"
#include "entities_table_680.h"
#include "model.h"
#include "pairs.h"
#include "registry.h"
#include "rng.h"
#include "roles_catalog.h"
#include "scenarios.h"
#include "stage_catalog_110.h"
#include <stdio.h>
#include <stdlib.h>

int run_all_selftests(void) {
    /* 1. PRNG reproducibility */
    Xoshiro256 r1, r2;
    xoshiro256_seed(&r1, MASTER_SEED);
    xoshiro256_seed(&r2, MASTER_SEED);
    uint64_t ref = xoshiro256_next(&r1);
    uint64_t ref2 = xoshiro256_next(&r2);
    if (ref != ref2 || ref == 0ULL) {
        fprintf(stderr, "[selftest] FAIL: PRNG mismatch\n");
        return 1;
    }

    /* 2. Roles (220) & Entities (680) registry audit */
    if (!audit_roles_220()) {
        fprintf(stderr, "[selftest] FAIL: roles_220 audit\n");
        return 1;
    }
    EntitySpec ents[NUM_ENTITIES];
    build_entities_680(ents);
    RegistryAudit ra = audit_entities_680(ents);
    if (!ra.ok) {
        fprintf(stderr, "[selftest] FAIL: entities_680 audit\n");
        return 1;
    }

    /* 3. Flow conservation, hand-calculated fixtures, and negative controls */
    if (!verify_model_fixtures_and_negatives()) {
        fprintf(stderr, "[selftest] FAIL: model fixtures & negative controls\n");
        return 1;
    }
    if (!verify_60_ecosystem_fixtures() || !verify_explicit_60_fixtures() ||
        !audit_entities_catalog_680() || !audit_stage_catalog_110()) {
        fprintf(stderr, "[selftest] FAIL: 60 ecosystem fixtures or catalogs\n");
        return 1;
    }

    EcosystemMetricResult eco_bench[NUM_ECOSYSTEMS];
    run_ecosystem_control_benchmarks(eco_bench);

    /* 4. All-pairs bitmap (461,720 directed pairs) & scenario evaluation */
    int32_t (*role_compat)[NUM_ROLES] = malloc(sizeof(int32_t[NUM_ROLES][NUM_ROLES]));
    build_role_compat_matrix(role_compat);
    AllPairsTables *tables = alloc_all_pairs_tables(ents, role_compat);
    free(role_compat);

    BitmapAudit bmp = audit_pairs_bitmap(tables);
    if (bmp.expected_pairs != EXPECTED_DIRECTED_PAIRS || bmp.observed_pairs != EXPECTED_DIRECTED_PAIRS ||
        bmp.missing_pairs != 0 || bmp.self_pairs != 0) {
        fprintf(stderr, "[selftest] FAIL: bitmap audit obs=%d miss=%d self=%d\n",
                bmp.observed_pairs, bmp.missing_pairs, bmp.self_pairs);
        free_all_pairs_tables(tables);
        return 1;
    }

    ScenarioResult sr0 = evaluate_scenario_pairs(tables, 0, 0, 2, 2, 1, 1, 0);
    ScenarioResult sr8 = evaluate_scenario_pairs(tables, 8, 0, 2, 2, 1, 1, 8);
    if (sr0.balance_residual != 0 || sr8.balance_residual != 0 || sr8.align_ratio <= sr0.align_ratio) {
        fprintf(stderr, "[selftest] FAIL: scenario conservation or policy contrast\n");
        free_all_pairs_tables(tables);
        return 1;
    }

    /* 5. Two-run & worker parity hash check on small slice */
    uint64_t h1 = hash_worker_run(tables, 1, 1);
    uint64_t h4 = hash_worker_run(tables, 4, 1);
    uint64_t h8 = hash_worker_run(tables, 8, 1);
    if (h1 != h4 || h4 != h8) {
        fprintf(stderr, "[selftest] FAIL: worker parity h1=%016llx h4=%016llx h8=%016llx\n",
                (unsigned long long)h1, (unsigned long long)h4, (unsigned long long)h8);
        free_all_pairs_tables(tables);
        return 1;
    }

    free_all_pairs_tables(tables);
    printf("[selftest] OK | rng=%016llx entities=%d roles=%d pairs=%d ref_align=%.6f res=%lld parity=%016llx\n",
           (unsigned long long)ref, NUM_ENTITIES, NUM_ROLES, bmp.observed_pairs,
           sr0.align_ratio, (long long)sr0.balance_residual, (unsigned long long)h8);
    return 0;
}
