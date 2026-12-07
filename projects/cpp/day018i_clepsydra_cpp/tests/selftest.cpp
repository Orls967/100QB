#include "audit.hpp"
#include "ecosystems.hpp"
#include "model.hpp"
#include "output.hpp"
#include "pairs.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"

#include <atomic>
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <new>

static std::atomic<bool> g_track_alloc{false};
static std::atomic<std::size_t> g_alloc_count{0};

void* operator new(std::size_t sz) {
    if (g_track_alloc.load(std::memory_order_relaxed)) {
        g_alloc_count.fetch_add(1, std::memory_order_relaxed);
    }
    void* p = std::malloc(sz);
    if (!p) throw std::bad_alloc();
    return p;
}

void operator delete(void* p) noexcept {
    std::free(p);
}

void operator delete(void* p, std::size_t) noexcept {
    std::free(p);
}

int main() {
    using namespace clepsydra;

    // 1. PRNG & FNV-1a determinism
    Xoshiro256Pp r1(42);
    Xoshiro256Pp r2(42);
    for (int i = 0; i < 16; ++i) assert(r1.next_u64() == r2.next_u64());
    Fnv1a h;
    h.update_bytes("clepsydra", 9);
    assert(h.state != 0);

    // 2. Registry & 30 ecosystems
    const Registry reg = Registry::build();
    const auto [unused, min_r] = check_registry(reg);
    assert(unused == 0);
    assert(min_r >= 3);
    const auto eco = evaluate_ecosystem_benchmarks();
    assert(verify_ecosystem_distinctness(eco) == NUM_ECOSYSTEMS);

    // 3. Hand fixtures, hole negative control (missing_pairs=1), sensitivity
    assert(verify_hand_fixtures(reg));
    WorkerScratch scratch;
    const auto hole = EvaluateAllPairs(reg.soa, reg, 0, scratch, true, 5, 9);
    assert(hole.observed_pairs == DIRECTED_PAIRS - 1);
    assert(hole.missing_pairs == 1);
    assert(hole.self_pairs == 0);

    // 4. Zero heap allocations in hot-loop (loop_allocs == 0) + 3 ledgers residual == 0 + placebo bitwise equal
    g_alloc_count.store(0, std::memory_order_relaxed);
    g_track_alloc.store(true, std::memory_order_release);
    const auto ctrl_row = run_scenario(0, reg, eco, scratch, nullptr, false);
    const auto plac_row = run_scenario(0, reg, eco, scratch, nullptr, true);
    g_track_alloc.store(false, std::memory_order_release);
    assert(g_alloc_count.load(std::memory_order_relaxed) == 0);

    assert(ctrl_row.water_residual == 0);
    assert(ctrl_row.energy_residual == 0);
    assert(ctrl_row.brine_residual == 0);
    assert(ctrl_row.observed_pairs == DIRECTED_PAIRS);
    assert(ctrl_row.missing_pairs == 0);
    assert(ctrl_row.self_pairs == 0);
    assert(ctrl_row.unmet_demand_unit == plac_row.unmet_demand_unit);
    assert(ctrl_row.desalinated_water_unit == plac_row.desalinated_water_unit);

    // 5. Reference trace valid
    std::vector<TraceEntry> tr;
    tr.reserve(NUM_TIME_STEPS);
    (void)run_scenario(0, reg, eco, scratch, &tr, false);
    assert(verify_reference_trace(tr));

    // 6. Worker parity 1 vs 4 on small grid
    const auto ids = small_grid();
    const auto w1 = run_parallel(ids, 1, reg, eco, false);
    const auto w4 = run_parallel(ids, 4, reg, eco, false);
    assert(hash_scenarios_csv(w1.rows) == hash_scenarios_csv(w4.rows));

    std::cout << "SELFTEST OK: loop_allocs=0 parity=" << hash_scenarios_csv(w1.rows) << "\n";
    return 0;
}
