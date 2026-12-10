#include "grid.hpp"
#include "eig_tridiag.hpp"
#include "rng.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <thread>

namespace utsuroi {

GridRunOutput run_grid_parallel(
    const std::vector<CellSpec>& specs,
    uint64_t base_seed,
    int num_workers,
    int a11_cell_id) {
    auto t0 = std::chrono::steady_clock::now();
    int n_cells = static_cast<int>(specs.size());
    int w = std::max(1, std::min(num_workers, n_cells > 0 ? n_cells : 1));

    GridRunOutput out;
    out.cells.resize(n_cells);

    // Dynamic work-stealing by atomic cell index, but results are stored at cells[idx] (ordered by cell_id!)
    // Since each cell has its own deterministic seed based on cell_id, output is 100% worker-count invariant!
    std::atomic<int> next_idx{0};
    auto worker_fn = [&]() {
        ReplicationWorkspace ws;
        EigWorkspace eig_ws;
        while (true) {
            int idx = next_idx.fetch_add(1, std::memory_order_relaxed);
            if (idx >= n_cells) break;
            bool want_pool = (specs[idx].cell_id == a11_cell_id);
            out.cells[idx] = run_single_cell(specs[idx], base_seed, want_pool, ws, eig_ws);
        }
    };

    if (w == 1) {
        worker_fn();
    } else {
        std::vector<std::thread> threads;
        threads.reserve(w);
        for (int i = 0; i < w; ++i) {
            threads.emplace_back(worker_fn);
        }
        for (auto& th : threads) th.join();
    }

    auto t1 = std::chrono::steady_clock::now();
    out.elapsed_seconds = std::chrono::duration<double>(t1 - t0).count();
    out.grid_checksum_fnv1a = compute_grid_checksum(out.cells);
    return out;
}

uint64_t compute_grid_checksum(const std::vector<CellStats>& cells) {
    uint64_t h = fnv1a64_init();
    for (const auto& c : cells) {
        std::string row;
        row.reserve(192);
        row += std::to_string(c.spec.cell_id) + ",";
        row += fmt_fixed(c.spec.c, 2) + "," + std::to_string(c.spec.N) + "," + std::to_string(c.spec.T) + ",";
        row += fmt_fixed(c.spec.rho, 2) + "," + std::to_string(static_cast<int>(c.spec.structure)) + ",";
        row += std::to_string(static_cast<int>(c.spec.dist)) + "," + std::to_string(c.spec.R) + ",";
        row += fmt_fixed(c.mean_lam1, 6) + "," + fmt_fixed(c.mean_overlap1, 6) + ",";
        row += fmt_fixed(c.det_rate, 6) + "," + fmt_fixed(c.mean_frob_m0, 6) + ",";
        row += fmt_fixed(c.mean_frob_m1, 6) + "," + fmt_fixed(c.mean_frob_m2, 6) + ",";
        row += fmt_fixed(c.mean_frob_m3, 6) + "," + fmt_fixed(c.mean_rr_m0, 6) + ",";
        row += fmt_fixed(c.mean_rr_m1, 6) + "," + fmt_fixed(c.mean_rr_m2, 6) + ",";
        row += fmt_fixed(c.mean_rr_m3, 6) + "\n";
        h = fnv1a64_update_str(h, row);
    }
    return h;
}

}  // namespace utsuroi
