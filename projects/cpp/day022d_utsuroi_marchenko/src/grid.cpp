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

    // Dispatch cells sorted by descending estimated work (T*N^2*R) to eliminate tail stragglers;
    // results are written at out.cells[idx] (ordered by cell_id), so output is 100% worker-count invariant.
    std::vector<int> order(n_cells);
    for (int i = 0; i < n_cells; ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        int64_t wa = static_cast<int64_t>(specs[a].T) * specs[a].N * specs[a].N * specs[a].R;
        int64_t wb = static_cast<int64_t>(specs[b].T) * specs[b].N * specs[b].N * specs[b].R;
        return wa > wb;
    });

    std::atomic<int> next_pos{0};
    auto worker_fn = [&]() {
        ReplicationWorkspace ws;
        EigWorkspace eig_ws;
        while (true) {
            int pos = next_pos.fetch_add(1, std::memory_order_relaxed);
            if (pos >= n_cells) break;
            int idx = order[pos];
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
