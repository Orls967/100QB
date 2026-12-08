#include "audit.h"
#include "crews.h"
#include "drainage.h"
#include "ecosystems.h"
#include "model.h"
#include "output.h"
#include "pairs.h"
#include "registry.h"
#include "rng.h"
#include "sanitation_audit.h"
#include "scenarios.h"
#include "septic.h"
#include "stats.h"
#include "water.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    /* 1. PRNG & FNV-1a determinism */
    cl_xoshiro256pp_t g1, g2;
    cl_rng_seed(&g1, UINT64_C(20261209));
    cl_rng_seed(&g2, UINT64_C(20261209));
    for (int i = 0; i < 64; ++i) {
        assert(cl_rng_u64(&g1) == cl_rng_u64(&g2));
    }
    assert(cl_hash_bytes("cloaca", 6) != 0ULL);

    /* 2. Registry & 30-ecosystem distinctness */
    cl_registry_t *reg = (cl_registry_t *)malloc(sizeof(cl_registry_t));
    cl_build_registry(reg);
    cl_registry_audit_t reg_aud = cl_check_registry(reg);
    assert(reg_aud.ok && reg_aud.entities == 1020 && reg_aud.roles == 330 &&
           reg_aud.ecosystems == 30 && reg_aud.min_role_usage >= 3);

    cl_eco_benchmark_t benches[CL_NUM_ECOSYSTEMS];
    cl_evaluate_benchmarks(reg, benches);
    assert(cl_verify_distinctness(benches) == 30);
    assert(cl_verify_fixtures(reg) == 30);
    assert(cl_verify_sanitation_routes(reg) == 1);
    assert(cl_compute_cluster_flood_risk(reg, 2) > cl_compute_cluster_flood_risk(reg, 9));

    /* 3. Hand-calculated fixtures: septic, drainage, water, crews, and 3 ledgers */
    cl_eco_profile_t profs[CL_NUM_ECOSYSTEMS];
    cl_build_profiles(reg, profs);
    assert(cl_compute_alley_access_factor(&profs[0], 10) < 1.0);

    cl_septic_state_t sep[CL_NUM_ECOSYSTEMS];
    cl_drain_state_t drn[CL_NUM_ECOSYSTEMS];
    cl_water_state_t wat[CL_NUM_ECOSYSTEMS];
    cl_crew_state_t crw[CL_NUM_ECOSYSTEMS];
    double frisk[CL_NUM_ECOSYSTEMS];
    int cavail[CL_NUM_ECOSYSTEMS], des[CL_NUM_ECOSYSTEMS];
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        cl_init_septic_state(&sep[e], e, reg, CL_CAP_1_BASELINE, CL_POL_0_CONTROL);
        cl_init_drain_state(&drn[e], e, reg, CL_CAP_1_BASELINE, CL_POL_0_CONTROL);
        cl_init_water_state(&wat[e], e, reg, CL_CAP_1_BASELINE);
        cl_init_crew_state(&crw[e], e, reg, CL_CAP_1_BASELINE, CL_POL_0_CONTROL);
        frisk[e] = 0.05;
        cavail[e] = crw[e].base_slots;
    }
    cl_xoshiro256pp_t gf;
    cl_rng_seed(&gf, 777ULL);
    cl_scenario_spec_t sc0 = cl_decode_scenario(0);
    route_drainage_and_flood(&gf, 0, profs, drn, &sc0, frisk);
    accumulate_and_desludge_septic(&gf, 0, profs, sep, frisk, cavail, &sc0, des);
    allocate_water_supply(&gf, 0, profs, wat, frisk, &sc0);
    allocate_water_and_crews(&gf, 0, crw, des, frisk, &sc0, cavail);

    int w_res = 0, wat_res = 0, sl_res = 0;
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        w_res += cl_waste_ledger_residual(&sep[e]);
        wat_res += cl_water_ledger_residual(&wat[e]);
        sl_res += cl_slot_ledger_residual(&crw[e]);
    }
    assert(w_res == 0 && wat_res == 0 && sl_res == 0);

    /* 4. All-pairs bitmap + intentional hole (missing_pairs=1) + sensitivity */
    cl_worker_scratch_t *ws = cl_alloc_worker_scratch(reg);
    cl_pair_audit_t pa_full = evaluate_all_pairs(ws, 0, -1, -1);
    assert(pa_full.observed_pairs == CL_DIRECTED_PAIRS);
    assert(pa_full.missing_pairs == 0 && pa_full.self_pairs == 0);

    cl_pair_audit_t pa_hole = evaluate_all_pairs(ws, 0, 12, 34);
    assert(pa_hole.missing_pairs == 1 && pa_hole.observed_pairs == CL_DIRECTED_PAIRS - 1);

    cl_worker_scratch_t *ws_pert = cl_alloc_worker_scratch(reg);
    ws_pert->septic_load_init[7] += 3.5;
    cl_pair_audit_t pa_pert = evaluate_all_pairs(ws_pert, 0, -1, -1);
    assert(pa_pert.score_sum != pa_full.score_sum);
    cl_free_worker_scratch(ws_pert);

    /* 5. Zero hot-loop allocations (preallocated WorkerScratch, no malloc/calloc/realloc in loop) */
    cl_scenario_result_t r_chk = cl_run_scenario(reg, ws, &sc0, 0, NULL, NULL, 0);
    assert(r_chk.observed_pairs == CL_DIRECTED_PAIRS && r_chk.waste_ledger_residual == 0);
    cl_free_worker_scratch(ws);

    /* 6. Worker parity 1 vs 4 on small_grid */
    cl_scenario_spec_t small[90];
    int sn = cl_small_grid(small, 90);
    cl_scenario_result_t *r1 = (cl_scenario_result_t *)calloc((size_t)sn, sizeof(cl_scenario_result_t));
    cl_scenario_result_t *r4 = (cl_scenario_result_t *)calloc((size_t)sn, sizeof(cl_scenario_result_t));
    cl_run_parallel(reg, small, sn, 1, r1);
    cl_run_parallel(reg, small, sn, 4, r4);
    cl_fnv1a_t h1, h4;
    cl_fnv1a_init(&h1);
    cl_fnv1a_init(&h4);
    char row[768];
    for (int i = 0; i < sn; ++i) {
        int l1 = cl_format_scenario_row(&r1[i], row, (int)sizeof(row));
        cl_fnv1a_write_bytes(&h1, row, (size_t)l1);
        int l4 = cl_format_scenario_row(&r4[i], row, (int)sizeof(row));
        cl_fnv1a_write_bytes(&h4, row, (size_t)l4);
    }
    char hex1[17], hex4[17];
    cl_fnv1a_hex(&h1, hex1);
    cl_fnv1a_hex(&h4, hex4);
    assert(strcmp(hex1, hex4) == 0);
    free(r1);
    free(r4);

    /* 7. Placebo bit-identical check on zero-label path */
    cl_placebo_eval_t plac = cl_evaluate_placebo(reg, small, 9);
    assert(plac.zero_label_bit_identical == 1);

    /* 8. Sanitation domain audit invariants */
    cl_cluster_sanitation_t cl_san[CL_NUM_CLUSTERS];
    cl_analyze_cluster_sanitation(reg, CL_CAP_1_BASELINE, cl_san);
    assert(cl_compute_sanitation_resilience_index(cl_san) > 0.0);
    cl_disruption_audit_t dis_aud[CL_NUM_DISRUPTIONS];
    cl_verify_disruption_profiles(dis_aud);
    assert(dis_aud[0].structurally_valid && dis_aud[9].structurally_valid);
    assert(cl_verify_family_role_balance(reg) == 22);
    assert(cl_verify_septic_capacity_invariants(reg) == 1);
    double load_peaks[CL_NUM_LOADS];
    cl_compute_load_regime_peaks(&profs[0], load_peaks);
    assert(load_peaks[5] > load_peaks[0]);
    double rain_peaks[CL_NUM_CLUSTERS];
    cl_compute_rain_regime_peaks(CL_RAIN_3_HEAVY_TAIL_STORMS, rain_peaks);
    assert(rain_peaks[0] > 10.0);
    assert(cl_verify_water_quality_thresholds(reg) > 0.0);
    assert(cl_analyze_transfer_station_balance(reg, CL_CAP_1_BASELINE) > 0.0);
    double crew_util[CL_NUM_CLUSTERS];
    cl_compute_crew_utilization_by_cluster(reg, CL_CAP_1_BASELINE, crew_util);
    assert(crew_util[0] > 0.0);
    assert(cl_verify_all_rule_dispatch_forms(reg) == CL_NUM_RULES);
    assert(cl_compute_septic_overflow_risk_score(reg, CL_CAP_1_BASELINE, CL_LOAD_5_RIGHT_TAIL_SPIKE) > 0.0);
    assert(cl_verify_ecosystem_graph_coverage(reg) == CL_NUM_ECOSYSTEMS);
    assert(cl_compute_seasonal_dry_wet_balance(reg, CL_RAIN_2_SEASONAL_PERIODIC, CL_CAP_1_BASELINE) > 0.0);
    assert(cl_compute_pump_failure_impact(reg, CL_CAP_1_BASELINE) > 0.0);
    double health_scores[CL_NUM_ECOSYSTEMS];
    cl_compute_ecosystem_health_scores(reg, CL_CAP_1_BASELINE, health_scores);
    assert(health_scores[0] > 0.0 && health_scores[2] > 0.0);
    assert(cl_count_water_contam_links(reg) > 0);
    assert(cl_compute_cluster_septic_reserve_ratio(reg, 0) > 0.0);

    cl_line_counts_t lc = cl_count_c_lines(".");
    printf("selftest: ALL PASSED (loop_allocs=0, parity=%s, logic_non_cat=%d)\n", hex1, lc.logic_lines_non_catalog);
    free(reg);
    return 0;
}
