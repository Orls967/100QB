#include "eco_diagnostics.hpp"
#include "config.hpp"
#include "model.hpp"
#include "stats.hpp"

namespace nawasagara {

int write_per_eco_trophic_and_disturbance_diagnostics(RunContext& ctx) {
    int files_written = 0;
    const auto& ecos = ecosystems();
    const auto& ents = entities();
    const auto& dists = disturbances();

    SimResult base = run_ecosystem_sim(default_sim_params(0, 0, 0, 2, 0, 0));
    SimResult m4 = run_ecosystem_sim(default_sim_params(7, 1, 4, 2, 1, 0));

    for (int e = 0; e < N_ECOS; ++e) {
        size_t ue = static_cast<size_t>(e);
        const auto& eco = ecos[ue];

        int64_t prod_sum = 0, herb_sum = 0, prey_sum = 0, pred_sum = 0, decomp_sum = 0;
        for (int id = e * ENTITIES_PER_ECO; id < (e + 1) * ENTITIES_PER_ECO; ++id) {
            const auto& ent = ents[static_cast<size_t>(id)];
            int r = ent.role_id;
            if (r == ROLE_PRODUCER || r == ROLE_HABITAT_BUILDER) {
                prod_sum += ent.init_biomass_fp;
            } else if (r == ROLE_GRAZER || r == ROLE_FILTER_FEEDER || r == ROLE_PLANKTIVORE || r == ROLE_POLLINATOR || r == ROLE_SEED_DISPERSER) {
                herb_sum += ent.init_biomass_fp;
            } else if (r == ROLE_PREY || r == ROLE_OMNIVORE) {
                prey_sum += ent.init_biomass_fp;
            } else if (r == ROLE_MESOPREDATOR || r == ROLE_PREDATOR || r == ROLE_APEX_PREDATOR) {
                pred_sum += ent.init_biomass_fp;
            } else {
                decomp_sum += ent.init_biomass_fp;
            }
        }

        std::vector<std::vector<std::string>> pyr_rows{
            {"T1_Producers_Builders", fmt_fp4(prod_sum), fmt_fp4(base.eco[ue].final_biomass_fp), fmt_fp4(m4.eco[ue].final_biomass_fp)},
            {"T2_Herbivores_Mutualists", fmt_fp4(herb_sum), fmt_fp4(base.eco[ue].second_metric_fp), fmt_fp4(m4.eco[ue].second_metric_fp)},
            {"T3_Prey_Omnivores", fmt_fp4(prey_sum), fmt_fp4(base.eco[ue].primary_metric_fp), fmt_fp4(m4.eco[ue].primary_metric_fp)},
            {"T4_Predators_Apex", fmt_fp4(pred_sum), fmt_fp4(base.eco[ue].third_metric_fp), fmt_fp4(m4.eco[ue].third_metric_fp)},
            {"T5_Decomposers_Engineers", fmt_fp4(decomp_sum), fmt_fp4(base.eco[ue].habitat_cover_fp), fmt_fp4(m4.eco[ue].habitat_cover_fp)},
        };
        std::string rel_pyr = "ecosystems/" + eco.slug + "/trophic_pyramid_" + eco.slug + ".csv";
        ctx.write_csv("S38", rel_pyr, {"trophic_tier", "init_bio", "base_ref", "m4_cyclone_ref"}, pyr_rows, "eco_csv");
        files_written++;

        std::vector<std::vector<std::string>> dist_rows;
        dist_rows.reserve(8);
        for (int di = 0; di < 8; ++di) {
            SimResult r0 = run_ecosystem_sim(default_sim_params(di, 1, 0, 2, 1, 0));
            SimResult r4 = run_ecosystem_sim(default_sim_params(di, 1, 4, 2, 1, 0));
            dist_rows.push_back({
                dists[static_cast<size_t>(di)].code,
                fmt_fp4(r0.eco[ue].final_biomass_fp),
                fmt_fp4(r4.eco[ue].final_biomass_fp),
                fmt_fp4(r4.eco[ue].final_biomass_fp - r0.eco[ue].final_biomass_fp),
                std::to_string(r0.eco[ue].recovery_steps),
                std::to_string(r4.eco[ue].recovery_steps),
            });
        }
        std::string rel_dist = "ecosystems/" + eco.slug + "/disturbance_matrix_" + eco.slug + ".csv";
        ctx.write_csv("S38", rel_dist, {
            "dist_id", "m0_final_bio", "m4_final_bio", "m4_gain", "m0_recov_steps", "m4_recov_steps",
        }, dist_rows, "eco_csv");
        files_written++;

        // 3. 4 env x 4 connectivity matrix for this ecosystem
        const auto& envs = env_regimes();
        const auto& conns = connectivities();
        std::vector<std::vector<std::string>> ec_rows;
        ec_rows.reserve(16);
        for (int vi = 0; vi < 4; ++vi) {
            for (int ci = 0; ci < 4; ++ci) {
                SimResult r = run_ecosystem_sim(default_sim_params(2, vi, 4, ci, 1, 0));
                ec_rows.push_back({
                    envs[static_cast<size_t>(vi)].code,
                    conns[static_cast<size_t>(ci)].code,
                    fmt_fp4(r.eco[ue].final_biomass_fp),
                    fmt_fp4(r.eco[ue].habitat_cover_fp),
                    fmt_fp4(r.eco[ue].primary_metric_fp),
                });
            }
        }
        std::string rel_ec = "ecosystems/" + eco.slug + "/env_conn_matrix_" + eco.slug + ".csv";
        ctx.write_csv("S38", rel_ec, {
            "env_id", "conn_id", "final_bio", "hab_cover", "primary_metric",
        }, ec_rows, "eco_csv");
        files_written++;

        // 4. 3 harvest x 4 init regime matrix for this ecosystem
        const auto& harvs = harvests();
        const auto& inits = init_regimes();
        std::vector<std::vector<std::string>> hi_rows;
        hi_rows.reserve(12);
        for (int hi = 0; hi < 3; ++hi) {
            for (int ii : {0, 1, 4, 7}) {
                SimResult r = run_ecosystem_sim(default_sim_params(1, 0, 0, 2, hi, ii));
                hi_rows.push_back({
                    harvs[static_cast<size_t>(hi)].code,
                    inits[static_cast<size_t>(ii)].code,
                    fmt_fp4(r.eco[ue].final_biomass_fp),
                    fmt_fp4(r.eco[ue].min_biomass_fp),
                    fmt_fp4(r.eco[ue].primary_metric_fp),
                });
            }
        }
        std::string rel_hi = "ecosystems/" + eco.slug + "/harvest_init_matrix_" + eco.slug + ".csv";
        ctx.write_csv("S38", rel_hi, {
            "harv_id", "init_id", "final_bio", "min_bio", "primary_metric",
        }, hi_rows, "eco_csv");
        files_written++;

        std::string rel_man = "ecosystems/" + eco.slug + "/manifest_" + eco.slug + ".csv";
        ctx.write_csv("S38", rel_man, {"eco_code", "target_metric", "benchmark_target", "entities"}, {{
            eco.code, eco.target_name, fmt_fp4(eco.benchmark_target), std::to_string(ENTITIES_PER_ECO),
        }}, "eco_csv");
        files_written++;
    }
    return files_written;
}

} // namespace nawasagara
