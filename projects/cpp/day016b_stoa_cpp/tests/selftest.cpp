#include "audit.hpp"
#include "model.hpp"
#include "pairs.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

namespace {
std::atomic<bool> g_track_allocs{false};
std::atomic<int64_t> g_alloc_count{0};
} // namespace

void* operator new(std::size_t sz) {
    if (g_track_allocs.load(std::memory_order_relaxed)) {
        g_alloc_count.fetch_add(1, std::memory_order_relaxed);
    }
    void* p = std::malloc(sz == 0 ? 1 : sz);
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
    using namespace stoa;

    // 1. PRNG determinism
    {
        Xoshiro256pp a(0x12345678ULL);
        Xoshiro256pp b(0x12345678ULL);
        for (int i = 0; i < 100; ++i) {
            assert(a.next_u64() == b.next_u64());
        }
    }

    // 2. Registry audit (1020 entities, 330 roles >= 3x, 30 ecosystems x 34)
    Registry reg;
    reg.build();
    RegistryAudit ra = reg.audit();
    assert(ra.ok);
    assert(ra.total_entities == 1020);
    assert(ra.total_roles == 330);
    assert(ra.total_ecosystems == 30);
    assert(ra.unused_roles == 0);
    assert(ra.min_role_count >= 3);
    assert(ra.duplicate_jobdesks == 0);

    // 3. All-pairs bitmap + hole negative control + pair sensitivity + self_pairs == 0
    PairNetwork net;
    net.init_from_registry(reg);
    PairScratch scratch;
    ScenarioParams sp;
    sp.scenario_id = 42;
    sp.policy = 0;
    sp.crn_seed = 0x570A20261205ULL;

    AllPairsResult full_p = eval_all_pairs(net, scratch, sp, 1.0, -1, -1, 0);
    assert(full_p.observed_pairs == DIRECTED_PAIRS);
    assert(full_p.missing_pairs == 0);
    assert(full_p.self_pairs == 0);

    // Hole negative control: drop (5, 17) -> missing_pairs == 1
    AllPairsResult hole_p = eval_all_pairs(net, scratch, sp, 1.0, 5, 17, 0);
    assert(hole_p.missing_pairs == 1);

    // Pair sensitivity: toggle edge (0, 1) -> pair_hash changes
    AllPairsResult sens_p = eval_all_pairs(net, scratch, sp, 1.0, -1, -1, 1);
    assert(sens_p.pair_hash != full_p.pair_hash);

    // 4. Hand-calculated fixtures & independent ledger
    HandFixtureResult hfr = run_hand_fixtures();
    assert(hfr.all_ok);

    // 5. Zero heap allocations in hot loop (loop_allocs == 0)
    ScenarioScratch sc_scratch;
    // Warm up once, then track allocations during simulate_scenario
    (void)simulate_scenario(reg, net, sc_scratch, sp, false);
    g_alloc_count.store(0, std::memory_order_relaxed);
    g_track_allocs.store(true, std::memory_order_relaxed);
    ScenarioMetrics m_ctrl = simulate_scenario(reg, net, sc_scratch, sp, false);
    g_track_allocs.store(false, std::memory_order_relaxed);
    int64_t loop_allocs = g_alloc_count.load(std::memory_order_relaxed);
    assert(loop_allocs == 0);
    assert(m_ctrl.ledger.residual() == 0);

    // 6. SIM-13: Placebo vs Control bit-for-bit identical on zero-label path
    ScenarioParams sp_plac = sp;
    sp_plac.policy = 5;
    ScenarioMetrics m_plac = simulate_scenario(reg, net, sc_scratch, sp_plac, true);
    assert(std::memcmp(&m_ctrl.ledger, &m_plac.ledger, sizeof(Ledger)) == 0);
    assert(m_ctrl.filled_ratio == m_plac.filled_ratio);
    assert(m_ctrl.damage_loss_ratio == m_plac.damage_loss_ratio);
    assert(m_ctrl.phantom_hold_ratio == m_plac.phantom_hold_ratio);
    assert(m_ctrl.pair_hash == m_plac.pair_hash);

    // 7. Worker parity 1 vs 4
    auto grid = build_factorial_grid(72);
    RunSummary r1 = run_scenarios_parallel(reg, net, grid, 1);
    RunSummary r4 = run_scenarios_parallel(reg, net, grid, 4);
    assert(r1.rows.size() == r4.rows.size());
    for (size_t i = 0; i < r1.rows.size(); ++i) {
        assert(r1.rows[i].pair_hash == r4.rows[i].pair_hash);
        assert(r1.rows[i].filled_ratio == r4.rows[i].filled_ratio);
        assert(r1.rows[i].ledger.residual() == 0);
    }

    std::printf("selftest: ALL CHECKS PASSED (loop_allocs=%lld, self_pairs=%lld, hole_missing=%lld)\n",
                static_cast<long long>(loop_allocs),
                static_cast<long long>(full_p.self_pairs),
                static_cast<long long>(hole_p.missing_pairs));
    return 0;
}
