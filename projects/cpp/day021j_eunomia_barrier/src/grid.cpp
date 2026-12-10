#include "grid.hpp"
#include "discrete.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <thread>

namespace eunomia {

namespace {

struct TaskSpec {
    int cell_id = 0;
    BarrierParams params;
    int m = 0;
    double beta_cv = 0.0;
};

uint64_t fnv1a_bytes(uint64_t h, const void* data, size_t len) {
    const auto* p = static_cast<const unsigned char*>(data);
    for (size_t i = 0; i < len; ++i) {
        h ^= static_cast<uint64_t>(p[i]);
        h *= 1099511628211ULL;
    }
    return h;
}

}  // namespace

std::vector<CellResult> run_grid(const GridConfig& cfg) {
    const double S0 = 100.0;
    const double K = 100.0;
    const double r = 0.05;
    const double sigma = 0.20;
    const double T = 1.0;

    struct ContractDef {
        ContractType type;
        double H;
        double beta_cv;
    };
    const std::vector<ContractDef> contracts = {
        {ContractType::DOC, 85.0, 0.85},
        {ContractType::DOC, 90.0, 0.85},
        {ContractType::DOC, 95.0, 0.85},
        {ContractType::DOC, 98.0, 0.85},
        {ContractType::DOC, 99.0, 0.85},
        {ContractType::UOC, 125.0, 0.0},
        {ContractType::UOC, 130.0, 0.0},
        {ContractType::PLB_FAR, 20.0, 0.85},
    };
    const std::vector<int> ms = {8, 16, 32, 64, 128, 256};

    std::vector<TaskSpec> tasks;
    tasks.reserve(contracts.size() * ms.size());
    int cid = 0;
    for (const auto& c : contracts) {
        for (int m : ms) {
            BarrierParams bp{S0, K, r, sigma, T, c.H, c.type};
            tasks.push_back(TaskSpec{cid++, bp, m, c.beta_cv});
        }
    }

    const double beta = compute_bgk_beta();
    const int R = cfg.small_mode ? 8 : cfg.R;
    const int M_pairs = cfg.small_mode ? 256 : cfg.M_pairs;
    const int nx = cfg.small_mode ? 201 : cfg.nx;
    const int num_workers = std::max(1, std::min(cfg.workers, static_cast<int>(tasks.size())));

    std::vector<CellResult> results(tasks.size());

    auto worker_fn = [&](int wid) {
        QuadratureWorkspace ws;
        ws.reserve(nx);
        for (size_t idx = static_cast<size_t>(wid); idx < tasks.size();
             idx += static_cast<size_t>(num_workers)) {
            const TaskSpec& t = tasks[idx];
            CellResult cr;
            cr.cell_id = t.cell_id;
            cr.contract = contract_name(t.params.type, t.params.H);
            cr.type = t.params.type;
            cr.H = t.params.H;
            cr.m = t.m;
            cr.cont_price = barrier_continuous(t.params);
            cr.bgk_price = barrier_bgk(t.params, t.m, beta, 0);
            const int wrong_sign = (t.params.type == ContractType::UOC) ? -1 : +1;
            cr.bgk_wrong_sign_price = barrier_bgk(t.params, t.m, beta, wrong_sign);
            cr.disc_quad_price = discrete_quadrature(t.params, t.m, nx, ws);

            const MCResult mc = discrete_mc_replicated(t.params, t.m, R, M_pairs, cfg.seed,
                                                       static_cast<uint64_t>(t.cell_id),
                                                       t.beta_cv);
            cr.mc_mean = mc.mean;
            cr.mc_se = mc.se;
            cr.mc_std = mc.std_dev;
            cr.rep_means = mc.rep_means;

            cr.abs_err_cont = std::abs(cr.cont_price - cr.disc_quad_price);
            cr.abs_err_bgk = std::abs(cr.bgk_price - cr.disc_quad_price);
            cr.rel_err_bgk = (cr.disc_quad_price > 1e-12)
                                 ? (cr.abs_err_bgk / cr.disc_quad_price)
                                 : 0.0;

            results[idx] = std::move(cr);
        }
    };

    if (num_workers == 1) {
        worker_fn(0);
    } else {
        std::vector<std::thread> threads;
        threads.reserve(static_cast<size_t>(num_workers));
        for (int w = 0; w < num_workers; ++w) {
            threads.emplace_back(worker_fn, w);
        }
        for (auto& th : threads) {
            th.join();
        }
    }

    return results;
}

uint64_t compute_grid_checksum(const std::vector<CellResult>& cells) {
    uint64_t h = 14695981039346656037ULL;
    char buf[512];
    for (const auto& c : cells) {
        const int n = std::snprintf(
            buf, sizeof(buf),
            "%d|%s|%.6f|%d|%.12e|%.12e|%.12e|%.12e|%.12e|%.12e\n",
            c.cell_id, c.contract.c_str(), c.H, c.m, c.cont_price, c.bgk_price,
            c.disc_quad_price, c.mc_mean, c.mc_se, c.abs_err_bgk);
        if (n > 0) {
            h = fnv1a_bytes(h, buf, static_cast<size_t>(n));
        }
    }
    return h;
}

}  // namespace eunomia
