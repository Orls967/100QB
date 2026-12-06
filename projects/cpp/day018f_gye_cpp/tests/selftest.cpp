#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <new>
#include <vector>

#include "audit.hpp"
#include "catalogs.hpp"
#include "claims.hpp"
#include "ecosystems.hpp"
#include "hazard.hpp"
#include "model.hpp"
#include "output.hpp"
#include "pairs.hpp"
#include "premium.hpp"
#include "registry.hpp"
#include "reserve.hpp"
#include "rng.hpp"
#include "scenarios.hpp"
#include "stats.hpp"

// Global allocation counter for hot-loop zero-allocation check (CPP-06)
static thread_local bool g_track_allocs = false;
static thread_local std::size_t g_alloc_count = 0;

void* operator new(std::size_t sz) {
    if (g_track_allocs) ++g_alloc_count;
    void* p = std::malloc(sz ? sz : 1);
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
    using namespace gye;

    // 1. PRNG determinism
    Rng r1(42), r2(42);
    for (int i = 0; i < 64; ++i) {
        assert(r1.next_u64() == r2.next_u64());
    }
    assert(std::abs(pair_noise(10, 20, 5) - pair_noise(10, 20, 5)) < 1e-15);

    // 2. Registry & Catalog audit
    const Registry reg = Registry::build();
    const RegistryAudit ra = check_registry(reg);
    assert(ra.ok);
    assert(ra.entities == NUM_ENTITIES);
    assert(ra.roles == NUM_ROLES);
    assert(ra.ecosystems == NUM_ECOSYSTEMS);
    assert(ra.unused_roles == 0);
    assert(ra.min_role_usage >= 3);
    assert(verify_all_catalogs(reg));

    // 3. All-pairs audit + hole negative control (missing_pairs == 1) + loop_allocs == 0
    WorkerScratch ws = WorkerScratch::create(reg);
    g_alloc_count = 0;
    g_track_allocs = true;
    const PairSummary ps_full = EvaluateAllPairs(reg, ws, 7);
    g_track_allocs = false;
    assert(g_alloc_count == 0); // loop_allocs == 0
    assert(ps_full.observed_pairs == DIRECTED_PAIRS);
    assert(ps_full.missing_pairs == 0);
    assert(ps_full.self_pairs == 0);

    const PairSummary ps_hole = EvaluateAllPairs(reg, ws, 7, 12, 34);
    assert(ps_hole.observed_pairs == DIRECTED_PAIRS - 1);
    assert(ps_hole.missing_pairs == 1);
    assert(ps_hole.self_pairs == 0);

    // Sensitivity to pair attributes
    WorkerScratch ws_mod = WorkerScratch::create(reg);
    ws_mod.risk_tier[5] *= 1.5;
    const PairSummary ps_mod = EvaluateAllPairs(reg, ws_mod, 7);
    assert(std::abs(ps_mod.score_sum - ps_full.score_sum) > 1e-3);

    // 4. Hand-calculated ledger fixture
    ReserveLedger rl{1000, 400, 50, 300, 40, 60, 1050};
    assert(rl.residual() == 0);
    ClaimsLedger cl{10, 90, 75, 15, 10};
    assert(cl.residual() == 0);
    InsuredLedger il{5000, 500, 200, 100, 5200};
    assert(il.residual() == 0);

    // 5. Placebo vs Control bitwise identity on zero-label path (SIM-13)
    ScenarioSpec ctrl_spec{0, 1, 2, 0, 1, 1, 0, 987654321ULL, false, 0};
    ScenarioSpec plac_spec{0, 1, 2, 0, 1, 1, 0, 987654321ULL, true, 4};
    const ScenarioResult r_ctrl = run_scenario(reg, ws, ctrl_spec, nullptr);
    const ScenarioResult r_plac = run_scenario(reg, ws, plac_spec, nullptr);
    assert(scenario_csv_row(r_ctrl, true) == scenario_csv_row(r_plac, true));
    assert(r_ctrl.max_ledger_residual == 0);

    // 6. Worker parity 1 vs 4 on small scenarios
    const std::vector<ScenarioSpec> small = build_small_scenarios();
    const std::vector<ScenarioResult> res_w1 = run_parallel(reg, small, 1, nullptr);
    const std::vector<ScenarioResult> res_w4 = run_parallel(reg, small, 4, nullptr);
    assert(compute_results_hash(res_w1) == compute_results_hash(res_w4));

    // 7. 30 ecosystems benchmark differentiation
    const auto bms = compute_ecosystem_benchmarks();
    assert(bms[0].ctrl_claims_paid != bms[1].ctrl_claims_paid);
    assert(bms[2].ctrl_final_reserve != bms[3].ctrl_final_reserve);

    std::cout << "selftest: ALL PASSED (loop_allocs=0, hole_missing=1, placebo_bitwise_id=true, w1_w4_parity=true)\n";
    return 0;
}
