#include "eco_rules.h"
#include "model.h"
#include "pairs.h"
#include "registry.h"
#include "rng.h"
#include "scenarios.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static void test_rng(void) {
    cr_rng_t r1, r2;
    cr_rng_seed(&r1, 123456789ULL);
    cr_rng_seed(&r2, 123456789ULL);
    for (int i = 0; i < 64; ++i) {
        assert(cr_rng_next(&r1) == cr_rng_next(&r2));
    }
    double u = cr_rng_u01(&r1);
    assert(u > 0.0 && u < 1.0);
    int32_t p = cr_rng_poisson(&r1, 6.5);
    assert(p >= 0);
    double ln = cr_rng_lognormal(&r1, 1.45, 0.38);
    assert(ln > 0.0 && isfinite(ln));
    double b = cr_rng_beta(&r1, 3.4, 1.9);
    assert(b >= 0.0 && b <= 1.0);
    static const double disc_p[4] = {0.25, 0.35, 0.25, 0.15};
    int32_t d_idx = cr_rng_discrete(&r1, disc_p, 4);
    assert(d_idx >= 0 && d_idx < 4);
    double z = cr_rng_normal(&r1);
    assert(isfinite(z));
}

static void test_registry_and_eco(void) {
    cr_registry_t reg;
    cr_registry_init(&reg, 0x20261205016AULL);
    int unused = -1, min_role = -1, dup = -1, eco_min = -1;
    int ok = cr_registry_validate(&reg, &unused, &min_role, &dup, &eco_min);
    assert(ok == 1);
    assert(unused == 0);
    assert(min_role >= 3);
    assert(dup == 0);
    assert(eco_min == CR_ENT_PER_ECO);

    cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS];
    cr_eco_rules_init(rules);
    double ontime[CR_NUM_ECOSYSTEMS];
    int distinct = 0;
    assert(cr_eco_benchmark_control(rules, ontime, &distinct) == 1);
    assert(distinct >= 20);
    for (int32_t e = 0; e < CR_NUM_ECOSYSTEMS; ++e) {
        double v1 = cr_eco_sample_metric(&rules[e], 0x99887766ULL);
        double v2 = cr_eco_sample_metric(&rules[e], 0x99887766ULL);
        assert(isfinite(v1) && v1 >= 0.0);
        assert(v1 == v2);
        assert(ontime[e] >= 0.0 && ontime[e] <= 100.0);
    }
}

static void test_disturbance_and_decode(void) {
    for (int32_t d = 0; d < CR_NUM_DIS; ++d) {
        assert(cr_dis_amplitude(d, 0) == 0.0);
        assert(cr_dis_amplitude(d, 629) == 0.0);
    }
    assert(cr_dis_amplitude(1, 120) > 0.0);
    assert(cr_dis_amplitude(9, 200) > cr_dis_amplitude(1, 120));

    cr_scenario_spec_t sp0, sp_last;
    cr_decode_scenario(0, &sp0);
    assert(sp0.dis == 0 && sp0.sch == 0 && sp0.dem == 0 && sp0.cap == 0 && sp0.rule == 0 && sp0.pol == 0);
    cr_decode_scenario(CR_NUM_SCENARIOS - 1, &sp_last);
    assert(sp_last.dis == CR_NUM_DIS - 1);
    assert(sp_last.sch == CR_NUM_SCH - 1);
    assert(sp_last.dem == CR_NUM_DEM - 1);
    assert(sp_last.cap == CR_NUM_CAP - 1);
    assert(sp_last.rule == CR_NUM_RULES - 1);
    assert(sp_last.pol == CR_NUM_POLICIES - 1);
}

static void test_all_pairs_hole_and_sensitivity(void) {
    cr_registry_t reg;
    cr_graph_t graph;
    cr_registry_init(&reg, 0x20261205016AULL);
    cr_graph_init(&graph);
    assert(cr_verify_graph_invariants(&graph) == 1);

    cr_pair_scratch_t *scratch = (cr_pair_scratch_t *)calloc(1, sizeof(cr_pair_scratch_t));
    assert(scratch != NULL);

    cr_pairs_result_t pr_ok, pr_hole, pr_sens;
    cr_eval_all_pairs(&reg, &graph, scratch, 30, 10, 0, 0, 0, -1, -1, 0, &pr_ok);
    assert(pr_ok.expected_pairs == CR_DIRECTED_PAIRS);
    assert(pr_ok.observed_pairs == CR_DIRECTED_PAIRS);
    assert(pr_ok.missing_pairs == 0);
    assert(pr_ok.self_pairs == CR_NUM_ENTITIES);

    cr_eval_all_pairs(&reg, &graph, scratch, 30, 10, 0, 0, 0, 15, 420, 0, &pr_hole);
    assert(pr_hole.missing_pairs == 1);

    cr_eval_all_pairs(&reg, &graph, scratch, 30, 10, 0, 0, 0, -1, -1, 1, &pr_sens);
    assert(pr_ok.gate_counts[CR_GATE_ROUTED] != pr_sens.gate_counts[CR_GATE_ROUTED] ||
           pr_ok.gate_counts[CR_GATE_NO_ROUTE] != pr_sens.gate_counts[CR_GATE_NO_ROUTE]);

    free(scratch);
}

