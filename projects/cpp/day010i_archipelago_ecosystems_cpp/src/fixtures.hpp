#pragma once
#include "config.hpp"
#include <array>
#include <cstdint>
#include <string>

namespace nawasagara {

struct EcoFixtureResult {
    int eco_id;
    std::string code;
    int64_t expected_fp;
    int64_t measured_fp;
    int64_t abs_err_fp;
    int64_t tolerance_fp;
    bool passed;
    std::string note;
};

EcoFixtureResult verify_mangrove_fixture();
EcoFixtureResult verify_seagrass_fixture();
EcoFixtureResult verify_coral_fixture();
EcoFixtureResult verify_forest_fixture();
bool verify_all_eco_fixtures(std::array<EcoFixtureResult, N_ECOS>& out, int64_t& max_err, std::string& err_msg);

} // namespace nawasagara
