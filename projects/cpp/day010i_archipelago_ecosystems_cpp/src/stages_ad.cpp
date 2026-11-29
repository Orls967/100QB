#include "stages.hpp"
#include "audit_eco.hpp"
#include "config.hpp"
#include "eco_diagnostics.hpp"
#include "fixtures.hpp"
#include "model.hpp"
#include "rng.hpp"
#include "scenario.hpp"
#include "stats.hpp"
#include <chrono>
#include <cstdio>

namespace nawasagara {

namespace {
double secs_since(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}
std::string bstr(bool v) { return v ? "true" : "false"; }
} // namespace

void run_groups_ad(RunContext& ctx, SharedMetrics10i& m, const SelftestOutcome& st) {
    const auto& ecos = ecosystems();
    const auto& rls = roles();
    const auto& ents = entities();
    const auto& dists = disturbances();
    const auto& envs = env_regimes();
    const auto& conns = connectivities();
    const auto& inits = init_regimes();
    const auto& harvs = harvests();

    // S01: Config units
    auto t0 = std::chrono::steady_clock::now();
    ctx.write_csv("S01", "s01_config_units.csv", {"param", "value", "unit"}, {
        {"fp_scale", std::to_string(FP_SCALE), "basis_10000"},
        {"n_steps", std::to_string(N_STEPS), "steps"},
        {"n_ecosystems", std::to_string(N_ECOS), "ecosystems"},
        {"n_roles", std::to_string(N_ROLES), "roles"},
        {"n_entities", std::to_string(N_ENTITIES), "entity_cohorts"},
        {"master_seed", std::to_string(MASTER_SEED), "u64"},
    }, "stage_csv");
    ctx.record_stage("S01", "config_units", secs_since(t0), 1);

    // S02: 16 canonical roles
    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> role_rows;
    role_rows.reserve(N_ROLES);
    for (const auto& r : rls) {
        char rid[16], mask[16];
        std::snprintf(rid, sizeof(rid), "R%02d", r.id);
        std::snprintf(mask, sizeof(mask), "0x%04x", r.interact_mask);
        role_rows.push_back({
            rid, r.code, bstr(r.can_migrate), bstr(r.is_wator_baseline), r.wator_origin,
            fmt_fp4(r.growth_fp), fmt_fp4(r.mort_fp), fmt_fp4(r.feed_eff_fp),
            mask, r.audit_metric, r.jobdesk,
        });
    }
    ctx.write_csv("S02", "s02_role_registry.csv", {
        "role_id", "code", "can_migrate", "wator_baseline", "origin",
        "growth_rate", "mort_rate", "feed_eff", "interact_mask", "audit_metric", "jobdesk",
    }, role_rows, "stage_csv");
    ctx.record_stage("S02", "role_registry", secs_since(t0), 1);

    // S03: Wa-Tor baseline mapping
    t0 = std::chrono::steady_clock::now();
    ctx.write_csv("S03", "s03_wator_baseline_map.csv", {
        "role_code", "wator_species", "semantic_preserved", "extension_note",
    }, {
        {"PREY", "FISH", "true", "Reproduksi cepat dari produsen & sumber energi predator"},
        {"PREDATOR", "SHARK", "true", "Memangsa PREY/GRAZER; mortalitas kelaparan bila mangsa habis"},
        {"PRODUCER..NUTRIENT_TRANSPORTER", "EXTENSION_14", "true", "Perluasan eksplisit 14 peran fungsional di luar kisi Wa-Tor"},
    }, "stage_csv");
    ctx.record_stage("S03", "wator_baseline_map", secs_since(t0), 1);

    // S04: 128 entities
    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> ent_rows;
    ent_rows.reserve(N_ENTITIES);
    for (const auto& ent : ents) {
        char rid[16];
        std::snprintf(rid, sizeof(rid), "R%02d", ent.role_id);
        ent_rows.push_back({
            ent.code, rid, rls[static_cast<size_t>(ent.role_id)].code,
            ecos[static_cast<size_t>(ent.home_eco)].code, fmt_fp4(ent.init_biomass_fp), fmt_fp4(ent.affinity_fp), ent.jobdesk,
        });
    }
    ctx.write_csv("S04", "s04_entities_128.csv", {
        "entity_id", "role_id", "role_code", "home_eco", "init_biomass", "affinity", "jobdesk",
    }, ent_rows, "stage_csv");
    ctx.record_stage("S04", "entities_128", secs_since(t0), 1);

    // S05: 4 ecosystems map
    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> eco_rows;
    for (const auto& eco : ecos) {
        eco_rows.push_back({
            eco.code, eco.name, fmt_fp4(eco.base_cap_fp), fmt_fp4(eco.init_nutrient_fp),
            fmt_fp4(eco.init_detritus_fp), fmt_fp4(eco.inflow_rate_fp), fmt_fp4(eco.outflow_rate_fp),
            eco.target_name, fmt_fp4(eco.benchmark_target),
        });
    }
    ctx.write_csv("S05", "s05_ecosystems_map.csv", {
        "eco_code", "name", "base_cap", "init_nutrient", "init_detritus",
        "inflow_rate", "outflow_rate", "target_metric", "benchmark_target",
    }, eco_rows, "stage_csv");
    ctx.record_stage("S05", "ecosystems_map", secs_since(t0), 1);

    // S06: Output schema
    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> schema_rows;
    const auto& hdrs = scenario_headers();
    for (size_t i = 0; i < hdrs.size(); ++i) {
        schema_rows.push_back({std::to_string(i + 1), hdrs[i], "fixed_point_or_code"});
    }
    ctx.write_csv("S06", "s06_output_schema.csv", {"col_idx", "header", "type"}, schema_rows, "stage_csv");
    ctx.record_stage("S06", "output_schema", secs_since(t0), 1);

    // S07: Interaction fixture
    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> int_rows;
    for (int r = 0; r < N_ROLES; ++r) {
        int allowed = 0;
        for (int t = 0; t < N_ROLES; ++t) {
            if (allowed_interaction(r, t)) allowed++;
        }
        int_rows.push_back({
            rls[static_cast<size_t>(r)].code, std::to_string(allowed),
            bstr(allowed_interaction(r, ROLE_PREY)), bstr(allowed_interaction(r, ROLE_PRODUCER)),
        });
    }
    ctx.write_csv("S07", "s07_interaction_fixture.csv", {"role", "allowed_targets", "eats_prey", "eats_producer"}, int_rows, "stage_csv");
    ctx.record_stage("S07", "interaction_fixture", secs_since(t0), 1);

    // S08: Selftest summary
    t0 = std::chrono::steady_clock::now();
    char rng_hex[32];
    std::snprintf(rng_hex, sizeof(rng_hex), "%016llx", static_cast<unsigned long long>(st.rng_ref_u64));
    ctx.write_csv("S08", "s08_selftest_summary.csv", {
        "rng_ref_u64", "max_mass_bal_err", "zero_harv_bio", "heavy_harv_bio", "budget_units", "jain_bal", "jain_skew", "all_ok",
    }, {{
        rng_hex, fmt_fp4(st.max_mass_bal_err_fp), fmt_fp4(st.zero_harv_bio_fp),
        fmt_fp4(st.heavy_harv_bio_fp), fmt_fp4(st.budget_units_fp), fmt_fp4(st.jain_balanced_fp),
        fmt_fp4(st.jain_skewed_fp), bstr(st.all_ok),
    }}, "stage_csv");
    ctx.record_stage("S08", "selftest_summary", secs_since(t0), 1);

    // Group B: S09-S18
    t0 = std::chrono::steady_clock::now();
    SimResult base_sim = run_ecosystem_sim(default_sim_params(0, 0, 0, 2, 0, 0));
    std::vector<std::vector<std::string>> s09_rows;
    for (int e = 0; e < N_ECOS; ++e) {
        size_t ue = static_cast<size_t>(e);
        s09_rows.push_back({ecos[ue].code, fmt_fp4(base_sim.eco[ue].final_biomass_fp), fmt_fp4(base_sim.eco[ue].habitat_cover_fp), fmt_fp4(base_sim.eco[ue].primary_metric_fp)});
    }
    ctx.write_csv("S09", "s09_eco_baseline.csv", {"eco", "final_bio", "hab_cover", "primary_metric"}, s09_rows, "stage_csv");
    ctx.record_stage("S09", "eco_baseline", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> s10_rows;
    for (int e = 0; e < N_ECOS; ++e) {
        size_t ue = static_cast<size_t>(e);
        s10_rows.push_back({ecos[ue].code, fmt_fp4(ecos[ue].base_cap_fp), fmt_fp4(base_sim.eco[ue].min_biomass_fp), fmt_fp4(base_sim.eco[ue].final_biomass_fp)});
    }
    ctx.write_csv("S10", "s10_habitat_capacities.csv", {"eco", "base_cap", "min_bio", "final_bio"}, s10_rows, "stage_csv");
    ctx.record_stage("S10", "habitat_capacities", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> s11_rows;
    for (const auto& d : dists) {
        SimResult r = run_ecosystem_sim(default_sim_params(d.id, 0, 0, 2, 1, 0));
        s11_rows.push_back({d.code, std::to_string(d.start_step), std::to_string(d.duration), fmt_fp4(d.severity_fp), fmt_fp4(r.total_biomass_fp), fmt_fp4(r.mean_recovery_step)});
    }
    ctx.write_csv("S11", "s11_disturbance_profiles.csv", {"dist_id", "start", "dur", "severity", "total_bio", "mean_recov"}, s11_rows, "stage_csv");
    ctx.record_stage("S11", "disturbance_profiles", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> s12_rows;
    for (const auto& v : envs) {
        SimResult r = run_ecosystem_sim(default_sim_params(1, v.id, 0, 2, 1, 0));
        s12_rows.push_back({v.code, fmt_fp4(v.temp_shift_fp), fmt_fp4(v.sal_shift_fp), fmt_fp4(v.nutrient_mul), fmt_fp4(r.total_biomass_fp)});
    }
    ctx.write_csv("S12", "s12_env_regimes.csv", {"env_id", "temp_shift", "sal_shift", "nutr_mul", "total_bio"}, s12_rows, "stage_csv");
    ctx.record_stage("S12", "env_regimes", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> s13_rows;
    for (const auto& c : conns) {
        SimResult r = run_ecosystem_sim(default_sim_params(2, 0, 0, c.id, 1, 0));
        s13_rows.push_back({c.code, fmt_fp4(c.mig_rate_fp), fmt_fp4(r.total_biomass_fp), fmt_fp4(r.eco_equity_jain_fp)});
    }
    ctx.write_csv("S13", "s13_connectivity_levels.csv", {"conn_id", "mig_rate", "total_bio", "eco_jain"}, s13_rows, "stage_csv");
    ctx.record_stage("S13", "connectivity_levels", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> s14_rows;
    for (const auto& ir : inits) {
        SimResult r = run_ecosystem_sim(default_sim_params(0, 0, 0, 2, 0, ir.id));
        s14_rows.push_back({ir.code, fmt_fp4(ir.prod_mul), fmt_fp4(ir.cons_mul), fmt_fp4(ir.pred_mul), fmt_fp4(r.total_biomass_fp)});
    }
    ctx.write_csv("S14", "s14_init_regimes.csv", {"init_id", "prod_mul", "cons_mul", "pred_mul", "total_bio"}, s14_rows, "stage_csv");
    ctx.record_stage("S14", "init_regimes", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    SimResult r_m0 = run_ecosystem_sim(default_sim_params(7, 1, 0, 2, 1, 0));
    SimResult r_m1 = run_ecosystem_sim(default_sim_params(7, 1, 1, 2, 1, 0));
    ctx.write_csv("S15", "s15_habitat_fixture.csv", {"strat", "total_bio", "mean_recov", "mass_err"}, {
        {"M0_Control", fmt_fp4(r_m0.total_biomass_fp), fmt_fp4(r_m0.mean_recovery_step), fmt_fp4(r_m0.mass_balance_err_fp)},
        {"M1_Habitat", fmt_fp4(r_m1.total_biomass_fp), fmt_fp4(r_m1.mean_recovery_step), fmt_fp4(r_m1.mass_balance_err_fp)},
    }, "stage_csv");
    ctx.record_stage("S15", "habitat_fixture", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    ctx.write_csv("S16", "s16_zero_disturbance_ctrl.csv", {"dist_id", "mean_recov", "total_bio", "mass_err"}, {{
        "D0_None", fmt_fp4(base_sim.mean_recovery_step), fmt_fp4(base_sim.total_biomass_fp), fmt_fp4(base_sim.mass_balance_err_fp),
    }}, "stage_csv");
    ctx.record_stage("S16", "zero_disturbance_ctrl", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    int range_viol = 0;
    for (int e = 0; e < N_ECOS; ++e) {
        if (base_sim.eco[static_cast<size_t>(e)].final_biomass_fp < 0 || r_m0.eco[static_cast<size_t>(e)].final_biomass_fp < 0) range_viol++;
    }
    m.range_viol += range_viol;
    ctx.write_csv("S17", "s17_range_audit.csv", {"range_viol", "neg_states", "role_viol"}, {{
        std::to_string(range_viol), std::to_string(base_sim.negative_states + r_m0.negative_states), std::to_string(base_sim.role_violations),
    }}, "stage_csv");
    ctx.record_stage("S17", "range_audit", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    ctx.write_csv("S18", "s18_env_summary.csv", {"metric", "value"}, {
        {"baseline_total_bio", fmt_fp4(base_sim.total_biomass_fp)},
        {"cyclone_m0_bio", fmt_fp4(r_m0.total_biomass_fp)},
        {"cyclone_m1_bio", fmt_fp4(r_m1.total_biomass_fp)},
    }, "stage_csv");
    ctx.record_stage("S18", "env_summary", secs_since(t0), 1);

    // Group C: S19-S28
    struct RoleStage { const char* id; const char* name; const char* file; int ra; int rb; };
    const RoleStage r_stages[8] = {
        {"S19", "producer_dynamics", "s19_producer_dynamics.csv", ROLE_PRODUCER, ROLE_POLLINATOR},
        {"S20", "consumer_dynamics", "s20_consumer_dynamics.csv", ROLE_GRAZER, ROLE_FILTER_FEEDER},
        {"S21", "wator_prey_predator", "s21_wator_prey_pred.csv", ROLE_PREY, ROLE_PREDATOR},
        {"S22", "nutrient_flow", "s22_nutrient_flow.csv", ROLE_NUTRIENT_TRANSPORT, ROLE_PLANKTIVORE},
        {"S23", "detritus_decomp", "s23_detritus_decomp.csv", ROLE_DETRITIVORE, ROLE_DECOMPOSER},
        {"S24", "habitat_builder_eng", "s24_habitat_builder_eng.csv", ROLE_HABITAT_BUILDER, ROLE_ECOSYSTEM_ENGINEER},
        {"S25", "repro_mort_audit", "s25_repro_mort_audit.csv", ROLE_SEED_DISPERSER, ROLE_OMNIVORE},
        {"S26", "migration_audit", "s26_migration_audit.csv", ROLE_MESOPREDATOR, ROLE_APEX_PREDATOR},
    };
    for (const auto& rs : r_stages) {
        auto ts = std::chrono::steady_clock::now();
        size_t ua = static_cast<size_t>(rs.ra);
        size_t ub = static_cast<size_t>(rs.rb);
        ctx.write_csv(rs.id, rs.file, {"role", "contrib_base", "contrib_cyclone", "can_migrate"}, {
            {rls[ua].code, fmt_fp4(base_sim.role_contrib_fp[ua]), fmt_fp4(r_m0.role_contrib_fp[ua]), bstr(rls[ua].can_migrate)},
            {rls[ub].code, fmt_fp4(base_sim.role_contrib_fp[ub]), fmt_fp4(r_m0.role_contrib_fp[ub]), bstr(rls[ub].can_migrate)},
        }, "stage_csv");
        ctx.record_stage(rs.id, rs.name, secs_since(ts), 1);
    }

    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> s27_rows;
    for (int r = 0; r < N_ROLES; ++r) {
        size_t ur = static_cast<size_t>(r);
        s27_rows.push_back({rls[ur].code, rls[ur].audit_metric, fmt_fp4(base_sim.role_contrib_fp[ur]), fmt_fp4(r_m1.role_contrib_fp[ur])});
    }
    ctx.write_csv("S27", "s27_role_audit_all16.csv", {"role", "audit_metric", "base_contrib", "m1_cyclone_contrib"}, s27_rows, "stage_csv");
    ctx.record_stage("S27", "role_audit_all16", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    ctx.write_csv("S28", "s28_role_dynamics_summary.csv", {"total_roles", "wator_roles", "biodiv_index"}, {{
        std::to_string(N_ROLES), "2 (PREY, PREDATOR)", fmt_fp4(base_sim.biodiv_index_fp),
    }}, "stage_csv");
    ctx.record_stage("S28", "role_dynamics_summary", secs_since(t0), 1);

    // Group D: S29-S38
    t0 = std::chrono::steady_clock::now();
    std::array<EcoFixtureResult, N_ECOS> fix_res{};
    int64_t fix_err = 0;
    std::string fx_msg;
    verify_all_eco_fixtures(fix_res, fix_err, fx_msg);
    m.fixture_max_err_fp = fix_err;
    for (int e = 0; e < N_ECOS; ++e) {
        size_t ue = static_cast<size_t>(e);
        const auto& eco = ecos[ue];
        const auto& fx = fix_res[ue];
        std::string rel = "ecosystems/" + eco.slug + "/fixture_" + eco.slug + ".csv";
        SimResult r_eco = run_ecosystem_sim(default_sim_params(e + 2, e % 4, 0, 2, 1, 0));
        bool ok = fx.passed && r_eco.eco[ue].final_biomass_fp > 0;
        ctx.write_csv("S29", rel, {"eco", "target_metric", "expected_fix", "measured_fix", "abs_err", "sim_primary", "pass"}, {{
            eco.code, eco.target_name, fmt_fp4(fx.expected_fp), fmt_fp4(fx.measured_fp), fmt_fp4(fx.abs_err_fp),
            fmt_fp4(r_eco.eco[ue].primary_metric_fp), bstr(ok),
        }}, "eco_csv");
        m.eco_bench_ok[ue] = ok;
    }
    ctx.record_stage("S29", "eco_fixtures", secs_since(t0), N_ECOS);

    t0 = std::chrono::steady_clock::now();
    for (int e = 0; e < N_ECOS; ++e) {
        size_t ue = static_cast<size_t>(e);
        const auto& eco = ecos[ue];
        std::string rel = "ecosystems/" + eco.slug + "/benchmark_" + eco.slug + ".csv";
        SimResult r_ctrl = run_ecosystem_sim(default_sim_params(0, 0, 0, 2, 0, 0));
        SimResult r_stress = run_ecosystem_sim(default_sim_params(7, 1, 0, 2, 2, 0));
        ctx.write_csv("S30", rel, {
            "regime", "final_bio", "min_bio", "hab_cover", "recov_steps", "primary_metric", "second_metric", "third_metric",
        }, {
            {"Control_D0_H0", fmt_fp4(r_ctrl.eco[ue].final_biomass_fp), fmt_fp4(r_ctrl.eco[ue].min_biomass_fp),
             fmt_fp4(r_ctrl.eco[ue].habitat_cover_fp), std::to_string(r_ctrl.eco[ue].recovery_steps),
             fmt_fp4(r_ctrl.eco[ue].primary_metric_fp), fmt_fp4(r_ctrl.eco[ue].second_metric_fp), fmt_fp4(r_ctrl.eco[ue].third_metric_fp)},
            {"Stress_D7_H2", fmt_fp4(r_stress.eco[ue].final_biomass_fp), fmt_fp4(r_stress.eco[ue].min_biomass_fp),
             fmt_fp4(r_stress.eco[ue].habitat_cover_fp), std::to_string(r_stress.eco[ue].recovery_steps),
             fmt_fp4(r_stress.eco[ue].primary_metric_fp), fmt_fp4(r_stress.eco[ue].second_metric_fp), fmt_fp4(r_stress.eco[ue].third_metric_fp)},
        }, "eco_csv");
    }
    ctx.record_stage("S30", "eco_benchmarks", secs_since(t0), N_ECOS + write_per_eco_detailed_audits(ctx));

    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> s31_rows;
    for (int e = 0; e < N_ECOS; ++e) {
        size_t ue = static_cast<size_t>(e);
        s31_rows.push_back({ecos[ue].code, ecos[ue].target_name, fmt_fp4(base_sim.eco[ue].primary_metric_fp), fmt_fp4(base_sim.eco[ue].second_metric_fp), fmt_fp4(base_sim.eco[ue].third_metric_fp)});
    }
    ctx.write_csv("S31", "s31_unique_eco_metrics.csv", {"eco", "target_name", "primary", "secondary", "tertiary"}, s31_rows, "stage_csv");
    ctx.record_stage("S31", "unique_eco_metrics", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    SimResult r_h0 = run_ecosystem_sim(default_sim_params(0, 0, 0, 2, 0, 0));
    SimResult r_h2 = run_ecosystem_sim(default_sim_params(0, 0, 0, 2, 2, 0));
    m.zero_harv_ok = r_h0.total_harvested_fp == 0 && r_h2.total_harvested_fp > 0 && r_h0.total_biomass_fp > r_h2.total_biomass_fp;
    ctx.write_csv("S32", "s32_zero_harvest_ctrl.csv", {"harv_id", "harvested", "total_bio"}, {
        {"H0_Zero", fmt_fp4(r_h0.total_harvested_fp), fmt_fp4(r_h0.total_biomass_fp)},
        {"H2_Heavy", fmt_fp4(r_h2.total_harvested_fp), fmt_fp4(r_h2.total_biomass_fp)},
    }, "stage_csv");
    ctx.record_stage("S32", "zero_harvest_ctrl", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    SimResult r_c0 = run_ecosystem_sim(default_sim_params(2, 0, 0, 0, 1, 0));
    SimResult r_c3 = run_ecosystem_sim(default_sim_params(2, 0, 0, 3, 1, 0));
    m.zero_conn_ok = r_c0.role_contrib_fp[ROLE_NUTRIENT_TRANSPORT] == 0 && r_c3.role_contrib_fp[ROLE_NUTRIENT_TRANSPORT] > 0;
    ctx.write_csv("S33", "s33_zero_conn_ctrl.csv", {"conn_id", "nutr_transport", "total_bio"}, {
        {"C0_Isolated", fmt_fp4(r_c0.role_contrib_fp[ROLE_NUTRIENT_TRANSPORT]), fmt_fp4(r_c0.total_biomass_fp)},
        {"C3_High", fmt_fp4(r_c3.role_contrib_fp[ROLE_NUTRIENT_TRANSPORT]), fmt_fp4(r_c3.total_biomass_fp)},
    }, "stage_csv");
    ctx.record_stage("S33", "zero_conn_ctrl", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    int64_t max_err = max64(r_h0.mass_balance_err_fp, max64(r_h2.mass_balance_err_fp, max64(r_c0.mass_balance_err_fp, r_c3.mass_balance_err_fp)));
    if (max_err > m.max_mass_bal_err_fp) m.max_mass_bal_err_fp = max_err;
    ctx.write_csv("S34", "s34_mass_balance_audit.csv", {"init_mass", "inflow", "final_mass", "harvested", "outflow", "max_err"}, {{
        fmt_fp4(r_h2.total_init_mass_fp), fmt_fp4(r_h2.total_inflow_fp), fmt_fp4(r_h2.total_final_mass_fp),
        fmt_fp4(r_h2.total_harvested_fp), fmt_fp4(r_h2.total_outflow_fp), fmt_fp4(max_err),
    }}, "stage_csv");
    ctx.record_stage("S34", "mass_balance_audit", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    ctx.write_csv("S35", "s35_population_audit.csv", {"neg_states", "role_violations"}, {{
        std::to_string(r_h0.negative_states + r_h2.negative_states), std::to_string(r_h0.role_violations + r_h2.role_violations),
    }}, "stage_csv");
    ctx.record_stage("S35", "population_audit", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> s36_rows;
    for (int hi = 0; hi < 3; ++hi) {
        SimResult rh = run_ecosystem_sim(default_sim_params(1, 0, 0, 2, hi, 0));
        s36_rows.push_back({harvs[static_cast<size_t>(hi)].code, fmt_fp4(rh.total_biomass_fp), fmt_fp4(rh.total_harvested_fp)});
    }
    ctx.write_csv("S36", "s36_single_factor_sens.csv", {"harv_id", "total_bio", "harvested"}, s36_rows, "stage_csv");
    ctx.record_stage("S36", "single_factor_sens", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    ctx.write_csv("S37", "s37_equity_fixture.csv", {"case", "jain", "gini"}, {
        {"Balanced", fmt_fp4(st.jain_balanced_fp), fmt_fp4(gini_coeff_fp({10000, 10000, 10000, 10000}))},
        {"Skewed", fmt_fp4(st.jain_skewed_fp), fmt_fp4(gini_coeff_fp({10000, 4000, 4000, 4000}))},
    }, "stage_csv");
    ctx.record_stage("S37", "equity_fixture", secs_since(t0), 1);

    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> s38_rows;
    for (int e = 0; e < N_ECOS; ++e) {
        size_t ue = static_cast<size_t>(e);
        s38_rows.push_back({ecos[ue].code, fmt_fp4(base_sim.eco[ue].final_biomass_fp), fmt_fp4(r_m0.eco[ue].final_biomass_fp), fmt_fp4(r_m1.eco[ue].final_biomass_fp)});
    }
    ctx.write_csv("S38", "s38_cross_eco_summary.csv", {"eco", "base_bio", "cyclone_m0", "cyclone_m1"}, s38_rows, "stage_csv");
    ctx.record_stage("S38", "cross_eco_summary", secs_since(t0), 1 + write_per_eco_trophic_and_disturbance_diagnostics(ctx));
}

} // namespace nawasagara
