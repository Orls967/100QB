#include "audit_eco.hpp"
#include "config.hpp"
#include "model.hpp"
#include "stats.hpp"

namespace nawasagara {

int write_per_eco_detailed_audits(RunContext& ctx) {
    int files_written = 0;
    const auto& ecos = ecosystems();
    const auto& rls = roles();
    const auto& ents = entities();
    const auto& strats = strategies();

    SimResult base = run_ecosystem_sim(default_sim_params(0, 0, 0, 2, 0, 0));
    SimResult stress = run_ecosystem_sim(default_sim_params(7, 1, 0, 2, 2, 0));

    for (int e = 0; e < N_ECOS; ++e) {
        size_t ue = static_cast<size_t>(e);
        const auto& eco = ecos[ue];

        // 1. Per-ecosystem role inventory & contribution
        std::vector<std::vector<std::string>> role_rows;
        role_rows.reserve(ENTITIES_PER_ECO);
        for (int id = e * ENTITIES_PER_ECO; id < (e + 1) * ENTITIES_PER_ECO; ++id) {
            const auto& ent = ents[static_cast<size_t>(id)];
            const auto& r = rls[static_cast<size_t>(ent.role_id)];
            role_rows.push_back({
                ent.code,
                r.code,
                fmt_fp4(ent.init_biomass_fp),
                fmt_fp4(base.role_contrib_fp[static_cast<size_t>(ent.role_id)]),
                fmt_fp4(stress.role_contrib_fp[static_cast<size_t>(ent.role_id)]),
                r.can_migrate ? "true" : "false",
            });
        }
        std::string rel_role = "ecosystems/" + eco.slug + "/roles_" + eco.slug + ".csv";
        ctx.write_csv("S30", rel_role, {
            "entity_id", "role_code", "init_biomass", "base_role_flux", "stress_role_flux", "can_migrate",
        }, role_rows, "eco_csv");
        files_written++;

        // 2. Per-ecosystem 5-strategy response under ecosystem-targeted disturbance
        int dist_idx = e + 2;
        if (e == ECO_SEAGRASS) dist_idx = 4;
        else if (e == ECO_CORAL) dist_idx = 3;

        std::vector<std::vector<std::string>> strat_rows;
        strat_rows.reserve(5);
        for (int mi = 0; mi < 5; ++mi) {
            SimResult r = run_ecosystem_sim(default_sim_params(dist_idx, 1, mi, 2, 1, 0));
            strat_rows.push_back({
                strats[static_cast<size_t>(mi)].code,
                fmt_fp4(strats[static_cast<size_t>(mi)].cost_units_fp),
                fmt_fp4(r.eco[ue].final_biomass_fp),
                fmt_fp4(r.eco[ue].min_biomass_fp),
                fmt_fp4(r.eco[ue].habitat_cover_fp),
                std::to_string(r.eco[ue].recovery_steps),
                fmt_fp4(r.eco[ue].primary_metric_fp),
                fmt_fp4(r.eco[ue].second_metric_fp),
                fmt_fp4(r.eco[ue].third_metric_fp),
            });
        }
        std::string rel_strat = "ecosystems/" + eco.slug + "/strategies_" + eco.slug + ".csv";
        ctx.write_csv("S30", rel_strat, {
            "strat_id", "cost_units", "final_bio", "min_bio", "hab_cover", "recov_steps",
            "primary_metric", "second_metric", "third_metric",
        }, strat_rows, "eco_csv");
        files_written++;
    }
    return files_written;
}

} // namespace nawasagara
