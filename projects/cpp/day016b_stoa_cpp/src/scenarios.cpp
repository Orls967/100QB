#include "scenarios.hpp"
#include "rng.hpp"
#include <algorithm>
#include <chrono>
#include <thread>

namespace stoa {

std::vector<ScenarioParams> build_factorial_grid(int32_t limit) {
    std::vector<ScenarioParams> grid;
    grid.reserve(static_cast<size_t>(std::min(limit, NUM_SCENARIOS)));

    int32_t sid = 0;
    for (int32_t d = 0; d < NUM_DISTURBANCES; ++d) {
        for (int32_t z = 0; z < NUM_DEMAND_REGIMES; ++z) {
            for (int32_t w = 0; w < NUM_WEAR_REGIMES; ++w) {
                for (int32_t c = 0; c < NUM_CAP_LEVELS; ++c) {
                    for (int32_t r = 0; r < NUM_QUEUE_RULES; ++r) {
                        // Common Random Numbers (CRN): same base seed across all 9 policies for a given (d,z,w,c,r)
                        int32_t block_id = sid / NUM_POLICIES;
                        uint64_t crn_seed = 0x570A20261205ULL ^
                                            (static_cast<uint64_t>(block_id) * 0x9e3779b97f4a7c15ULL);
                        for (int32_t p = 0; p < NUM_POLICIES; ++p) {
                            if (sid >= limit) {
                                return grid;
                            }
                            ScenarioParams sp;
                            sp.scenario_id = sid;
                            sp.disturbance = d;
                            sp.demand_regime = z;
                            sp.wear_regime = w;
                            sp.capacity_level = c;
                            sp.queue_rule = r;
                            sp.policy = p;
                            sp.crn_seed = crn_seed;
                            grid.push_back(sp);
                            ++sid;
                        }
                    }
                }
            }
        }
    }
    return grid;
}

RunSummary run_scenarios_parallel(
    const Registry& reg,
    const PairNetwork& net,
    const std::vector<ScenarioParams>& grid,
    int32_t num_workers) {

    const int32_t nw = std::clamp(num_workers, 1, 16);
    const size_t total = grid.size();

    RunSummary summary;
    summary.rows.resize(total);

    auto t0 = std::chrono::steady_clock::now();

    std::vector<std::thread> threads;
    threads.reserve(static_cast<size_t>(nw));

    for (int32_t w = 0; w < nw; ++w) {
        size_t begin = (total * static_cast<size_t>(w)) / static_cast<size_t>(nw);
        size_t end = (total * static_cast<size_t>(w + 1)) / static_cast<size_t>(nw);
        threads.emplace_back([&, begin, end]() {
            ScenarioScratch scratch;
            for (size_t idx = begin; idx < end; ++idx) {
                summary.rows[idx] = simulate_scenario(reg, net, scratch, grid[idx], false);
            }
        });
    }

    for (auto& th : threads) {
        th.join();
    }

    auto t1 = std::chrono::steady_clock::now();
    summary.elapsed_sec = std::chrono::duration<double>(t1 - t0).count();

    for (const auto& m : summary.rows) {
        summary.total_observed_pairs += m.observed_pairs;
        summary.total_missing_pairs += m.missing_pairs;
        summary.total_self_pairs += m.self_pairs;
        if (m.observed_pairs != DIRECTED_PAIRS || m.missing_pairs != 0 || m.self_pairs != 0) {
            ++summary.pair_failures;
        }
        if (m.ledger.residual() != 0) {
            ++summary.ledger_failures;
        }
    }

    return summary;
}

} // namespace stoa
