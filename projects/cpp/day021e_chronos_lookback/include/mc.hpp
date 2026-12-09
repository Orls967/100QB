#ifndef CHRONOS_MC_HPP
#define CHRONOS_MC_HPP

#include "lookback.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace chronos {

enum class MethodType {
    Discrete = 0,
    Bridge   = 1
};

inline const char* method_name(MethodType mt) {
    return (mt == MethodType::Discrete) ? "discrete" : "bridge";
}

struct CellSpec {
    int id = 0;
    ContractType contract = ContractType::FloatCall;
    int m = 8;
    MethodType method = MethodType::Discrete;
    OptionParams params{};
    int N = 16384;
    int R = 32;
    std::string group; // "main_m", "param_sweep", "r_zero"
};

struct CellResult {
    CellSpec spec{};
    double anchor_cont = 0.0;
    double mean = 0.0;
    double sd = 0.0;
    double variance = 0.0;
    double se = 0.0;
    double bias = 0.0;
    double z_score = 0.0;
    double cohen_d = 0.0;
    double bgk_approx_disc = 0.0;
    double bgk_corrected = 0.0;
};

struct PlaceboResult {
    double mean_a = 0.0;
    double mean_b = 0.0;
    double diff = 0.0;
    double se_diff = 0.0;
    double z_score = 0.0;
    double cohen_d = 0.0;
    double anchor = 0.0;
    double max_abs_path_diff = 0.0;
};

// Executes a single grid cell deterministically. Zero heap allocations in the N*m path hot-loop.
CellResult run_cell(const CellSpec& spec, std::uint64_t base_seed);

// Negative control 1: European call (S_T - K)+ on identical Brownian skeleton (discrete vs bridge).
PlaceboResult run_european_placebo(const OptionParams& p, int m, int N, int R, std::uint64_t seed);

// Negative control 2: Driftless standard Brownian motion reflection symmetry E[M_W] - E[-m_W] = 0.
PlaceboResult run_reflection_placebo(double T, int m, int N, int R, std::uint64_t seed);

} // namespace chronos

#endif
