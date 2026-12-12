#pragma once

#include "svi_raw.hpp"

#include <cstdint>
#include <vector>

namespace bojagi {

struct SSVISliceSpec {
    int slice_id;
    int eta_idx;
    int gamma_idx;
    int rho_idx;
    int theta_idx;
    double eta;
    double gamma;
    double rho;
    double theta;
    double phi;
    double c1;
    double c2;
    bool gj_sufficient;
};

struct SSVISliceResult {
    SSVISliceSpec spec;
    RawSVI raw;
    double det_gmin;
    int det_neg_R;
    int det_neg_in;
    int det_intervals;
    int det_wing;
    double mass_quad;
    double mass_exact;
    double mass_abs_err;
    double lee_wing_slope;
    double max_map_rel_err;
    int non_finite_count;
    int bounds_viol_count;
};

struct LayerBResult {
    std::vector<SSVISliceResult> slices;
    uint64_t digest{0};
    int surfaces_count{0};
    int64_t calendar_checks{0};
    int64_t calendar_violations{0};
    double calendar_min_margin{1e300};
    double max_a4_map_err{0.0};
    double max_a5_mass_err{0.0};
    int gj_sufficient_count{0};
    int gj_sufficient_violations{0};
    double gj_sufficient_min_g{1e300};
    int c1_ge4_count{0};
    int c1_ge4_arb_count{0};
    int c2_gt4_count{0};
    int c2_gt4_arb_count{0};
    int c2_gt4_c1_lt4_count{0};
    int c2_gt4_c1_lt4_arb_free{0};
    int non_finite_count{0};
    int bounds_viol_count{0};
    double elapsed_sec{0.0};
};

// SSVI total variance w(k, theta) = (theta/2)[1 + rho*phi*k + sqrt((phi*k + rho)^2 + 1 - rho^2)].
double ssvi_w_direct(double k, double theta, double phi, double rho) noexcept;

// Exact mapping SSVI -> raw SVI.
RawSVI ssvi_to_raw(double theta, double phi, double rho) noexcept;

// Composite Simpson integration of p(k) over [k0, k1] in u-space with n_intervals.
double ssvi_mass_simpson_u(const RawSVI& raw, double k0, double k1, int n_intervals) noexcept;

// Build full (3,024) or small (252) Layer B slice specs.
std::vector<SSVISliceSpec> build_layer_b_specs(bool full_mode);

// Deterministic locked selection of S_free, S12, S64 from full Layer B specs.
void select_ssvi_subsets(
    const std::vector<SSVISliceSpec>& full_specs,
    std::vector<SSVISliceSpec>& s_free,
    std::vector<SSVISliceSpec>& s12,
    std::vector<SSVISliceSpec>& s64);

// Execute Layer B in parallel across workers with deterministic canonical reduction.
LayerBResult run_layer_b(
    const std::vector<SSVISliceSpec>& specs,
    const double* k_grid,
    int nk,
    int simpson_intervals,
    int workers);

}  // namespace bojagi
