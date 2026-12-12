#pragma once

#include "svi_raw.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace bojagi {

inline constexpr int kFullNW = 60;
inline constexpr int kFullNRho = 45;
inline constexpr int kFullNM = 15;
inline constexpr int kFullNSig = 30;
inline constexpr int kFullNB = 50;
inline constexpr int kNK = 4000;
inline constexpr int64_t kFullSeriesCount = 60750000LL;
inline constexpr int64_t kFullCellCount = 243000000000LL;
inline constexpr int kFullBlockCount = 2700;
inline constexpr int64_t kSampleStrideFull = 3375LL;

struct LayerAConfig {
    bool full_mode{true};
    std::vector<int> iw_vals;
    std::vector<int> irho_vals;
    std::vector<int> im_vals;
    std::vector<int> isig_vals;
    std::vector<int> ib_vals;
    int64_t sample_stride{kSampleStrideFull};
};

struct SeriesCoords {
    int iw;
    int irho;
    int im;
    int isig;
    int ib;
};

struct AtlasBucket {
    std::string view;
    double axis1{0.0};
    double axis2{0.0};
    int64_t series_count{0};
    int64_t neg_grid_count{0};
    int64_t neg_R_count{0};
    int64_t lee_class2_count{0};
    int64_t lee_safe_count{0};
    int64_t lee_safe_arb_count{0};
    double sum_g_min_grid{0.0};
    double min_g_min_grid{1e300};
    int64_t sum_neg_count{0};
};

struct SeriesSampleRow {
    int64_t sid;
    int block_id;
    double w_min;
    double rho;
    double m;
    double sigma;
    double b;
    double a;
    int lee_class;
    double g_min_grid;
    int j_gmin;
    int neg_count;
    int neg_runs;
    int first_neg;
    int last_neg;
    double w_min_grid;
    int det_neg_R;
    int det_neg_in;
    double det_gmin;
    double det_k_gmin;
    int det_intervals;
    int det_wing;
};

struct LayerAResult {
    int64_t cells_processed{0};
    int64_t series_processed{0};
    int blocks_processed{0};
    uint64_t digest{0};
    std::vector<uint64_t> block_digests;
    std::vector<uint64_t> block_enum_fwd;
    std::vector<uint64_t> block_enum_mir;

    // Anchor diagnostics (A1, A2).
    double max_a1_wing_err{0.0};
    double max_a2_wstar_err{0.0};
    double max_a2_wgrid_deficit{0.0};

    // Counts & hypothesis diagnostics (H1, H2, H3, H4, H9).
    int64_t lee_class0_count{0};
    int64_t lee_class1_count{0};
    int64_t lee_class2_count{0};
    int64_t neg_grid_series_count{0};
    int64_t neg_R_series_count{0};
    int64_t lee_safe_with_arb_count{0};
    int64_t arb_outside_grid_only_count{0};

    int64_t h1_lee2_violations{0};
    int64_t h2_miss_i{0};
    int64_t h2_miss_ii{0};
    int64_t h2_miss_iii{0};
    int64_t h3_cols_pass{0};
    int64_t h3_cols_total{0};
    int64_t h4_rows_pass{0};
    int64_t h4_rows_total{0};
    int64_t h9_mirror_mismatches{0};
    int64_t h9_self_mirror_series{0};
    int64_t h9_self_mirror_mismatches{0};

    int64_t non_finite_count{0};
    int64_t bounds_viol_count{0};

    std::vector<AtlasBucket> atlas_rows;
    std::vector<SeriesSampleRow> sample_rows;
    double elapsed_sec{0.0};
};

// Initialize static k_j table once (thread-safe).
void init_layer_a_tables() noexcept;
const double* get_k_table() noexcept;

// Integer grid coordinate conversions (exact bit-mirror symmetry).
inline int w_c_of(int iw) noexcept { return 50 * (iw + 1); }
inline int rho_c_of(int irho) noexcept { return -88 + 4 * irho; }
inline int m_c_of(int im) noexcept { return -35 + 5 * im; }
inline int sig_c_of(int isig) noexcept { return 2 * (isig + 1); }
inline int b_c_of(int ib) noexcept { return 3 * (ib + 1); }

inline double w_min_of(int iw) noexcept { return static_cast<double>(w_c_of(iw)) / 10000.0; }
inline double rho_of(int irho) noexcept { return static_cast<double>(rho_c_of(irho)) / 100.0; }
inline double m_of(int im) noexcept { return static_cast<double>(m_c_of(im)) / 100.0; }
inline double sig_of(int isig) noexcept { return static_cast<double>(sig_c_of(isig)) / 100.0; }
inline double b_of(int ib) noexcept { return static_cast<double>(b_c_of(ib)) / 100.0; }

// Exact integer Lee class: 2 if b_c*(100+|rho_c|) > 20000, 1 if == 20000, 0 otherwise.
int lee_class_int(int b_c, int rho_c) noexcept;

// Canonical full-grid ID encode / decode.
int64_t encode_sid(int iw, int irho, int im, int isig, int ib) noexcept;
SeriesCoords decode_sid(int64_t sid) noexcept;
int encode_block_id(int iw, int irho) noexcept;
void decode_block_id(int block_id, int& iw, int& irho) noexcept;
int64_t encode_cell_id(int64_t sid, int j) noexcept;
void decode_cell_id(int64_t cell_id, int64_t& sid, int& j) noexcept;

LayerAConfig build_layer_a_config(bool full_mode);

// Execute Layer A across workers using dynamic atomic block dispatch and canonical block_id reduction.
// If block_order is non-empty, processes those block indices (in 0..n_blocks-1) in the given order.
LayerAResult run_layer_a(
    const LayerAConfig& cfg,
    int workers,
    const std::vector<int>* block_order = nullptr,
    const std::string& dump_series_path = "");

// Re-run a specific subset of full-grid block IDs in shuffled order for Anchor A9 (PLB_ORDER).
std::vector<uint64_t> run_layer_a_block_subset(
    const LayerAConfig& cfg,
    const std::vector<int>& subset_block_indices,
    int workers);

// Measure real heap allocations inside Layer A cell+detector hot loop via alloc_probe (QNT-18 / CPP-06).
uint64_t measure_layer_a_loop_allocs() noexcept;

// Evaluate A3 complex-step derivatives w', w'' on all sampled series x 4,000 strikes in parallel.
double run_anchor_a3_complex_step(
    const std::vector<SeriesSampleRow>& sample_rows,
    int workers,
    int64_t& eval_count_out);

// Dump all 4,000 cells of a single full-grid sid to stdout (for --dump-cells SID).
void dump_single_series_cells(int64_t sid);

}  // namespace bojagi
