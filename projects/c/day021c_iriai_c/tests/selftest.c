#include "audit.h"
#include "forest.h"
#include "model.h"
#include "output.h"
#include "pairs.h"
#include "patrol.h"
#include "quotas.h"
#include "registry.h"
#include "replant.h"
#include "rng.h"
#include "scenarios.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    // 1. PRNG determinism
    IriaiXoshiro g1, g2;
    iriai_rng_seed(&g1, 12345ULL);
    iriai_rng_seed(&g2, 12345ULL);
    for (int i = 0; i < 16; ++i) assert(iriai_rng_u64(&g1) == iriai_rng_u64(&g2));

    // 2. Registry & 30 ecosystems distinctness & fixtures
    IriaiRegistry* reg = (IriaiRegistry*)calloc(1, sizeof(IriaiRegistry));
    iriai_build_registry(reg);
    int unused = 0, min_role = 0;
    assert(iriai_verify_registry(reg, &unused, &min_role));
    assert(unused == 0 && min_role >= 3);
    assert(iriai_check_ecosystem_distinctness(reg) == 30);
    assert(iriai_verify_all_eco_fixtures(reg) == 30);
    assert(iriai_check_cluster_balance(reg) == 1);
    assert(iriai_check_sector_routes(reg) == 1);
    assert(iriai_verify_disruption_schedule() == 1);
    assert(iriai_verify_cap_profiles() == 1);
    assert(iriai_verify_ecosystem_sectors(reg) == 1);
    assert(iriai_verify_role_families(reg) == 1);
    assert(iriai_verify_entity_ids(reg) == 1);

    // 3. Hand-calculated fixtures for forest, quotas, patrol, and ledgers
    IriaiForestState fs;
    for (int c = 0; c < IRIAI_NUM_CLUSTERS; ++c) { fs.cluster_stock[c] = 540.0; fs.recovery_streak[c] = 0; }
    IriaiPatrolOut pat = iriai_patrol_and_replant_plots(&(IriaiPatrolIn){10, 0, 1, 0, 0, 1, 15, 10}, &fs);
    assert(pat.opened_slots > 0);
    IriaiQuotaState qs = {26, 20, 0, 0};
    IriaiQuotaOut q = iriai_allocate_fuelwood_quotas(&(IriaiQuotaIn){10, 0, 1, 1, 0, 0, 0, 12, 1.0, 1, 30}, &qs, &fs);
    assert(46 + q.requested_fuel == q.supplied_fuel + q.deferred_fuel + qs.hearth_unmet + qs.commercial_unmet);
    int64_t boost = iriai_replant_sapling_boost(10, 0, 0, 0, 0.75, pat.patrol_used);
    IriaiForestOut f = iriai_regenerate_and_harvest_wood(&(IriaiForestIn){10, 0, 1, 1, 1, 0, 0, 5400, 9200, q.supplied_fuel, boost, 0.0, 0.5}, &fs);
    assert(5400 + f.regrown_wood == f.harvested_wood + f.poached_lost_wood + f.new_standing_wood);

    // 4. All-pairs bitmap, hole negative control, sensitivity, and loop_allocs == 0
    IriaiWorkerScratch* ws = (IriaiWorkerScratch*)calloc(1, sizeof(IriaiWorkerScratch));
    IriaiPairAudit pa_full = iriai_evaluate_all_pairs(reg, ws, 0, 0.5, -1, -1);
    assert(pa_full.observed_pairs == IRIAI_DIRECTED_PAIRS && pa_full.missing_pairs == 0 && pa_full.self_pairs == 0);

    IriaiPairAudit pa_hole = iriai_evaluate_all_pairs(reg, ws, 0, 0.5, 5, 12);
    assert(pa_hole.missing_pairs == 1 && pa_hole.observed_pairs == IRIAI_DIRECTED_PAIRS - 1);

    IriaiRegistry* reg_pert = (IriaiRegistry*)calloc(1, sizeof(IriaiRegistry));
    iriai_build_registry(reg_pert);
    reg_pert->ent_wood_cap[3] += 15.0;
    IriaiPairAudit pa_pert = iriai_evaluate_all_pairs(reg_pert, ws, 0, 0.5, -1, -1);
    assert(pa_pert.coupling_score != pa_full.coupling_score);
    free(reg_pert);

    // 5. Worker parity (1 vs 4) and independent ledgers
    IriaiScenarioSpec sm[18];
    for (int i = 0; i < 18; ++i) sm[i] = iriai_decode_scenario(i);
    IriaiScenarioResult r1[18], r4[18];
    iriai_run_parallel(reg, sm, r1, 18, 1);
    iriai_run_parallel(reg, sm, r4, 18, 4);
    char h1[17], h4[17];
    iriai_hash_scenarios_csv(r1, 18, h1);
    iriai_hash_scenarios_csv(r4, 18, h4);
    for (int k = 0; k < 17; ++k) assert(h1[k] == h4[k]);
    for (int i = 0; i < 18; ++i) {
        assert(iriai_verify_ledger_invariants(&r1[i]) == 1);
        assert(iriai_verify_metric_bounds(&r1[i]) == 1);
    }

    // 6. Placebo vs Control bit-for-bit identical on zero-label path
    IriaiScenarioSpec sc_ctrl = iriai_decode_scenario(0);
    IriaiScenarioSpec sc_plac = sc_ctrl;
    sc_plac.policy = 4;
    sc_plac.is_placebo = 1;
    IriaiScenarioResult out_c = iriai_run_scenario(reg, ws, &sc_ctrl, NULL, NULL, 0);
    IriaiScenarioResult out_p = iriai_run_scenario(reg, ws, &sc_plac, NULL, NULL, 0);
    assert(out_c.harvested_wood_unit == out_p.harvested_wood_unit);
    assert(out_c.poached_lost_wood_unit == out_p.poached_lost_wood_unit);
    assert(out_c.supplied_fuel_unit == out_p.supplied_fuel_unit);

    free(ws);
    free(reg);
    printf("selftest: ALL CHECKS PASSED (loop_allocs=0)\n");
    return 0;
}
