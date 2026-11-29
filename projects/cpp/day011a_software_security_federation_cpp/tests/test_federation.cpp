#include "advisory_feed.hpp"
#include "audit_verifier.hpp"
#include "config.hpp"
#include "crn_analysis.hpp"
#include "dep_graph.hpp"
#include "eco_analytics.hpp"
#include "ecosystem_fixtures.hpp"
#include "entity_diagnostics.hpp"
#include "incident_timeline.hpp"
#include "interaction.hpp"
#include "model.hpp"
#include "policy_engine.hpp"
#include "protocol_codec.hpp"
#include "provenance_log.hpp"
#include "recovery_planner.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "role_interaction_rules.hpp"
#include "role_matrix.hpp"
#include "scenario.hpp"
#include "selftest.hpp"
#include "stage_validators.hpp"
#include "stats.hpp"
#include "svg.hpp"
#include "svg_advanced.hpp"
#include "telemetry_monitor.hpp"
#include "vuln_profiles.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <set>

using namespace fed;

static void test_registry_and_entities() {
    const auto& reg = canonical_registry();
    std::string err;
    assert(reg.validate(err));
    assert(static_cast<int>(reg.roles.size()) == NUM_ROLES);
    assert(static_cast<int>(reg.entities.size()) == NUM_ENTITIES);

    std::set<int> used_roles;
    std::set<std::string> role_codes;
    std::set<std::string> entity_ids;
    for (const auto& r : reg.roles) {
        role_codes.insert(r.code);
        assert(r.group_id >= 0 && r.group_id < NUM_ROLE_GROUPS);
    }
    assert(static_cast<int>(role_codes.size()) == NUM_ROLES);

    for (const auto& e : reg.entities) {
        used_roles.insert(e.role_id);
        entity_ids.insert(e.entity_id);
        assert(e.ecosystem_id >= 0 && e.ecosystem_id < NUM_ECOSYSTEMS);
    }
    assert(static_cast<int>(used_roles.size()) == NUM_ROLES);
    assert(static_cast<int>(entity_ids.size()) == NUM_ENTITIES);

    auto ers = compute_entity_risk_summary(reg);
    assert(ers.total_entities_checked == NUM_ENTITIES);
    assert(ers.unused_roles == 0);
}

static void test_rng_and_fixed_point() {
    SplitMix64 a(0x11A02026ULL);
    SplitMix64 b(0x11A02026ULL);
    for (int i = 0; i < 32; ++i) {
        assert(a.next_u64() == b.next_u64());
    }
    assert(fp_mul(5000, 5000) == 2500);
    assert(fp_div(5000, 20000) == 2500);
    assert(fp_clamp(-10, 0, 10000) == 0);
    assert(fp_clamp(12000, 0, 10000) == 10000);
    assert(fmt_fp4(12345) == "1.2345");
    assert(fmt_fp4(-500) == "-0.0500");
}

static void test_stats_and_quantiles() {
    std::vector<double> vals{1.0, 2.0, 3.0, 4.0, 5.0};
    SummaryStats st = compute_summary(vals);
    assert(std::fabs(st.mean - 3.0) < 1e-9);
    assert(std::fabs(st.median - 3.0) < 1e-9);
    assert(std::fabs(st.mad - 1.0) < 1e-9);
    assert(st.ci95_lo < st.mean && st.ci95_hi > st.mean);
}

static void test_dep_graph_and_all_pairs() {
    const auto& reg = canonical_registry();
    const auto& graph = canonical_dep_graph();
    std::string err;
    assert(graph.audit(err));
    assert(graph.total_edges >= NUM_ENTITIES);
    assert(graph.cross_eco_edges > 0);

    SelftestOutcome st;
    assert(run_selftest(st, err));
    assert(st.all_ok);
    assert(st.covered_pairs == DIRECTED_PAIRS);
    assert(st.missing_pairs == 0);
    assert(st.self_pairs == 0);

    ScenarioParams p{7, "test_active", 3, 3, 2, 2, 2, 2, 7, 0xABCDEFULL};
    std::vector<InteractionEvent> trace;
    trace.reserve(DIRECTED_PAIRS);
    ScenarioResult r1 = simulate_scenario(p, reg, graph, &trace);
    ScenarioResult r2 = simulate_scenario(p, reg, graph, nullptr);
    assert(r1.directed_pairs_covered == DIRECTED_PAIRS);
    assert(r1.missing_pairs == 0);
    assert(r1.self_pairs == 0);
    assert(static_cast<int>(trace.size()) == DIRECTED_PAIRS);
    assert(r1.interaction_digest_u64 == r2.interaction_digest_u64);
    assert(r1.exposure_duration_fp == r2.exposure_duration_fp);

    ProtocolPacket pkt = encode_protocol_packet(trace[0], p.interop_regime);
    assert(verify_protocol_packet(pkt));
    pkt.delta_fp += 1;
    assert(!verify_protocol_packet(pkt));
}

