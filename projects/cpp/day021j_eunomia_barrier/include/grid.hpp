#pragma once

#include "analytic.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace eunomia {

struct CellResult {
    int cell_id = 0;
    std::string contract;
    ContractType type = ContractType::DOC;
    double H = 0.0;
    int m = 0;
    double cont_price = 0.0;
    double bgk_price = 0.0;
    double bgk_wrong_sign_price = 0.0;
    double disc_quad_price = 0.0;
    double mc_mean = 0.0;
    double mc_se = 0.0;
    double mc_std = 0.0;
    double abs_err_cont = 0.0;
    double abs_err_bgk = 0.0;
    double rel_err_bgk = 0.0;
    std::vector<double> rep_means;
};

struct GridConfig {
    bool small_mode = false;
    int workers = 4;
    uint64_t seed = 2026121009ULL;
    int R = 32;
    int M_pairs = 4096;
    int nx = 601;
};

std::vector<CellResult> run_grid(const GridConfig& cfg);
uint64_t compute_grid_checksum(const std::vector<CellResult>& cells);

}  // namespace eunomia
