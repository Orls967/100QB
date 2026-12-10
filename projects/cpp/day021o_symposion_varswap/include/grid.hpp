#pragma once
#include "heston.hpp"
#include "qe_mc.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace symposion {

struct GridCell {
    int cell_id = 0;
    std::string set_id;
    double T = 0.0;
    double dK_ratio = 0.0;
    double dK = 0.0;
    double L = 0.0;
    double kvar_closed = 0.0;
    double rep_cos = 0.0;
    double rep_sym = 0.0;
    double bias_total = 0.0;
    double bias_trunc_pred = 0.0;
    double gp_cos_max_diff = 0.0;
};

struct ComboSummary {
    std::string set_id;
    double T = 0.0;
    double kvar_closed = 0.0;
    double kvar_cf = 0.0;
    double rep_fine = 0.0;
    double atm_iv2 = 0.0;
    double slope_dK = 0.0;
    double l_min = -1.0;
    QEMCResult mc;
};

struct GridOutput {
    std::string mode;
    uint64_t seed = 0;
    int workers = 1;
    std::vector<GridCell> cells;
    std::vector<ComboSummary> combos;
    QEMCResult p0_mc;
    double p0_rep_err = 0.0;
    double p0_bs_pred = 0.0;
    double p0_kvar_err = 0.0;
    double a1_max_err = 0.0;
    double a2_max_err = 0.0;
    double a3_max_err = 0.0;
    double a4_max_err = 0.0;
    double a5_max_err = 0.0;
    double a8_max_err = 0.0;
    uint64_t grid_checksum_fnv1a = 0;
};

GridOutput run_grid(const std::string& mode, int workers, uint64_t seed);

} // namespace symposion
