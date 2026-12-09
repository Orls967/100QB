#ifndef CHRONOS_GRID_HPP
#define CHRONOS_GRID_HPP

#include "eval.hpp"
#include "mc.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace chronos {

struct Config {
    std::string project_name = "day021e_chronos_lookback";
    std::string mode = "full"; // "full" or "small"
    std::uint64_t seed = 2026121031ULL;
    int workers = 8;
    std::vector<int> ms = {8, 16, 32, 64, 128, 256, 512};
    int N = 16384;
    int R = 32;
    OptionParams base_params{};

    // Locked thresholds (SPEC.md)
    int family_size_m = 96;
    double alpha_family = 0.05;
    double z_crit = 3.469454; // Phi^-1(1 - 0.05/(2*96))
    double se_floor = 1e-12;
    double normal_inv_tol = 1e-12;
    double gsg_quad_tol = 1e-6;
    double alpha_lo = 0.42;
    double alpha_hi = 0.58;
    double bridge_ratio_min = 5.0;
    double bgk_reduction_min = 0.70;

    std::string spec_path = "SPEC.md";
    std::string doc_path = "../../../docs/project-explanations/day021e_quant_chronos-lookback.md";
    std::string out_dir = "out";
    bool write_outputs = true;
    bool compress_csv = true;
};

Config default_config();
Config small_config();

struct SlopeMetric {
    ContractType contract;
    double alpha = 0.0;
    bool monotone = false;
};

struct Report {
    std::string project;
    std::uint64_t seed = 0;
    int workers = 0;
    int tests_count = 1;
    bool run_completed_without_errors = true;
    std::string spec_sha256;
    std::string grid_checksum_fnv1a;

    double normal_inv_max_err = 0.0;
    double bgk_beta1_val = 0.0;
    double max_gsg_float_quad_err = 0.0;
    double max_gsg_fixed_quad_err = 0.0;
    double max_gsg_r0_quad_err = 0.0;
    bool boundary_identities_ok = false;
    bool discrete_monotone_ok = false;
    double worst_m512_abs_bias = 0.0;

    double max_bridge_abs_z = 0.0;
    std::string worst_bridge_cell;
    double min_se = 0.0;

    PlaceboResult euro_placebo{};
    PlaceboResult refl_placebo{};

    SlopeMetric slope_float_call{};
    SlopeMetric slope_fix_call{};
    double min_bridge_bias_ratio = 0.0;
    double max_bridge_m16_m64_z = 0.0;
    double min_bgk_reduction = 0.0;

    std::vector<CellResult> results;
    std::vector<CriterionResult> criteria;
    CriteriaSummary criteria_summary;
    std::vector<VacuousFlag> vacuous_flags;

    double runtime_seconds = 0.0;
    int logic_lines_total = 0;
    int logic_lines_catalog = 0;
    int logic_lines_non_catalog = 0;
    int theory_items_total = 0;
    int theory_items_unique = 0;
};

std::vector<CellSpec> build_grid(const Config& cfg);
std::string compute_grid_checksum(const std::vector<CellResult>& results);
Report run_pipeline(const Config& cfg);

} // namespace chronos

#endif
