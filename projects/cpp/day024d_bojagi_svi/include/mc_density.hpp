#pragma once

#include "ssvi.hpp"
#include "svi_raw.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace bojagi {

struct DensityCDFTable {
    RawSVI raw;
    double u_lo{0.0};
    double u_hi{0.0};
    double du{0.0};
    int n_nodes{0};
    bool monotone_ok{false};
    double left_tail{0.0};
    double right_tail{0.0};
    std::vector<double> u_vals;
    std::vector<double> F_vals;

    // Inverse CDF sampling: map U in (0, 1) -> X = m + sigma * sinh(u(U)).
    double sample_x(double u_prob) const noexcept;
};

struct A6RepriceResult {
    double max_abs_z{0.0};
    double min_se{1e300};
    int tests_count{0};
    int non_finite_count{0};
    int cdf_monotone_failures{0};
};

struct MCRunRecord {
    int slice_id;
    int s12_idx;
    int n_samples;
    int stream_idx;
    double atm_call_est;
    double sd_n;
    double slope;
};

struct MCConvSliceResult {
    int slice_id;
    int s12_idx;
    double theta;
    std::array<int, 3> sizes{};
    std::array<double, 3> mean_call{};
    std::array<double, 3> sd_n{};
    double slope{0.0};
    double exact_atm_call{0.0};
    bool cdf_monotone_ok{false};
    int non_finite_count{0};
    std::vector<MCRunRecord> records;
};

struct MCConvResult {
    std::vector<MCConvSliceResult> slices;
    int total_runs{0};
    int non_finite_count{0};
    int cdf_monotone_failures{0};
    double elapsed_sec{0.0};
};

// Build dense u-space CDF table F(u) = 1 - D(m + sigma*sinh(u)) with tails <= 1e-14.
DensityCDFTable build_density_cdf_table(const RawSVI& raw, int n_nodes = 32768);

// Run Anchor A6: 12 S12 slices x (E[e^X]=1 + 9 strikes q*sqrt(theta)), n_samples (10^6 full).
A6RepriceResult run_anchor_a6(
    const std::vector<SSVISliceSpec>& s12,
    uint64_t seed,
    int n_samples,
    int cdf_nodes,
    int workers);

// Run Layer C MC convergence: 12 S12 slices x 3 sizes x streams_per_size.
MCConvResult run_mc_convergence(
    const std::vector<SSVISliceSpec>& s12,
    uint64_t seed,
    const std::array<int, 3>& sizes,
    int streams_per_size,
    int cdf_nodes,
    int workers);

// OLS slope of ln(sd_n) on ln(n) over 3 sizes.
double ols_log_slope(const std::array<int, 3>& sizes, const std::array<double, 3>& sds) noexcept;

}  // namespace bojagi
