#include "selftest.hpp"
#include "config.hpp"
#include "fixtures.hpp"
#include "model.hpp"
#include "rng.hpp"
#include "stats.hpp"
#include "svg.hpp"

namespace nawasagara {

bool run_selftest(SelftestOutcome& out, std::string& err_msg) {
    Xoshiro256pp rng(MASTER_SEED);
    uint64_t u1 = rng.next_u64();
    uint64_t u2 = rng.next_u64();
    out.rng_ref_u64 = u1;
    if (u1 == 0 || u2 == 0 || u1 == u2) {
        err_msg = "rng degenerate";
        return false;
    }

    uint16_t used_roles = 0;
    int eco_counts[N_ECOS]{};
    const auto& ents = entities();
    for (int id = 0; id < N_ENTITIES; ++id) {
        const auto& ent = ents[static_cast<size_t>(id)];
        if (ent.id != id || ent.home_eco < 0 || ent.home_eco >= N_ECOS || ent.role_id < 0 || ent.role_id >= N_ROLES) {
            err_msg = "invalid entity";
            return false;
        }
        used_roles |= static_cast<uint16_t>(1U << ent.role_id);
        eco_counts[ent.home_eco]++;
    }
    if (used_roles != 0xFFFFU) {
        err_msg = "not all 16 roles used";
        return false;
    }
    for (int e = 0; e < N_ECOS; ++e) {
        if (eco_counts[e] != ENTITIES_PER_ECO) {
            err_msg = "eco count != 32";
            return false;
        }
    }
    const auto& rls = roles();
    if (rls[ROLE_PREY].code != "PREY" || !rls[ROLE_PREY].is_wator_baseline ||
        rls[ROLE_PREDATOR].code != "PREDATOR" || !rls[ROLE_PREDATOR].is_wator_baseline) {
        err_msg = "wator baseline mismatch";
        return false;
    }
    if (!allowed_interaction(ROLE_PREDATOR, ROLE_PREY) || allowed_interaction(ROLE_PRODUCER, ROLE_PREDATOR)) {
        err_msg = "role interaction rule mismatch";
        return false;
    }
    for (int r = 0; r < N_ROLES; ++r) {
        const auto& role = rls[static_cast<size_t>(r)];
        if (role.growth_fp <= 0 || role.mort_fp <= 0 || role.feed_eff_fp <= 0 || role.jobdesk.empty()) {
            err_msg = "invalid role parameters";
            return false;
        }
    }

    SimResult r0 = run_ecosystem_sim(default_sim_params(0, 0, 0, 2, 0, 0));
    SimResult r2 = run_ecosystem_sim(default_sim_params(0, 0, 0, 2, 2, 0));
    out.max_mass_bal_err_fp = max64(r0.mass_balance_err_fp, r2.mass_balance_err_fp);
    out.zero_harv_bio_fp = r0.total_biomass_fp;
    out.heavy_harv_bio_fp = r2.total_biomass_fp;
    if (r0.mass_balance_err_fp != 0 || r2.mass_balance_err_fp != 0 || r0.negative_states > 0 || r2.negative_states > 0) {
        err_msg = "mass balance or negative state error";
        return false;
    }
    if (r2.total_biomass_fp >= r0.total_biomass_fp) {
        err_msg = "heavy harvest should reduce biomass";
        return false;
    }

    const auto& strats = strategies();
    for (int m = 1; m <= 4; ++m) {
        const auto& s = strats[static_cast<size_t>(m)];
        int64_t sum = s.habitat_cost_fp + s.keystone_cost_fp + s.corridor_cost_fp;
        if (sum != 1200000 || s.cost_units_fp != 1200000) {
            err_msg = "budget mismatch";
            return false;
        }
    }
    out.budget_units_fp = 1200000;
    out.jain_balanced_fp = jain_equity_fp({10000, 10000, 10000, 10000});
    out.jain_skewed_fp = jain_equity_fp({10000, 4000, 4000, 4000});
    if (out.jain_balanced_fp <= out.jain_skewed_fp) {
        err_msg = "jain equity ordering failed";
        return false;
    }

    std::array<EcoFixtureResult, N_ECOS> fx_out{};
    int64_t fx_err = 0;
    if (!verify_all_eco_fixtures(fx_out, fx_err, err_msg) || fx_err != 0) {
        return false;
    }

    if (fmt_fp4(-12345) != "-1.2345" || fmt_fp4(50) != "0.0050") {
        err_msg = "fmt_fp4 mismatch";
        return false;
    }
    std::string svg = render_bar_svg("Test", "Sub", {"A", "B"}, {5000, 8000}, "u");
    if (!validate_svg_xml(svg) || svg.find("<rect") == std::string::npos) {
        err_msg = "svg validation failed";
        return false;
    }

    out.all_ok = true;
    return true;
}

} // namespace nawasagara
