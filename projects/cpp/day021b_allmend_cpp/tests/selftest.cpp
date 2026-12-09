#include "audit.hpp"
#include "forage.hpp"
#include "model.hpp"
#include "output.hpp"
#include "pairs.hpp"
#include "pasture.hpp"
#include "patrol.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "rotation.hpp"
#include "scenarios.hpp"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <new>

using namespace allmend;

static std::atomic<bool> g_track_alloc{false};
static std::atomic<int> g_alloc_count{0};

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
    // 1. PRNG determinism
    Xoshiro256pp g1(12345ULL), g2(12345ULL);
    for (int i = 0; i < 16; ++i) {
        assert(g1.next_u64() == g2.next_u64());
    }

    // 2. Registry & 30 ecosystems distinctness
    Registry reg = build_registry();
    int unused = 0, min_role = 0;
    assert(verify_registry(reg, unused, min_role));
    assert(unused == 0 && min_role >= 3);
    assert(check_ecosystem_distinctness(reg) == 30);
    assert(verify_all_ecosystem_fixtures(reg) == 30);

    // 3. Hand-calculated fixtures for pasture, rotation, patrol, and ledgers
    PastureState ps{};
    for (int c = 0; c < NUM_CLUSTERS; ++c) ps.cluster_biomass[c] = 540.0;
    auto pat = EnforceBordersAndPatrol({10, 0, 1, 0, false, true, 15, 2}, ps);
    assert(pat.opened_slots > 0);
    RotationQueueState rq{28, 22, 0, 0};
    auto rot = RotateHerdsAndWater({10, 0, 1, 1, 0, 0, false, 12, 1.0, true, 30}, rq, ps);
    assert(50 + rot.scheduled_herds == rot.admitted_herds + rot.trespass_herds + rq.small_pending + rq.large_pending);
    auto pas = GrowAndGrazePasture({10, 0, 1, 1, 1, 0, false, 5400, 9000, rot.admitted_herds, rot.trespass_herds, 0.0, 0.5}, ps);
    assert(5400 + pas.regrown_forage == pas.grazed_forage + pas.trampled_lost_forage + pas.new_forage_stock);

    // 4. All-pairs bitmap, hole negative control, sensitivity, and loop_allocs == 0
    WorkerScratch ws;
    g_alloc_count.store(0);
    g_track_alloc.store(true);
    auto pa_full = EvaluateAllPairs(reg, ws, 0, 0.5, -1, -1);
    g_track_alloc.store(false);
    assert(g_alloc_count.load() == 0);
    assert(pa_full.observed_pairs == DIRECTED_PAIRS && pa_full.missing_pairs == 0 && pa_full.self_pairs == 0);

    auto pa_hole = EvaluateAllPairs(reg, ws, 0, 0.5, 5, 12);
    assert(pa_hole.missing_pairs == 1 && pa_hole.observed_pairs == DIRECTED_PAIRS - 1);

    Registry reg_pert = build_registry();
    reg_pert.ent_forage_cap[3] += 15.0;
    auto pa_pert = EvaluateAllPairs(reg_pert, ws, 0, 0.5, -1, -1);
    assert(pa_pert.coupling_score != pa_full.coupling_score);

    // 5. Worker parity (1 vs 4) and independent ledgers
    auto sm = small_grid();
    sm.resize(18);
    auto r1 = run_parallel(reg, sm, 1);
    auto r4 = run_parallel(reg, sm, 4);
    assert(hash_scenarios_csv(r1) == hash_scenarios_csv(r4));
    for (const auto& r : r1) {
        assert(r.forage_ledger_ok && r.herd_ledger_ok && r.slot_ledger_ok);
    }

    // 6. Placebo vs Control bit-for-bit identical on zero-label path
    auto sc_ctrl = decode_scenario(0);
    auto sc_plac = sc_ctrl;
    sc_plac.policy = 4;
    sc_plac.is_placebo = true;
    auto out_c = run_scenario(reg, ws, sc_ctrl);
    auto out_p = run_scenario(reg, ws, sc_plac);
    assert(out_c.grazed_forage_unit == out_p.grazed_forage_unit);
    assert(out_c.trampled_lost_forage_unit == out_p.trampled_lost_forage_unit);
    assert(out_c.admitted_herd_unit == out_p.admitted_herd_unit);

    std::printf("selftest: ALL CHECKS PASSED (loop_allocs=%d)\n", g_alloc_count.load());
    return 0;
}
