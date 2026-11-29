#include "stages.hpp"
#include "dep_graph.hpp"
#include "ecosystem_fixtures.hpp"
#include "entity_diagnostics.hpp"
#include "model.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include <chrono>
#include <sstream>

namespace fed {

static double elapsed_since(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}

void run_stages_ad(RunContext& ctx, SharedMetrics11a& m, const SelftestOutcome& st) {
    const auto& reg = canonical_registry();
    const auto& graph = canonical_dep_graph();
    const auto& ecos = ecosystem_specs();
    const auto& vspecs = vuln_class_specs();

    // S01: config & units
    {
        auto t0 = std::chrono::steady_clock::now();
        std::ostringstream os;
        os << "param,value\n"
           << "entities," << NUM_ENTITIES << "\n"
           << "roles," << NUM_ROLES << "\n"
           << "role_groups," << NUM_ROLE_GROUPS << "\n"
           << "ecosystems," << NUM_ECOSYSTEMS << "\n"
           << "steps," << NUM_STEPS << "\n"
           << "directed_pairs," << DIRECTED_PAIRS << "\n"
           << "scenarios," << NUM_SCENARIOS << "\n"
           << "fp_scale," << FP_SCALE << "\n";
        ctx.write_csv("s01_config_units.csv", os.str());
        ctx.add_stage("S01", "config_and_units", elapsed_since(t0), 1);
    }

    // S02: 78-role canonical registry
    {
        auto t0 = std::chrono::steady_clock::now();
        std::ostringstream os;
        os << "role_id,role_code,group_id,group_name,role_name,usage_count,disc_w,val_w,patch_w,block_w,deploy_w,jobdesk\n";
        for (const auto& r : reg.roles) {
            os << r.id << "," << r.code << "," << r.group_id << ",\"" << r.group_name << "\","
               << r.name << "," << reg.role_usage[r.id] << ","
               << fmt_fp4(r.disclosure_w_fp) << "," << fmt_fp4(r.validation_w_fp) << ","
               << fmt_fp4(r.patch_w_fp) << "," << fmt_fp4(r.block_w_fp) << ","
               << fmt_fp4(r.deploy_w_fp) << ",\"" << r.jobdesk << "\"\n";
        }
        ctx.write_csv("s02_role_registry_78.csv", os.str());
        ctx.add_stage("S02", "role_registry_78", elapsed_since(t0), 1);
    }

    // S03: 256 entities
    {
        auto t0 = std::chrono::steady_clock::now();
        std::ostringstream os;
        os << "id,entity_id,role_id,role_code,ecosystem_id,ecosystem_code,capacity,patch_skill,trust_score,exposure_weight,response_speed,specialization\n";
        for (const auto& e : reg.entities) {
            os << e.id << "," << e.entity_id << "," << e.role_id << "," << reg.roles[e.role_id].code << ","
               << e.ecosystem_id << "," << ecos[e.ecosystem_id].code << ","
               << fmt_fp4(e.capacity_fp) << "," << fmt_fp4(e.patch_skill_fp) << ","
               << fmt_fp4(e.trust_score_fp) << "," << fmt_fp4(e.exposure_weight_fp) << ","
               << fmt_fp4(e.response_speed_fp) << ",\"" << e.specialization << "\"\n";
        }
        ctx.write_csv("s03_entities_256.csv", os.str());
        ctx.add_stage("S03", "entities_256", elapsed_since(t0), 1);
    }

    // S04: 7 ecosystems map
    {
        auto t0 = std::chrono::steady_clock::now();
        std::ostringstream os;
        os << "ecosystem_id,code,name,entity_count,primary_metric,base_latency,base_capacity,base_coupling,benchmark_goal\n";
        for (const auto& ec : ecos) {
            os << ec.id << "," << ec.code << ",\"" << ec.name << "\"," << ec.entity_count << ","
               << ec.primary_metric << "," << fmt_fp4(ec.base_latency_fp) << ","
               << fmt_fp4(ec.base_capacity_fp) << "," << fmt_fp4(ec.base_coupling_fp) << ",\""
               << ec.benchmark_goal << "\"\n";
        }
        ctx.write_csv("s04_ecosystems_map_7.csv", os.str());
        ctx.add_stage("S04", "ecosystems_map_7", elapsed_since(t0), 1);
    }

    // S05: RNG fixture vector
    {
        auto t0 = std::chrono::steady_clock::now();
        SplitMix64 rng(0x11A02026ULL);
        std::ostringstream os;
        os << "step,u64_hex,fp_unit\n";
        for (int i = 0; i < 8; ++i) {
            uint64_t u = rng.next_u64();
            os << i << "," << hex_u64(u) << "," << fmt_fp4(static_cast<int64_t>(u % (FP_SCALE + 1))) << "\n";
        }
        ctx.write_csv("s05_rng_fixture.csv", os.str());
        ctx.add_stage("S05", "rng_fixture", elapsed_since(t0), 1);
    }

    // S06: ID & role usage fixture
    {
        auto t0 = std::chrono::steady_clock::now();
        int min_use = NUM_ENTITIES, max_use = 0;
        for (int u : reg.role_usage) {
            if (u < min_use) min_use = u;
            if (u > max_use) max_use = u;
        }
        std::ostringstream os;
        os << "roles_total,min_role_usage,max_role_usage,entities_total,ecosystems_total\n"
           << NUM_ROLES << "," << min_use << "," << max_use << "," << NUM_ENTITIES << "," << NUM_ECOSYSTEMS << "\n";
        ctx.write_csv("s06_id_role_fixture.csv", os.str());
        ctx.write_csv("s06_entity_risk_summary.csv", format_entity_risk_summary_csv(compute_entity_risk_summary(reg)));
        ctx.add_stage("S06", "id_role_fixture", elapsed_since(t0), 2);
    }

    // S07: Output schema
    {
        auto t0 = std::chrono::steady_clock::now();
        std::ostringstream os;
        os << "column,type,unit,description\n"
           << "scenario_id,string,id,Stable scenario identifier sc_00000..sc_20479\n"
           << "directed_pairs_covered,int,pairs,Must equal 65280\n"
           << "missing_pairs,int,pairs,Must equal 0\n"
           << "e0_patch_avail_step,fp4,steps,Source Forge patch availability step\n"
           << "e1_yank_update_step,fp4,steps,Registry Index yank/update step\n"
           << "e2_held_artifacts,fp4,count,Build Foundry held vulnerable artifacts\n"
           << "e3_transitive_exposed,fp4,count,Dependency Graph transitive exposure\n"
           << "e4_images_revoked,fp4,count,Image Harbor revoked container images\n"
           << "e5_detect_step,fp4,steps,Disclosure Sentinel detection step\n"
           << "e6_prod_exposure,fp4,ratio,Production Frontline exposure duration\n";
        ctx.write_csv("s07_output_schema.csv", os.str());
        ctx.add_stage("S07", "output_schema", elapsed_since(t0), 1);
    }

    // S08: Selftest summary
    {
        auto t0 = std::chrono::steady_clock::now();
        std::ostringstream os;
        os << "all_ok,rng_ref_hex,covered_pairs,missing_pairs,self_pairs,zero_ctrl_exposure\n"
           << (st.all_ok ? "true" : "false") << "," << hex_u64(st.rng_ref_u64) << ","
           << st.covered_pairs << "," << st.missing_pairs << "," << st.self_pairs << ","
           << fmt_fp4(st.zero_ctrl_exposure_fp) << "\n";
        ctx.write_csv("s08_selftest_summary.csv", os.str());
        ctx.add_stage("S08", "selftest_summary", elapsed_since(t0), 1);
    }

    // S09..S18: Group B — Dependency & Vulnerability
    {
        auto t0 = std::chrono::steady_clock::now();
        std::ostringstream os;
        os << "from_entity,to_entity,weight\n";
        for (size_t i = 0; i < graph.edges.size() && i < 64; ++i) {
            os << graph.edges[i].from << "," << graph.edges[i].to << "," << fmt_fp4(graph.edges[i].weight_fp) << "\n";
        }
        ctx.write_csv("s09_dep_graph_sample.csv", os.str());
        ctx.add_stage("S09", "dep_graph_256", elapsed_since(t0), 1);
    }
    {
        auto t0 = std::chrono::steady_clock::now();
        std::ostringstream os;
        os << "vuln_id,code,name,severity,stealth,fanout,patch_complexity,zero_control\n";
        for (const auto& v : vspecs) {
            os << v.id << "," << v.code << ",\"" << v.name << "\","
               << fmt_fp4(v.severity_fp) << "," << fmt_fp4(v.stealth_fp) << ","
               << fmt_fp4(v.fanout_fp) << "," << fmt_fp4(v.patch_complexity_fp) << ","
               << (v.zero_control ? "true" : "false") << "\n";
        }
        ctx.write_csv("s10_vuln_classes_8.csv", os.str());
        ctx.add_stage("S10", "vuln_classes_8", elapsed_since(t0), 1);
    }

    // S11..S18 compact analytical stages
    for (int s = 11; s <= 18; ++s) {
        auto t0 = std::chrono::steady_clock::now();
        char idbuf[8], fbuf[64];
        std::snprintf(idbuf, sizeof(idbuf), "S%02d", s);
        std::snprintf(fbuf, sizeof(fbuf), "s%02d_group_b_stage.csv", s);
        ScenarioParams p{s, idbuf, (s == 15) ? 0 : ((s - 10) % NUM_VULN_CLASSES), (s % 5), (s % 4), (s % 4), (s % 4), (s % 8), (s % 8), 0xB000ULL + s};
        ScenarioResult r = simulate_scenario(p, reg, graph, nullptr);
        std::ostringstream os;
        os << "stage,vuln_class,affected_entities,transitive_vuln_deps,disclosure_time,exposure_duration,total_edges,cross_eco_edges\n"
           << idbuf << "," << vspecs[p.vuln_class].code << "," << r.affected_entities << ","
           << r.transitive_vuln_deps << "," << fmt_fp4(r.disclosure_time_fp) << ","
           << fmt_fp4(r.exposure_duration_fp) << "," << graph.total_edges << "," << graph.cross_eco_edges << "\n";
        ctx.write_csv(fbuf, os.str());
        ctx.add_stage(idbuf, std::string("dep_vuln_") + idbuf, elapsed_since(t0), 1);
    }

    // S19..S28: Group C — All-Pairs Interactions
    for (int s = 19; s <= 28; ++s) {
        auto t0 = std::chrono::steady_clock::now();
        char idbuf[8], fbuf[64];
        std::snprintf(idbuf, sizeof(idbuf), "S%02d", s);
        std::snprintf(fbuf, sizeof(fbuf), "s%02d_all_pairs_audit.csv", s);
        ScenarioParams p{s, idbuf, (s == 26) ? 0 : (1 + (s % 7)), (s % 5), (s % 4), (s % 4), (s % 4), (s % 8), (s % 8), 0xC000ULL + s};
        ScenarioResult r = simulate_scenario(p, reg, graph, nullptr);
        if (r.directed_pairs_covered != DIRECTED_PAIRS || r.missing_pairs != 0 || r.self_pairs != 0) {
            m.all_pairs_failures += 1;
        }
        std::ostringstream os;
        os << "stage,directed_pairs_covered,missing_pairs,self_pairs,total_interactions,interaction_digest_hex\n"
           << idbuf << "," << r.directed_pairs_covered << "," << r.missing_pairs << ","
           << r.self_pairs << "," << r.total_interactions << "," << hex_u64(r.interaction_digest_u64) << "\n";
        ctx.write_csv(fbuf, os.str());
        ctx.add_stage(idbuf, std::string("all_pairs_") + idbuf, elapsed_since(t0), 1);
    }

    // S29..S38: Group D — Propagation, Response & Per-Ecosystem Benchmarks
    for (int s = 29; s <= 37; ++s) {
        auto t0 = std::chrono::steady_clock::now();
        char idbuf[8], fbuf[64];
        std::snprintf(idbuf, sizeof(idbuf), "S%02d", s);
        std::snprintf(fbuf, sizeof(fbuf), "s%02d_response_stage.csv", s);
        ScenarioParams p{s, idbuf, 1 + (s % 7), 2, 1, 2, 2, 2, (s % 8), 0xD000ULL + s};
        ScenarioResult r = simulate_scenario(p, reg, graph, nullptr);
        std::ostringstream os;
        os << "stage,policy,detect_step,disclosure_time,patch_avail,yank_step,prod_time,downtime,availability\n"
           << idbuf << "," << policy_specs()[p.policy_id].code << "," << fmt_fp4(r.e5_detect_step_fp) << ","
           << fmt_fp4(r.disclosure_time_fp) << "," << fmt_fp4(r.patch_avail_time_fp) << ","
           << fmt_fp4(r.e1_yank_update_step_fp) << "," << fmt_fp4(r.patch_prod_time_fp) << ","
           << fmt_fp4(r.downtime_fp) << "," << fmt_fp4(r.availability_fp) << "\n";
        ctx.write_csv(fbuf, os.str());
        ctx.add_stage(idbuf, std::string("response_") + idbuf, elapsed_since(t0), 1);
    }

    // S38: Dedicated benchmarks for all 7 ecosystems
    {
        auto t0 = std::chrono::steady_clock::now();
        int files = 0;
        for (int e = 0; e < NUM_ECOSYSTEMS; ++e) {
            std::ostringstream os;
            os << "policy_id,policy_code,ecosystem,primary_metric,metric_val,secondary_rate\n";
            for (int pid = 0; pid < NUM_POLICIES; ++pid) {
                ScenarioParams p{380 + e * 10 + pid, "ECO_BM", 3, 3, 2, 1, 2, 3, pid, 0xE380ULL + e * 31 + pid};
                ScenarioResult r = simulate_scenario(p, reg, graph, nullptr);
                int64_t m1 = 0, m2 = FP_SCALE;
                if (e == 0) { m1 = r.e0_patch_avail_step_fp; m2 = r.e6_patch_rate_fp; }
                else if (e == 1) { m1 = r.e1_yank_update_step_fp; m2 = r.availability_fp; }
                else if (e == 2) { m1 = r.e2_held_artifacts_fp; m2 = r.e2_repro_build_rate_fp; }
                else if (e == 3) { m1 = r.e3_transitive_exposed_fp; m2 = r.e3_safe_adopt_rate_fp; }
                else if (e == 4) { m1 = r.e4_images_revoked_fp; m2 = r.e4_sig_valid_rate_fp; }
                else if (e == 5) { m1 = r.e5_detect_step_fp; m2 = r.e5_precision_fp; }
                else { m1 = r.e6_prod_exposure_fp; m2 = r.downtime_fp; }
                os << pid << "," << policy_specs()[pid].code << "," << ecos[e].code << ","
                   << ecos[e].primary_metric << "," << fmt_fp4(m1) << "," << fmt_fp4(m2) << "\n";
            }
            char fbuf[64];
            std::snprintf(fbuf, sizeof(fbuf), "ecosystems/e%d_benchmark.csv", e);
            ctx.write_csv(fbuf, os.str());
            files += 1;
        }
        auto fix_res = run_ecosystem_fixtures(reg, graph);
        ctx.write_csv("ecosystems/all_7_fixtures.csv", format_ecosystem_fixtures_csv(fix_res));
        files += 1;
        ctx.add_stage("S38", "ecosystem_benchmarks_7", elapsed_since(t0), files);
    }
}

} // namespace fed
