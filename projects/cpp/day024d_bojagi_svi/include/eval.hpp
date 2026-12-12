#pragma once

#include "grid.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace bojagi {

inline constexpr double kSEFloor = 1e-12;
inline constexpr double kMaxTStat = 1e3;
inline constexpr double kMaxCohenD = 50.0;
inline constexpr int kAnchorStochasticTests = 124;  // A6: 120 + A7: 4
inline constexpr double kRuntimeLimitSec = 3600.0;
inline constexpr double kPeakRSSLimitMB = 2048.0;
inline constexpr uint64_t kMaxArchiveBytes = 8ULL * 1024ULL * 1024ULL;
inline constexpr int kMaxTrackedFiles = 60;

double z_crit_a() noexcept;

struct VacuousFlag {
    std::string criterion;
    std::string trigger;
};

struct AnchorResult {
    std::string id;
    std::string kind{"anchor"};
    double anchor_value{0.0};
    double estimate{0.0};
    double abs_error{0.0};
    double tolerance{0.0};
    std::string method;
    std::string status;
};

struct HypothesisResult {
    std::string id;
    std::string claim;
    std::string statistic;
    double measured{0.0};
    double threshold{0.0};
    std::string status;
};

struct CriterionResult {
    std::string id;
    std::string status;
    std::string measured;
    std::string threshold;
    bool has_anchor{false};
    double anchor_value{0.0};
    double estimate{0.0};
    double abs_error{0.0};
    double tolerance{0.0};
    std::string method;
};

struct UniqueSectionSummary {
    int64_t cells_layer_a{0};
    int64_t series_layer_a{0};
    int blocks_layer_a{0};
    int slices_layer_b{0};
    int surfaces_layer_b{0};
    int64_t calendar_checks_b{0};
    int calibrations_noiseless{0};
    int calibrations_noisy{0};
    int mc_runs_layer_c{0};

    int64_t lee_class0_series{0};
    int64_t lee_class1_series{0};
    int64_t lee_class2_series{0};
    int64_t neg_grid_series{0};
    int64_t neg_R_series{0};
    int64_t lee_safe_with_butterfly_arb{0};
    int64_t arb_outside_grid_only{0};
    int64_t h2_miss_i{0};
    int64_t h2_miss_ii{0};
    int64_t h2_miss_iii{0};

    int ssvi_gj_sufficient_count{0};
    double ssvi_gj_sufficient_min_g{0.0};
    int ssvi_c1_ge4_count{0};
    int ssvi_c1_ge4_arb_count{0};
    int ssvi_c2_gt4_count{0};
    int ssvi_c2_gt4_arb_count{0};
    int ssvi_c2_gt4_c1_lt4_count{0};
    int ssvi_c2_gt4_c1_lt4_arb_free{0};
    double calendar_min_margin{0.0};

    double calib_h7_slope_min{0.0};
    double calib_h7_slope_max{0.0};
    int calib_constrained_arb{0};
    int calib_unconstrained_arb{0};
    int calib_constrained_degen{0};
    int calib_unconstrained_degen{0};

    double mc_slope_min{0.0};
    double mc_slope_max{0.0};
    double mc_slope_mean{0.0};

    bool fail_cond_a_layer_a_or_detector{false};
    bool fail_cond_b_density_or_pricing{false};
    bool fail_cond_c_gj_calendar_mirror{false};
    bool fail_cond_d_calib_or_mc{false};
    bool main_claim_failed{false};
};

struct RunAudit {
    bool full_mode{true};
    std::string spec_sha256;
    bool parity_match{false};
    std::string parity_hash;
    bool o0_o2_checked{false};
    bool o0_o2_match{false};
    std::string o0_o2_hash;
    bool compare_provided{false};
    bool compare_match{false};
    std::string run1_checksum;
    std::string run2_checksum;
    int vacuous_probes_passed{0};
    uint64_t loop_allocs{0};
    bool alloc_probe_active{false};
    bool archives_ok{false};
    uint64_t max_archive_bytes{0};
    double elapsed_sec{0.0};
    double peak_rss_mb{0.0};
    int tracked_files_count{0};
    int tests_count{0};
    double min_se_a6{0.0};
    int a6_cdf_monotone_failures{0};
};

struct EvalBundle {
    std::vector<AnchorResult> anchors;
    std::vector<HypothesisResult> hypotheses;
    std::vector<CriterionResult> criteria;
    std::vector<VacuousFlag> vacuous_flags;
    UniqueSectionSummary unique;
    int64_t a3_eval_count{0};
    int a6_tests_count{0};
    double a6_min_se{0.0};
    int a6_cdf_monotone_failures{0};
    int a10_pairs_count{0};
    double anchors_elapsed_sec{0.0};
};

// Single unified criterion evaluation function (QNT-11 / QNT-14 / UMM-02).
std::string evaluate_criterion(
    const std::string& id,
    double measured,
    double threshold,
    const std::string& op,
    double se_val,
    double t_stat,
    double cohen_d,
    bool check_vacuous,
    std::vector<VacuousFlag>& flags);

// Run 3 synthetic vacuous probes (se < floor, |t| > 1e3, |d| > 50).
int run_vacuous_detector_probes();

// Fixed deterministic PRNG reference vectors for SplitMix64(seed) and Xoshiro256PP(seed).
void fixed_prng_vectors(uint64_t seed, uint64_t& sm0, uint64_t& sm1, uint64_t& xo0, uint64_t& xo1) noexcept;

// Evaluate all anchors A1..A10, hypotheses H1..H10, unique section, and criteria K01..K14.
EvalBundle build_evaluation(
    const FullRunBundle& bundle,
    uint64_t seed,
    int workers,
    RunAudit& audit);

}  // namespace bojagi
