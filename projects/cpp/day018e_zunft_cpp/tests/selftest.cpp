#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <new>
#include <string>
#include <vector>

#include "audit.hpp"
#include "craft_catalog.hpp"
#include "ecosystems.hpp"
#include "guild_curriculum.hpp"
#include "heritage_sites.hpp"
#include "model.hpp"
#include "output.hpp"
#include "pairs.hpp"
#include "registry.hpp"
#include "scenarios.hpp"

namespace {
std::atomic<bool> g_track_allocs{false};
std::atomic<std::size_t> g_alloc_count{0};
} // namespace

void* operator new(std::size_t sz) {
    if (g_track_allocs.load(std::memory_order_relaxed)) {
        g_alloc_count.fetch_add(1, std::memory_order_relaxed);
    }
    void* p = std::malloc(sz == 0 ? 1 : sz);
    if (!p) throw std::bad_alloc();
    return p;
}

void* operator new[](std::size_t sz) { return ::operator new(sz); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

int main() {
    using namespace zunft;

    const Registry reg = Registry::build();
    const RegistryAudit ra = check_registry(reg);
    assert(ra.ok);
    assert(ra.entities == NUM_ENTITIES);
    assert(ra.roles == NUM_ROLES);
    assert(ra.ecosystems == NUM_ECOSYSTEMS);
    assert(ra.unused_roles == 0);
    assert(ra.invalid_entities == 0);

    assert(verify_all_catalogs());
    assert(verify_all_ecosystem_fixtures(reg));
    assert(verify_craft_catalog(reg));
    assert(verify_heritage_templates(reg));
    assert(verify_curriculum_tracks(reg));

    const auto benches = evaluate_ecosystem_benchmarks(reg);
    assert(count_distinct_benchmarks(benches) >= 20);
    const auto mat = build_eco_interaction_matrix(reg);
    assert(mat.size() == NUM_ECOSYSTEMS * NUM_ECOSYSTEMS);
    const auto ready = compute_workshop_readiness(
        reg, CapacityLevel::Cap2Expanded, DisruptionProfile::D1MaterialShortage);
    for (double v : ready) {
        assert(std::isfinite(v) && v >= 0.0);
    }
    assert(compute_eco_craft_complexity(reg).size() == NUM_ECOSYSTEMS);
    assert(compute_site_urgency_scores(DisruptionProfile::D6ClimateDecayWave).size() == NUM_ECOSYSTEMS);
    assert(compute_guild_resilience(SkillRegime::Skill1Moderate).size() == NUM_ECOSYSTEMS);

    // Hand-calculated ledger fixture
    WorkshopState ws_fix;
    ws_fix.initial_material_unit = 40;
    ws_fix.material_stock = 40;
    ws_fix.procured_material_unit = 15;
    ws_fix.material_stock += 15;
    ws_fix.consumed_material_unit = 20;
    ws_fix.material_stock -= 20;
    ws_fix.wasted_material_unit = 5;
    ws_fix.material_stock -= 5;
    assert(ws_fix.material_stock == 30);
    assert(ws_fix.material_ledger_residual() == 0);

    // Zero-allocation check on EvaluateAllPairs
    WorkerScratch ws = WorkerScratch::create(reg);
    g_alloc_count.store(0, std::memory_order_seq_cst);
    g_track_allocs.store(true, std::memory_order_seq_cst);
    const PairSummary ps_full = EvaluateAllPairs(reg, ws, 42);
    g_track_allocs.store(false, std::memory_order_seq_cst);
    const std::size_t loop_allocs = g_alloc_count.load(std::memory_order_seq_cst);
    assert(loop_allocs == 0);
    assert(ps_full.expected_pairs == DIRECTED_PAIRS);
    assert(ps_full.observed_pairs == DIRECTED_PAIRS);
    assert(ps_full.missing_pairs == 0);
    assert(ps_full.self_pairs == 0);

    // Sensitivity / hole injection test
    const PairSummary ps_hole = EvaluateAllPairs(reg, ws, 42, 0, 1);
    assert(ps_hole.observed_pairs == DIRECTED_PAIRS - 1);
    assert(ps_hole.missing_pairs == 1);

    // Worker parity 1 vs 4
    const std::vector<ScenarioSpec> small = build_small_scenarios();
    const auto r1 = run_parallel(reg, small, 1, nullptr);
    const auto r4 = run_parallel(reg, small, 4, nullptr);
    assert(compute_results_hash(r1) == compute_results_hash(r4));

    // Placebo negative control
    ScenarioSpec s_a = decode_scenario(1234);
    s_a.placebo_label = 0;
    ScenarioSpec s_b = s_a;
    s_b.placebo_label = 5;
    const ScenarioResult ra_res = run_scenario(reg, ws, s_a, nullptr);
    const ScenarioResult rb_res = run_scenario(reg, ws, s_b, nullptr);
    assert(ra_res.conservation_residual == 0);
    assert(scenario_csv_row(ra_res, true) == scenario_csv_row(rb_res, true));

    // Trace audit test
    assert(verify_reference_trace({"sc_0", "sc_0", "sc_1"}, {0, 126, 0}, {"init", "mid", "init"}));
    assert(!verify_reference_trace({"sc_0", "sc_0"}, {10, 5}, {"a", "b"}));

    std::cout << "selftest PASSED: entities=" << ra.entities
              << " pairs=" << ps_full.observed_pairs
              << " loop_allocs=" << loop_allocs
              << " small_hash=" << compute_results_hash(r1) << "\n";
    return 0;
}
