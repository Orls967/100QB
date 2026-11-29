#include "scenario.hpp"
#include "dep_graph.hpp"
#include "registry.hpp"
#include <algorithm>
#include <cstdio>
#include <thread>

namespace fed {

std::vector<ScenarioParams> build_factorial_jobs(bool small) {
    std::vector<ScenarioParams> jobs;
    if (small) {
        jobs.reserve(256);
    } else {
        jobs.reserve(NUM_SCENARIOS);
    }

    int idx = 0;
    for (int vc = 0; vc < NUM_VULN_CLASSES; ++vc) {
        for (int il = 0; il < NUM_IMPACT_LEVELS; ++il) {
            for (int dp = 0; dp < NUM_DISC_POLICIES; ++dp) {
                for (int pc = 0; pc < NUM_PATCH_CAPS; ++pc) {
                    for (int ir = 0; ir < NUM_INTEROP_REGIMES; ++ir) {
                        for (int lp = 0; lp < NUM_LAG_PROFILES; ++lp) {
                            if (small && (idx % 80 != 0)) {
                                idx++;
                                continue;
                            }
                            ScenarioParams p;
                            p.sc_num = idx;
                            char buf[16];
                            std::snprintf(buf, sizeof(buf), "sc_%05d", idx);
                            p.scenario_id = buf;
                            p.vuln_class = vc;
                            p.impact_level = il;
                            p.disc_policy = dp;
                            p.patch_cap = pc;
                            p.interop_regime = ir;
                            p.lag_profile = lp;
                            // Cycle through all 8 policies deterministically across the grid
                            p.policy_id = (vc + il + dp + pc + ir + lp) % NUM_POLICIES;
                            p.seed = 0x11A000000000ULL + static_cast<uint64_t>(idx) * 10007ULL;
                            jobs.push_back(std::move(p));
                            idx++;
                        }
                    }
                }
            }
        }
    }
    return jobs;
}

std::vector<ScenarioResult> run_factorial(const std::vector<ScenarioParams>& jobs, int workers) {
    const auto& reg = canonical_registry();
    const auto& graph = canonical_dep_graph();
    const size_t n = jobs.size();
    std::vector<ScenarioResult> results(n);
    int w = std::max(1, std::min(workers, static_cast<int>(n)));

    if (w == 1) {
        for (size_t i = 0; i < n; ++i) {
            results[i] = simulate_scenario(jobs[i], reg, graph, nullptr);
        }
        return results;
    }

    std::vector<std::thread> threads;
    threads.reserve(static_cast<size_t>(w));
    for (int tid = 0; tid < w; ++tid) {
        size_t start = (n * static_cast<size_t>(tid)) / static_cast<size_t>(w);
        size_t end = (n * static_cast<size_t>(tid + 1)) / static_cast<size_t>(w);
        threads.emplace_back([&, start, end]() {
            for (size_t i = start; i < end; ++i) {
                results[i] = simulate_scenario(jobs[i], reg, graph, nullptr);
            }
        });
    }
    for (auto& th : threads) th.join();
    return results;
}

std::vector<SentinelDef> build_sentinels_32() {
    std::vector<SentinelDef> out;
    out.reserve(NUM_SENTINELS);
    for (int i = 0; i < NUM_SENTINELS; ++i) {
        SentinelDef s;
        s.idx = i;
        char buf[16];
        std::snprintf(buf, sizeof(buf), "SN%02d", i);
        s.id = buf;
        ScenarioParams p;
        p.sc_num = i;
        p.scenario_id = s.id;
        if (i == 31) {
            // Zero-vulnerability clean control sentinel
            s.label = "ZeroVulnControl";
            p.vuln_class = 0;
            p.impact_level = 0;
            p.disc_policy = 0;
            p.patch_cap = 1;
            p.interop_regime = 2;
            p.lag_profile = 0;
        } else {
            s.label = std::string(vuln_class_specs()[1 + (i % 7)].code) + "_" +
                      lag_profile_names()[i % NUM_LAG_PROFILES];
            p.vuln_class = 1 + (i % 7);
            p.impact_level = (i / 6) % NUM_IMPACT_LEVELS;
            p.disc_policy = (i / 3) % NUM_DISC_POLICIES;
            p.patch_cap = (i / 2) % NUM_PATCH_CAPS;
            p.interop_regime = i % NUM_INTEROP_REGIMES;
            p.lag_profile = (i * 3) % NUM_LAG_PROFILES;
        }
        p.policy_id = 0;
        p.seed = 0x5E471E10000ULL + static_cast<uint64_t>(i) * 7919ULL;
        s.base_params = p;
        out.push_back(std::move(s));
    }
    return out;
}

std::vector<CrnRecord> run_crn_ensemble(
    const std::vector<SentinelDef>& sentinels,
    int reps,
    int workers) {

    const auto& reg = canonical_registry();
    const auto& graph = canonical_dep_graph();
    const size_t n_sent = sentinels.size();
    const size_t total = n_sent * static_cast<size_t>(reps) * NUM_POLICIES;
    std::vector<CrnRecord> out(total);
    int w = std::max(1, std::min(workers, static_cast<int>(n_sent)));

    auto run_range = [&](size_t s_start, size_t s_end) {
        for (size_t si = s_start; si < s_end; ++si) {
            for (int r = 0; r < reps; ++r) {
                uint64_t common_seed = sentinels[si].base_params.seed ^ (static_cast<uint64_t>(r + 1) * 0xBF58476D1CE4E5B9ULL);
                for (int pid = 0; pid < NUM_POLICIES; ++pid) {
                    ScenarioParams p = sentinels[si].base_params;
                    p.policy_id = pid;
                    p.seed = common_seed;
                    ScenarioResult res = simulate_scenario(p, reg, graph, nullptr);
                    size_t idx = (si * static_cast<size_t>(reps) + static_cast<size_t>(r)) * NUM_POLICIES + static_cast<size_t>(pid);
                    out[idx] = {
                        sentinels[si].idx, pid, r,
                        res.e6_prod_exposure_fp,
                        res.downtime_fp,
                        res.cost_fp,
                        res.false_positive_rate_fp
                    };
                }
            }
        }
    };

    if (w == 1) {
        run_range(0, n_sent);
        return out;
    }

    std::vector<std::thread> threads;
    threads.reserve(static_cast<size_t>(w));
    for (int tid = 0; tid < w; ++tid) {
        size_t s_start = (n_sent * static_cast<size_t>(tid)) / static_cast<size_t>(w);
        size_t s_end = (n_sent * static_cast<size_t>(tid + 1)) / static_cast<size_t>(w);
        threads.emplace_back(run_range, s_start, s_end);
    }
    for (auto& th : threads) th.join();
    return out;
}

} // namespace fed