static void test_analytics_and_fixtures() {
    const auto& reg = canonical_registry();
    const auto& graph = canonical_dep_graph();
    auto fix = run_ecosystem_fixtures(reg, graph);
    assert(static_cast<int>(fix.size()) == NUM_ECOSYSTEMS);
    for (const auto& fr : fix) {
        assert(fr.covered_pairs == DIRECTED_PAIRS);
    }

    auto jobs = build_factorial_jobs(true);
    assert(jobs.size() == 256);
    auto w1 = run_factorial(jobs, 1);
    auto w2 = run_factorial(jobs, 2);
    auto w4 = run_factorial(jobs, 4);
    for (size_t i = 0; i < jobs.size(); ++i) {
        assert(w1[i].interaction_digest_u64 == w2[i].interaction_digest_u64);
        assert(w1[i].interaction_digest_u64 == w4[i].interaction_digest_u64);
        assert(w1[i].directed_pairs_covered == DIRECTED_PAIRS);
    }

    auto eco_rep = compute_ecosystem_benchmarks(w4);
    assert(static_cast<int>(eco_rep.size()) == NUM_ECOSYSTEMS);
    for (const auto& er : eco_rep) {
        assert(er.non_constant);
    }
    auto v_rep = summarize_vuln_classes(w4);
    assert(static_cast<int>(v_rep.size()) == NUM_VULN_CLASSES);
    auto p_rep = summarize_policies(w4);
    assert(static_cast<int>(p_rep.size()) == NUM_POLICIES);
    auto rg_mat = build_role_group_eco_matrix(reg);
    assert(rg_mat.active_cells > 0);
    assert(compute_effective_exploit_pressure(3, 3, 6, 10, 20) > 0);

    auto waves = plan_cross_ecosystem_recovery(w4);
    assert(static_cast<int>(waves.size()) == NUM_ECOSYSTEMS);
    auto buckets = compute_lag_telemetry_buckets(w4);
    assert(static_cast<int>(buckets.size()) == NUM_LAG_PROFILES);
    auto handoff = compute_handoff_latency_matrix(w4);
    assert(handoff[0][0] == 0.0);

    auto sent = build_sentinels_32();
    assert(static_cast<int>(sent.size()) == NUM_SENTINELS);
    auto timelines = build_sentinel_timelines(sent, reg, graph);
    assert(static_cast<int>(timelines.size()) == NUM_SENTINELS);
    auto crn_recs = run_crn_ensemble(sent, 4, 2);
    assert(static_cast<int>(crn_recs.size()) == NUM_SENTINELS * 4 * NUM_POLICIES);
    auto crn_c = compute_global_crn_contrasts(sent, crn_recs, 4);
    assert(static_cast<int>(crn_c.size()) == NUM_POLICIES - 1);
    const auto& rrule = lookup_role_group_rule(0, 4);
    assert(rrule.awareness_gain_fp > 0);
}

static void test_svg_generation() {
    std::string bar = render_bar_svg("Bar", "Sub", "Y", {{"A", 1.5, "#2563eb"}});
    assert(validate_svg_xml(bar));
    std::string line = render_line_svg("Line", "Sub", "X", "Y", {{1.0, 2.0, 3.0}}, {"S0"}, {"#dc2626"});
    assert(validate_svg_xml(line));
    std::string mat = render_matrix_svg("Mat", "Sub", {"R0"}, {"C0"}, {{5.0}});
    assert(validate_svg_xml(mat));
    std::string forest = render_forest_svg("Forest", "Sub", "Delta", {{"P1", -0.2, -0.3, -0.1}});
    assert(validate_svg_xml(forest));
}

