#include "audit.hpp"
#include "model.hpp"
#include "pairs.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <new>

namespace {
std::atomic<bool> g_track_alloc{false};
std::atomic<int64_t> g_alloc_count{0};
} // namespace

void* operator new(std::size_t sz) {
    if (g_track_alloc.load(std::memory_order_relaxed)) {
        g_alloc_count.fetch_add(1, std::memory_order_relaxed);
    }
    void* p = std::malloc(sz == 0 ? 1 : sz);
    if (!p) throw std::bad_alloc();
    return p;
}

void* operator new[](std::size_t sz) {
    if (g_track_alloc.load(std::memory_order_relaxed)) {
        g_alloc_count.fetch_add(1, std::memory_order_relaxed);
    }
    void* p = std::malloc(sz == 0 ? 1 : sz);
    if (!p) throw std::bad_alloc();
    return p;
}

void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

int main() {
    // 1. PRNG determinism (SplitMix64 -> xoshiro256++)
    taxis::Xoshiro256PP a(999111ULL), b(999111ULL);
    for (int i = 0; i < 64; ++i) {
        if (a.next() != b.next()) {
            std::fprintf(stderr, "PRNG mismatch at %d\n", i);
            return 1;
        }
    }

    // 2. Registry & role coverage (>=3x)
    const taxis::Registry reg = taxis::build_registry();
    for (int r = 0; r < taxis::kNumRoles; ++r) {
        if (reg.role_counts[r] < 3) {
            std::fprintf(stderr, "Role %d count %d < 3\n", r, reg.role_counts[r]);
            return 1;
        }
    }

    // 3. Hand fixtures
    if (!taxis::run_hand_fixtures()) {
        std::fprintf(stderr, "Hand fixtures failed\n");
        return 1;
    }

    // 4. All-pairs bitmap, hole negative control, sensitivity, and 0 hot-loop allocs
    taxis::PairWorkspace ws;
    const taxis::PolicyConfig p0 = taxis::config_for_policy(0);
    g_alloc_count.store(0, std::memory_order_relaxed);
    g_track_alloc.store(true, std::memory_order_release);
    const taxis::PairAuditResult full = taxis::evaluate_all_pairs(ws, reg, 7, p0, 0, -1);
    g_track_alloc.store(false, std::memory_order_release);
    if (g_alloc_count.load() != 0) {
        std::fprintf(stderr, "Hot-loop allocs != 0: %lld\n", static_cast<long long>(g_alloc_count.load()));
        return 1;
    }
    if (full.observed_pairs != taxis::kDirectedPairs || full.missing_pairs != 0 || full.self_pairs != 0) {
        std::fprintf(stderr, "All-pairs audit failed\n");
        return 1;
    }
    const taxis::PairAuditResult hole = taxis::evaluate_all_pairs(ws, reg, 7, p0, 0, 17);
    if (hole.missing_pairs != 1 || hole.observed_pairs != taxis::kDirectedPairs - 1 || hole.self_pairs != 0) {
        std::fprintf(stderr, "Hole negative control failed\n");
        return 1;
    }
    taxis::Registry reg_mod = reg;
    reg_mod.entities.reliability[1] *= 0.5;
    const taxis::PairAuditResult sens = taxis::evaluate_all_pairs(ws, reg_mod, 7, p0, 0, -1);
    if (std::abs(full.score_sum - sens.score_sum) <= 1e-6) {
        std::fprintf(stderr, "Pair sensitivity failed\n");
        return 1;
    }

    // 5. Ledgers residual=0 & placebo bit-exact on zero-label path
    taxis::ScenarioSpec sp;
    sp.id = 12; sp.disruption = 1; sp.demand_regime = 2; sp.delay_regime = 2;
    sp.cap_level = 1; sp.rule = 0; sp.policy = 0; sp.seed = 777ULL;
    const taxis::ScenarioResult r_ctrl = taxis::run_scenario(reg, sp, ws, nullptr, false, false);
    if (r_ctrl.load_ledger_residual != 0 || r_ctrl.trainset_ledger_residual != 0 || r_ctrl.delay_ledger_residual != 0) {
        std::fprintf(stderr, "Non-zero ledger residual\n");
        return 1;
    }
    taxis::PolicyConfig plac = taxis::config_for_policy(0);
    plac.is_placebo = true;
    const taxis::ScenarioResult r_plac = taxis::run_scenario(reg, sp, ws, &plac, false, false);
    if (r_ctrl.carried_load_unit != r_plac.carried_load_unit ||
        r_ctrl.propagated_delay_tick_unit != r_plac.propagated_delay_tick_unit ||
        r_ctrl.pair_score_sum != r_plac.pair_score_sum) {
        std::fprintf(stderr, "Placebo not bit-exact on zero-label path\n");
        return 1;
    }

    // 6. Worker parity 1 vs 4
    auto small_grid = taxis::build_small_grid();
    small_grid.resize(36);
    const auto res1 = taxis::run_grid(reg, small_grid, 1, false);
    const auto res4 = taxis::run_grid(reg, small_grid, 4, false);
    for (size_t i = 0; i < small_grid.size(); ++i) {
        if (res1[i].carried_load_unit != res4[i].carried_load_unit ||
            res1[i].propagated_delay_tick_unit != res4[i].propagated_delay_tick_unit) {
            std::fprintf(stderr, "Worker parity mismatch at %zu\n", i);
            return 1;
        }
    }

    std::printf("selftest OK: allocs=0, ledgers=0, all_pairs=1039380, hole=1, placebo=exact, parity=OK\n");
    return 0;
}
