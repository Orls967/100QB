#include "scenario.hpp"
#include "model.hpp"
#include "rng.hpp"
#include "stats.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <thread>

namespace fs = std::filesystem;

namespace nawasagara {

const std::vector<std::string>& scenario_headers() {
    static const std::vector<std::string> hdrs{
        "scenario_id", "dist_id", "env_id", "strat_id", "conn_id", "harv_id", "init_id",
        "total_biomass", "mass_bal_err", "eco_jain", "mean_recovery_steps", "biodiv_index", "cost_units",
        "mangrove_recruit_rate", "seagrass_cover_stab", "coral_live_cover", "forest_canopy_bio",
    };
    return hdrs;
}

std::vector<FactorialJob> build_factorial_jobs(bool small) {
    std::vector<int> d_ids{0, 1, 2, 3, 4, 5, 6, 7};
    std::vector<int> v_ids{0, 1, 2, 3};
    std::vector<int> m_ids{0, 1, 2, 3, 4};
    std::vector<int> c_ids{0, 1, 2, 3};
    std::vector<int> h_ids{0, 1, 2};
    std::vector<int> i_ids{0, 1, 2, 3, 4, 5, 6, 7};
    if (small) {
        d_ids = {0, 2, 5, 7};
        v_ids = {0, 2};
        c_ids = {0, 2};
        h_ids = {0, 2};
        i_ids = {0, 6};
    }
    std::vector<FactorialJob> jobs;
    jobs.reserve(d_ids.size() * v_ids.size() * m_ids.size() * c_ids.size() * h_ids.size() * i_ids.size());
    int sc = 1;
    for (int di : d_ids) {
        for (int vi : v_ids) {
            for (int mi : m_ids) {
                for (int ci : c_ids) {
                    for (int hi : h_ids) {
                        for (int ii : i_ids) {
                            jobs.push_back(FactorialJob{sc++, di, vi, mi, ci, hi, ii});
                        }
                    }
                }
            }
        }
    }
    return jobs;
}

std::vector<ScenarioRecord> run_factorial(const std::vector<FactorialJob>& jobs, int workers) {
    const auto& strats = strategies();
    return parallel_map(jobs, workers, [&](const FactorialJob& j) {
        SimResult res = run_ecosystem_sim(default_sim_params(j.di, j.vi, j.mi, j.ci, j.hi, j.ii));
        return ScenarioRecord{
            j.sc_num, j.di, j.vi, j.mi, j.ci, j.hi, j.ii,
            res.total_biomass_fp, res.mass_balance_err_fp, res.eco_equity_jain_fp,
            res.mean_recovery_step, res.biodiv_index_fp, strats[static_cast<size_t>(j.mi)].cost_units_fp,
            res.eco[ECO_MANGROVE].primary_metric_fp, res.eco[ECO_SEAGRASS].primary_metric_fp,
            res.eco[ECO_CORAL].primary_metric_fp, res.eco[ECO_FOREST].primary_metric_fp,
            {res.eco[0].final_biomass_fp, res.eco[1].final_biomass_fp, res.eco[2].final_biomass_fp, res.eco[3].final_biomass_fp},
        };
    });
}

void write_scenario_batch(RunContext& ctx, const std::vector<ScenarioRecord>& recs) {
    fs::create_directories(ctx.out_path("scenarios"));
    std::string hdr;
    const auto& hdrs = scenario_headers();
    for (size_t i = 0; i < hdrs.size(); ++i) {
        if (i > 0) hdr.push_back(',');
        hdr += hdrs[i];
    }
    hdr.push_back('\n');

    const auto& dists = disturbances();
    const auto& envs = env_regimes();
    const auto& strats = strategies();
    const auto& conns = connectivities();
    const auto& harvs = harvests();
    const auto& inits = init_regimes();

    struct Meta {
        std::string rel;
        size_t bytes = 0;
        uint64_t hash = 0;
    };
    std::vector<Meta> metas(recs.size());
    int w = ctx.workers < 1 ? 1 : ctx.workers;
    if (!recs.empty() && static_cast<size_t>(w) > recs.size()) w = static_cast<int>(recs.size());

    if (!recs.empty()) {
        std::vector<std::thread> threads;
        threads.reserve(static_cast<size_t>(w));
        for (int tid = 0; tid < w; ++tid) {
            size_t s = static_cast<size_t>(tid) * recs.size() / static_cast<size_t>(w);
            size_t e = static_cast<size_t>(tid + 1) * recs.size() / static_cast<size_t>(w);
            threads.emplace_back([&, s, e]() {
                std::string body;
                body.reserve(512);
                char buf[32];
                for (size_t i = s; i < e; ++i) {
                    const auto& r = recs[i];
                    body.clear();
                    body += hdr;
                    std::snprintf(buf, sizeof(buf), "SC_%05d,", r.sc_num);
                    body += buf;
                    body += dists[static_cast<size_t>(r.di)].code + ",";
                    body += envs[static_cast<size_t>(r.vi)].code + ",";
                    body += strats[static_cast<size_t>(r.mi)].code + ",";
                    body += conns[static_cast<size_t>(r.ci)].code + ",";
                    body += harvs[static_cast<size_t>(r.hi)].code + ",";
                    body += inits[static_cast<size_t>(r.ii)].code + ",";
                    body += fmt_fp4(r.total_bio_fp) + ",";
                    body += fmt_fp4(r.mass_bal_err_fp) + ",";
                    body += fmt_fp4(r.jain_fp) + ",";
                    body += fmt_fp4(r.mean_recov_fp) + ",";
                    body += fmt_fp4(r.biodiv_fp) + ",";
                    body += fmt_fp4(r.cost_fp) + ",";
                    body += fmt_fp4(r.mangrove_recruit) + ",";
                    body += fmt_fp4(r.seagrass_stab) + ",";
                    body += fmt_fp4(r.coral_cover) + ",";
                    body += fmt_fp4(r.forest_canopy) + "\n";

                    char rel_buf[64];
                    std::snprintf(rel_buf, sizeof(rel_buf), "scenarios/sc_%05d.csv", r.sc_num);
                    std::ofstream ofs(ctx.out_path(rel_buf), std::ios::binary);
                    ofs.write(body.data(), static_cast<std::streamsize>(body.size()));
                    uint64_t h = fnv1a_str(body.data(), body.size(), FNV_OFFSET);
                    metas[i] = Meta{rel_buf, body.size(), h};
                }
            });
        }
        for (auto& th : threads) th.join();
    }

    for (const auto& m : metas) {
        ctx.record_file("S44", m.rel, m.bytes, m.hash, true, "scenario_csv");
    }

    std::string master;
    master.reserve(recs.size() * 160 + 256);
    master += hdr;
    char sc_buf[32];
    for (const auto& r : recs) {
        std::snprintf(sc_buf, sizeof(sc_buf), "SC_%05d,", r.sc_num);
        master += sc_buf;
        master += dists[static_cast<size_t>(r.di)].code + ",";
        master += envs[static_cast<size_t>(r.vi)].code + ",";
        master += strats[static_cast<size_t>(r.mi)].code + ",";
        master += conns[static_cast<size_t>(r.ci)].code + ",";
        master += harvs[static_cast<size_t>(r.hi)].code + ",";
        master += inits[static_cast<size_t>(r.ii)].code + ",";
        master += fmt_fp4(r.total_bio_fp) + ",";
        master += fmt_fp4(r.mass_bal_err_fp) + ",";
        master += fmt_fp4(r.jain_fp) + ",";
        master += fmt_fp4(r.mean_recov_fp) + ",";
        master += fmt_fp4(r.biodiv_fp) + ",";
        master += fmt_fp4(r.cost_fp) + ",";
        master += fmt_fp4(r.mangrove_recruit) + ",";
        master += fmt_fp4(r.seagrass_stab) + ",";
        master += fmt_fp4(r.coral_cover) + ",";
        master += fmt_fp4(r.forest_canopy) + "\n";
    }
    ctx.write_raw_file("S48", "large_s48_all_15360.csv", master, true, "large_master_csv");
}

} // namespace nawasagara
