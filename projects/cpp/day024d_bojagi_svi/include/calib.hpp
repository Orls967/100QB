#pragma once

#include "ssvi.hpp"
#include "svi_raw.hpp"

#include <cstdint>
#include <vector>

namespace bojagi {

struct QPInnerResult {
    double a{0.0};
    double d{0.0};
    double c{0.0};
    double sse{1e300};
    bool ok{false};
};

struct CalibFitResult {
    RawSVI params{};
    double sse{1e300};
    double lee_beta{0.0};
    bool degenerate{false};
    int det_neg_R{0};
    double det_gmin{0.0};
};

struct CalibRecord {
    int record_id;
    int slice_id;
    int is_noisy;       // 0 = noiseless (A8), 1 = noisy
    double noise_s;     // 0.0 for noiseless
    int stream_idx;     // 0 for noiseless, 0..15 for noisy
    int constrained;    // 1 = Domain D, 0 = unconstrained
    RawSVI truth;
    RawSVI fit;
    double max_param_err;
    double rmse_w;
    double lee_beta;
    int degenerate;
    int det_neg_R;
    double det_gmin;
};

struct CalibSuiteResult {
    std::vector<CalibRecord> noiseless;
    std::vector<CalibRecord> noisy;
    double max_a8_param_err{0.0};
    int h7_pass_count{0};
    int h7_total_count{0};
    double h7_slope_min{1e300};
    double h7_slope_max{-1e300};
    int h8_lee_violations{0};
    int h8_constrained_total{0};
    int h8_groups_pass{0};
    int h8_groups_total{0};
    int constrained_degenerate_count{0};
    int unconstrained_degenerate_count{0};
    int constrained_arb_count{0};
    int unconstrained_arb_count{0};
    int non_finite_count{0};
    double elapsed_sec{0.0};
};

// Solve inner 3-variable least-squares QP over Domain D (exact 27-face active-set enumeration
// via Householder QR) or unconstrained least squares.
QPInnerResult solve_inner_qp_qr(
    const double* y,
    const double* w_obs,
    int n,
    double sigma,
    bool constrained) noexcept;

// Quasi-explicit calibration (De Marco-Martini / Zeliade style): 6-start Nelder-Mead over (m, ln sigma)
// with ln sigma in (-6, 2) locked in SPEC.md.
CalibFitResult svi_quasi_explicit_calibrate(
    const double* ks,
    const double* w_obs,
    int n,
    bool constrained,
    double k_min_grid,
    double k_max_grid) noexcept;

// Run full or small Layer C calibration suite (noiseless A8 + noisy S12 constrained/unconstrained).
CalibSuiteResult run_calibration_suite(
    const std::vector<SSVISliceSpec>& s64_or_small,
    const std::vector<SSVISliceSpec>& s12_or_small,
    uint64_t seed,
    int streams_per_noise,
    double k_min_grid,
    double k_max_grid,
    int workers);

}  // namespace bojagi