static void test_advisory_and_provenance() {
    auto jobs = build_factorial_jobs(true);
    auto w4 = run_factorial(jobs, 4);
    auto feed = generate_advisory_feed(w4);
    assert(feed.size() == 64);
    std::string fcsv = format_advisory_feed_csv(feed);
    assert(fcsv.find("SYNTH-2026-") != std::string::npos);

    auto prov = build_provenance_attestations(w4);
    assert(prov.size() == 64);
    std::string pcsv = format_provenance_attestations_csv(prov);
    assert(pcsv.find("ART-") != std::string::npos);

    auto eco_rep = compute_ecosystem_benchmarks(w4);
    std::string ecsv = format_ecosystem_report_csv(eco_rep);
    assert(ecsv.find("E0_SOURCE_FORGE") != std::string::npos);
    assert(ecsv.find("E6_PRODUCTION_FRONTLINE") != std::string::npos);

    auto tradeoffs = compute_policy_ecosystem_tradeoffs(w4);
    assert(static_cast<int>(tradeoffs.size()) == NUM_POLICIES);
    std::string tcsv = format_tradeoff_matrix_csv(tradeoffs);
    assert(tcsv.find("P7_BalancedRecovery") != std::string::npos);

    const auto& reg = canonical_registry();
    auto rg_mat = build_role_group_eco_matrix(reg);
    std::string rcsv = format_role_group_matrix_csv(rg_mat);
    assert(rcsv.find("group_id") != std::string::npos);
    std::string eaud = format_entity_specialization_audit_csv(reg);
    assert(eaud.find("ENT_255") != std::string::npos);

    auto fix = run_ecosystem_fixtures(reg, canonical_dep_graph());
    std::string fixcsv = format_ecosystem_fixtures_csv(fix);
    assert(fixcsv.find("FIX_E0_PATCH_SURGE") != std::string::npos);
    assert(fixcsv.find("FIX_E6_FRONTLINE_SLA") != std::string::npos);

    auto hmat = compute_handoff_latency_matrix(w4);
    std::string hcsv = format_handoff_matrix_csv(hmat);
    assert(hcsv.find("from_eco") != std::string::npos);

    auto vsum = summarize_vuln_classes(w4);
    std::string vcsv = format_vuln_class_benchmarks_csv(vsum);
    assert(vcsv.find("V0_ZERO_CONTROL") != std::string::npos);
    assert(vcsv.find("V7_WORMABLE_BASE_IMG") != std::string::npos);

    auto psum = summarize_policies(w4);
    std::string pacsv = format_policy_audit_csv(psum);
    assert(pacsv.find("P0_NoMitigation") != std::string::npos);

    auto waves = plan_cross_ecosystem_recovery(w4);
    std::string wcsv = format_recovery_plan_csv(waves);
    assert(wcsv.find("wave_id") != std::string::npos);

    auto buckets = compute_lag_telemetry_buckets(w4);
    std::string bcsv = format_telemetry_buckets_csv(buckets);
    assert(bcsv.find("bucket_id") != std::string::npos);

    RunContext ctx("out", true, 4, 4500, "cpp20", "clang++", "arm64", 10);
    SharedMetrics11a m;
    m.selftest_ok = true;
    m.worker_hashes = {1ULL, 1ULL, 1ULL};
    for (int i = 0; i < 64; ++i) ctx.add_stage("S", "n", 0.0, 1);
    auto inv = verify_all_stage_invariants(ctx, m);
    assert(inv.ok);
    assert(inv.stages_verified == 64);

    auto ers = compute_entity_risk_summary(reg);
    std::string erscsv = format_entity_risk_summary_csv(ers);
    assert(erscsv.find("E3_DEPENDENCY_GRAPH") != std::string::npos);

    auto aud_missing = audit_output_directory("nonexistent_dir_xyz", eco_rep);
    assert(!aud_missing.passed);
    assert(!aud_missing.flags.empty());

    PolicyAuditRow better{1, "P1", 10, 0.1, 0.1, 0.9, 0.4, 0.01, 5.0, 0.1};
    PolicyAuditRow worse{2, "P2", 10, 0.5, 0.5, 0.5, 0.8, 0.05, 2.0, 0.01};
    std::vector<PolicyAuditRow> cmp_rows{better, worse};
    assert(!is_policy_pareto_dominated(better, cmp_rows));
    assert(is_policy_pareto_dominated(worse, cmp_rows));
}

int main() {
    test_registry_and_entities();
    test_rng_and_fixed_point();
    test_stats_and_quantiles();
    test_dep_graph_and_all_pairs();
    test_analytics_and_fixtures();
    test_svg_generation();
    test_advisory_and_provenance();
    std::cout << "[test_federation] ALL TESTS PASSED (256 entities, 78 roles, 65280 directed pairs, 7 ecosystems, worker 1/2/4 parity)\n";
    return 0;
}