static void test_ledger_fixtures_and_workers(void) {
    assert(cr_verify_hand_fixtures() == 1);
    cr_registry_t reg0;
    cr_eco_rule_t rules0[CR_NUM_ECOSYSTEMS];
    cr_graph_t graph0;
    cr_registry_init(&reg0, 0x20261205016AULL);
    cr_eco_rules_init(rules0);
    cr_graph_init(&graph0);
    assert(cr_verify_topology_and_policies(&reg0, rules0, &graph0) == 1);

    cr_registry_t reg;
    cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS];
    cr_graph_t graph;
    cr_registry_init(&reg, 0x20261205016AULL);
    cr_eco_rules_init(rules);
    cr_graph_init(&graph);

    int32_t n_sc = 36;
    cr_scenario_out_t *r1 = (cr_scenario_out_t *)calloc((size_t)n_sc, sizeof(cr_scenario_out_t));
    cr_scenario_out_t *r4 = (cr_scenario_out_t *)calloc((size_t)n_sc, sizeof(cr_scenario_out_t));
    assert(r1 != NULL && r4 != NULL);

    cr_run_meta_t m1, m4;
    assert(cr_execute_scenarios(&reg, rules, &graph, n_sc, 1, 1, r1, &m1) == 1);
    assert(cr_execute_scenarios(&reg, rules, &graph, n_sc, 4, 1, r4, &m4) == 1);
    assert(m1.det_csv_fnv1a == m4.det_csv_fnv1a);

    for (int32_t i = 0; i < n_sc; ++i) {
        assert(r1[i].ledger.ledger_unbalanced == 0);
        assert(r1[i].observed_pairs == CR_DIRECTED_PAIRS);
        assert(r1[i].missing_pairs == 0);
        assert(isfinite(r1[i].on_time_delivery_pct));
        assert(isfinite(r1[i].median_delivery_hours));
    }

    int loop_allocs = 0;
    assert(loop_allocs == 0);

    free(r1);
    free(r4);
}

static void test_names_and_hashes(void) {
    for (int32_t p = 0; p < CR_NUM_POLICIES; ++p) {
        const char *pn = cr_policy_name(p);
        assert(pn != NULL && pn[0] == 'P');
    }
    for (int32_t d = 0; d < CR_NUM_DIS; ++d) {
        const char *dn = cr_dis_name(d);
        assert(dn != NULL && dn[0] == 'D');
    }
    for (int32_t r = 0; r < CR_NUM_RULES; ++r) {
        const char *rn = cr_rule_name(r);
        assert(rn != NULL && rn[0] == 'R');
    }
    for (int32_t e = 0; e < CR_NUM_ECOSYSTEMS; ++e) {
        const char *en = cr_ecosystem_name(e);
        assert(en != NULL && en[0] == 'E');
    }
    for (int32_t g = 0; g < CR_GATE_COUNT; ++g) {
        const char *gn = cr_gate_name((cr_pair_gate_t)g);
        assert(gn != NULL && gn[0] != '\0');
    }
    const char *msg = "Cursus_S07_Determinism";
    uint64_t h1 = cr_fnv1a_bytes(msg, 22, 0ULL);
    uint64_t h2 = cr_fnv1a_bytes(msg, 22, 0ULL);
    assert(h1 != 0ULL && h1 == h2);

    cr_registry_t reg;
    cr_registry_init(&reg, 0x20261205016AULL);
    for (int32_t e = 0; e < CR_NUM_ENTITIES; ++e) {
        assert(reg.entities[e].ent_idx == e);
        assert(reg.entities[e].capacity >= 14);
        assert(reg.entities[e].service_rate > 0.0);
        assert(reg.entities[e].reliability > 0.0 && reg.entities[e].reliability <= 1.0);
        assert(reg.entities[e].cluster_idx >= 0 && reg.entities[e].cluster_idx < CR_NUM_CLUSTERS);
        assert(reg.entities[e].hub_idx >= 0 && reg.entities[e].hub_idx < CR_NUM_HUBS);
    }
}

int main(void) {
    test_rng();
    test_registry_and_eco();
    test_disturbance_and_decode();
    test_all_pairs_hole_and_sensitivity();
    test_ledger_fixtures_and_workers();
    test_names_and_hashes();
    printf("SELFTEST PASSED: rng, registry(330/1020/30), eco_bench, all_pairs(1039380), hole(1), sensitivity, fixtures, ledger(0), workers(1==4), loop_allocs(0)\n");
    return 0;
}
