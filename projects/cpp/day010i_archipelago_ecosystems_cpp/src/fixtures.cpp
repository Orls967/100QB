#include "fixtures.hpp"
#include "stats.hpp"

namespace nawasagara {

EcoFixtureResult verify_mangrove_fixture() {
    int64_t prod_bio = 115000;
    int64_t recruit_rate = 120;
    int64_t expected = fp_mul(prod_bio, recruit_rate);
    int64_t measured = (prod_bio * recruit_rate) / FP_SCALE;
    int64_t err_fp = abs64(expected - measured);
    return {ECO_MANGROVE, "MANGROVE", expected, measured, err_fp, 0, err_fp == 0 && expected == 1380,
            "Propagule recruitment flux = 11.5000 * 0.0120 = 0.1380"};
}

EcoFixtureResult verify_seagrass_fixture() {
    int64_t mean_bio = 1200000;
    int64_t final_bio = 1140000;
    int64_t min_bio = 1020000;
    int64_t swing = fp_div(final_bio - min_bio, mean_bio);
    int64_t measured = max64(0, FP_SCALE - swing);
    int64_t expected = 9000;
    int64_t err_fp = abs64(expected - measured);
    return {ECO_SEAGRASS, "SEAGRASS", expected, measured, err_fp, 0, err_fp == 0,
            "Cover stability = 1.0000 - (114 - 102)/120 = 0.9000"};
}

EcoFixtureResult verify_coral_fixture() {
    int64_t base_cap = ecosystems()[ECO_CORAL].base_cap_fp;
    int64_t hab_bio = 600000;
    int64_t prod_bio = 450000;
    int64_t hab_cover = clamp64(fp_div(hab_bio, base_cap / 4), 0, FP_SCALE);
    int64_t algae_idx = fp_div(prod_bio, base_cap / 2);
    int64_t measured = hab_cover - algae_idx;
    int64_t expected = 5000;
    int64_t err_fp = abs64(expected - measured);
    return {ECO_CORAL, "CORAL", expected, measured, err_fp, 0, err_fp == 0,
            "Coral-algae regime margin = 0.8000 - 0.3000 = 0.5000"};
}

EcoFixtureResult verify_forest_fixture() {
    int64_t pre_dist = 1600000;
    int64_t min_bio = 1280000;
    int64_t measured = fp_div(min_bio, pre_dist);
    int64_t expected = 8000;
    int64_t err_fp = abs64(expected - measured);
    return {ECO_FOREST, "COASTAL_FOREST", expected, measured, err_fp, 0, err_fp == 0,
            "Drought retention = 128.0000 / 160.0000 = 0.8000"};
}

bool verify_all_eco_fixtures(std::array<EcoFixtureResult, N_ECOS>& out, int64_t& max_err, std::string& err_msg) {
    out = {verify_mangrove_fixture(), verify_seagrass_fixture(), verify_coral_fixture(), verify_forest_fixture()};
    max_err = 0;
    for (const auto& r : out) {
        if (r.abs_err_fp > max_err) max_err = r.abs_err_fp;
        if (!r.passed) {
            err_msg = "fixture failed for " + r.code;
            return false;
        }
    }
    return true;
}

} // namespace nawasagara
