#pragma once
#include "config.hpp"
#include "io.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace nawasagara {

struct FactorialJob {
    int sc_num;
    int di, vi, mi, ci, hi, ii;
};

struct ScenarioRecord {
    int sc_num;
    int di, vi, mi, ci, hi, ii;
    int64_t total_bio_fp;
    int64_t mass_bal_err_fp;
    int64_t jain_fp;
    int64_t mean_recov_fp;
    int64_t biodiv_fp;
    int64_t cost_fp;
    int64_t mangrove_recruit;
    int64_t seagrass_stab;
    int64_t coral_cover;
    int64_t forest_canopy;
    std::array<int64_t, N_ECOS> eco_final_bio_fp;
};

const std::vector<std::string>& scenario_headers();
std::vector<FactorialJob> build_factorial_jobs(bool small);
std::vector<ScenarioRecord> run_factorial(const std::vector<FactorialJob>& jobs, int workers);
void write_scenario_batch(RunContext& ctx, const std::vector<ScenarioRecord>& recs);

} // namespace nawasagara
