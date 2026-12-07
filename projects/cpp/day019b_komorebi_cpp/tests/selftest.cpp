#include "audit.hpp"
#include "model.hpp"
#include "pairs.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"

#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <new>

namespace {
std::atomic<bool> g_track_allocs{false};
std::atomic<uint64_t> g_alloc_count{0};
}  // namespace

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
    using namespace komorebi;

    // 1. PRNG & Hash deterministik
    Xoshiro256Pp r1(42), r2(42);
    assert(r1.NextU64() == r2.NextU64());
    assert(Fnv1a64("komorebi_s31", 12) == Fnv1a64("komorebi_s31", 12));

    // 2. Registry: 1.020 entitas, 330 peran, min >= 3
    const Registry reg = Registry::Build();
    assert(reg.entities.size() == kNumEntities);
    assert(reg.roles.size() == kNumRoles);
    assert(reg.MinRoleCoverage() >= 3);

    // 3. Fixture hitung tangan & 3 neraca residu nol
    assert(VerifyHandFixtures());

    // 4. All-pairs audit + loop_allocs == 0 + hole (missing_pairs=1) + sensitivitas
    PairScratch scratch = PairScratch::FromRegistry(reg);
    g_alloc_count.store(0, std::memory_order_relaxed);
    g_track_allocs.store(true, std::memory_order_release);
    const PairAuditResult ok_pa = EvaluateAllPairs(scratch, 0, 1.0, false);
    g_track_allocs.store(false, std::memory_order_release);
    assert(g_alloc_count.load(std::memory_order_relaxed) == 0);

    assert(ok_pa.expected_pairs == kExpectedPairs);
    assert(ok_pa.observed_pairs == kExpectedPairs);
    assert(ok_pa.missing_pairs == 0);
    assert(ok_pa.self_pairs == 0);

    const PairAuditResult hole_pa = EvaluateAllPairs(scratch, 0, 1.0, true);
    assert(hole_pa.missing_pairs == 1);
    assert(hole_pa.self_pairs == 0);

    scratch.cap[0] += 5.0;
    const PairAuditResult sens_pa = EvaluateAllPairs(scratch, 0, 1.0, false);
    assert(ok_pa.pair_hash != sens_pa.pair_hash);

    // 5. Plasebo bit-identik dengan kontrol pada jalur label-nol + finite + residu nol
    const ScenarioParams p_ctrl = ScenarioParams::FromId(0);
    const ScenarioParams p_plac = ScenarioParams::FromId(8);
    PairScratch s_p = PairScratch::FromRegistry(reg);
    const ScenarioResult res_ctrl = RunScenarioCore(p_ctrl, s_p, true, 777ULL, false, false);
    const ScenarioResult res_plac = RunScenarioCore(p_plac, s_p, true, 777ULL, true, false);
    assert(res_ctrl.charged_vehicle_unit == res_plac.charged_vehicle_unit);
    assert(std::memcmp(&res_ctrl.peak_load_unit, &res_plac.peak_load_unit, sizeof(double)) == 0);
    assert(std::isfinite(res_ctrl.queue_wait_tick));
    assert(res_ctrl.vehicle_ledger_residual == 0);
    assert(res_ctrl.energy_ledger_residual == 0);
    assert(res_ctrl.charger_ledger_residual == 0);

    // 6. Paritas worker 1 vs 4
    std::vector<uint32_t> ids(18);
    for (uint32_t i = 0; i < 18; ++i) ids[i] = i;
    const auto w1 = RunScenariosParallel(reg, ids, 1, false);
    const auto w4 = RunScenariosParallel(reg, ids, 4, false);
    assert(w1.size() == w4.size());
    for (size_t i = 0; i < w1.size(); ++i) {
        assert(w1[i].scenario_id == w4[i].scenario_id);
        assert(w1[i].charged_vehicle_unit == w4[i].charged_vehicle_unit);
        assert(std::memcmp(&w1[i].peak_load_unit, &w4[i].peak_load_unit, sizeof(double)) == 0);
    }

    std::cout << "selftest_ok loop_allocs=0 missing_hole=1\n";
    return 0;
}
