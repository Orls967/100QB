#include "audit.hpp"
#include "model.hpp"
#include "output.hpp"
#include "pairs.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"
#include "stats.hpp"

#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <new>

using namespace catasto;

static std::atomic<bool> g_track_allocs{false};
static std::atomic<int> g_alloc_count{0};

void* operator new(std::size_t sz) {
    if (g_track_allocs.load(std::memory_order_relaxed)) {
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
    // 1. PRNG & anti-FMA determinism
    Xoshiro256PP r1(123456789ULL);
    Xoshiro256PP r2(123456789ULL);
    for (int i = 0; i < 64; ++i) {
        assert(r1.next() == r2.next());
    }
    double fma_val = mul_no_fma(1.23456789, 9.87654321, -12.1932631112635269);
    assert(std::isfinite(fma_val));

    // 2. Registry: 1020 entities, 330 roles, 30 ecosystems, >=3 per role
    CadastralRegistry reg = build_cadastral_registry();
    assert(reg.entities.size() == kNumEntities);
    assert(reg.roles.size() == kNumRoles);
    assert(reg.ecosystems.size() == kNumEcosystems);
    assert(reg.unused_roles == 0);
    assert(reg.min_role_usage >= 3);

    // 3. Hand-calculated fixtures & independent ledgers
    FixtureAuditResult fix = run_hand_calculated_fixtures(reg);
    assert(fix.total_passed == 5);

    // 4. All-pairs bitmap, hole injection (missing=1), sensitivity, and zero loop allocs
    EntitySoA soa = build_entity_soa(reg);
    PairWorkerBuffer pbuf;
    pbuf.init();

    g_alloc_count.store(0);
    g_track_allocs.store(true);
    PairAuditResult full_pa = evaluate_all_pairs(soa, pbuf, 7, 0.05);
    g_track_allocs.store(false);
    int loop_allocs = g_alloc_count.load();
    assert(loop_allocs == 0);
    assert(full_pa.observed_pairs == kExpectedDirectedPairs);
    assert(full_pa.missing_pairs == 0);
    assert(full_pa.self_pairs == 0);

    PairAuditResult hole_pa = evaluate_all_pairs(soa, pbuf, 7, 0.05, 10, 20);
    assert(hole_pa.missing_pairs == 1);
    assert(hole_pa.observed_pairs == kExpectedDirectedPairs - 1);

    EntitySoA mod_soa = soa;
    mod_soa.dispute_propensity[10] *= 1.5;
    PairAuditResult sens_pa = evaluate_all_pairs(mod_soa, pbuf, 7, 0.05);
    assert(sens_pa.mean_pair_score != full_pa.mean_pair_score);

    // 5. Worker 1 vs 4 parity on small batch
    std::vector<int> small_ids = build_small_scenario_ids();
    RunSummaryMetrics m1 = run_scenario_batch(reg, soa, small_ids, 1, false);
    RunSummaryMetrics m4 = run_scenario_batch(reg, soa, small_ids, 4, false);
    assert(m1.results.size() == m4.results.size());
    for (std::size_t i = 0; i < m1.results.size(); ++i) {
        assert(m1.results[i].court_case_unit == m4.results[i].court_case_unit);
        assert(m1.results[i].boundary_error_ratio == m4.results[i].boundary_error_ratio);
        assert(m1.results[i].area_ledger_residual == 0);
        assert(m1.results[i].case_ledger_residual == 0);
        assert(m1.results[i].budget_ledger_residual == 0);
    }

    // 6. Placebo zero-label bit-identical to control
    SimBuffers sb;
    sb.init();
    ScenarioResult ctrl = simulate_scenario(reg, soa, sb, 0, false, false);
    ScenarioResult plac = simulate_scenario(reg, soa, sb, 0, false, true);
    assert(ctrl.court_case_unit == plac.court_case_unit);
    assert(ctrl.boundary_error_ratio == plac.boundary_error_ratio);
    assert(ctrl.survey_cost_unit == plac.survey_cost_unit);

    // 7. Vacuous detector 3 probes
    VacuousProbeResult vp = run_vacuous_detector_probes();
    assert(vp.probes_passed == 3);

    std::cout << "SELFTEST PASSED: loop_allocs=" << loop_allocs
              << " fixtures=" << fix.total_passed << "/5"
              << " probes=" << vp.probes_passed << "/3\n";
    return 0;
}
