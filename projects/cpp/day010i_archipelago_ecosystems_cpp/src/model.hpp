#pragma once
#include "config.hpp"
#include "stats.hpp"
#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace nawasagara {

struct SimParams {
    int dist_idx = 0;
    int env_idx = 0;
    int strat_idx = 0;
    int conn_idx = 2;
    int harv_idx = 1;
    int init_idx = 0;
    int64_t dist_mult_fp = FP_SCALE;
    int64_t env_shift_fp = 0;
    int64_t inflow_mult_fp = FP_SCALE;
    bool record_trace = false;
};

inline SimParams default_sim_params(int di, int vi, int mi, int ci, int hi, int ii) {
    return SimParams{di, vi, mi, ci, hi, ii, FP_SCALE, 0, FP_SCALE, false};
}

struct Trace10i {
    std::array<std::vector<int64_t>, N_ECOS> eco_biomass_fp;
    std::array<std::vector<int64_t>, N_ECOS> eco_nutrient_fp;
    std::array<std::vector<int64_t>, N_ECOS> eco_detritus_fp;
    std::vector<int64_t> total_bio_fp;
};

struct EcoMetrics {
    int64_t final_biomass_fp = 0;
    int64_t min_biomass_fp = 0;
    int64_t habitat_cover_fp = 0;
    int64_t recovery_steps = 0;
    int64_t primary_metric_fp = 0;
    int64_t second_metric_fp = 0;
    int64_t third_metric_fp = 0;
};

struct SimResult {
    int64_t total_init_mass_fp = 0;
    int64_t total_final_mass_fp = 0;
    int64_t total_inflow_fp = 0;
    int64_t total_outflow_fp = 0;
    int64_t total_harvested_fp = 0;
    int64_t mass_balance_err_fp = 0;
    int64_t total_biomass_fp = 0;
    int64_t biodiv_index_fp = 0;
    int64_t eco_equity_jain_fp = 0;
    int64_t eco_gini_fp = 0;
    int64_t mean_recovery_step = 0;
    int role_violations = 0;
    int negative_states = 0;
    std::array<EcoMetrics, N_ECOS> eco{};
    std::array<int64_t, N_ROLES> role_contrib_fp{};
    std::unique_ptr<Trace10i> trace;
};

bool allowed_interaction(int src_role, int dst_role);
SimResult run_ecosystem_sim(const SimParams& p);

} // namespace nawasagara
