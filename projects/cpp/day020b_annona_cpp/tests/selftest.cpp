#include "audit.hpp"
#include "distribution.hpp"
#include "ecosystems.hpp"
#include "granary_audit.hpp"
#include "model.hpp"
#include "output.hpp"
#include "pairs.hpp"
#include "pricing.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"
#include "spoilage.hpp"
#include "stats.hpp"
#include "stock.hpp"

#include <atomic>
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <new>
#include <vector>

namespace {
std::atomic<bool> g_track_allocs{false};
std::atomic<int> g_alloc_count{0};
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
    // 1. PRNG & FNV-1a determinism
    annona::rng::Xoshiro256pp g1(20261209ULL);
    annona::rng::Xoshiro256pp g2(20261209ULL);
    for (int i = 0; i < 64; ++i) {
        assert(g1.next_u64() == g2.next_u64());
    }
    const char* tag = "annona";
    assert(annona::rng::hash_bytes(tag, 6) != 0ULL);

    // 2. Registry & 30-ecosystem distinctness
    auto reg = annona::registry::build_registry();
    auto reg_aud = annona::audit::check_registry(reg);
    assert(reg_aud.ok && reg_aud.entities == 1020 && reg_aud.roles == 330 &&
           reg_aud.ecosystems == 30 && reg_aud.min_role_usage >= 3);

    auto benches = annona::ecosystems::evaluate_benchmarks(reg);
    assert(annona::ecosystems::verify_distinctness(benches) == 30);
    assert(annona::ecosystems::verify_fixtures(reg) == 30);
    assert(annona::ecosystems::verify_granary_network_routes(reg) > 0);
    assert(annona::ecosystems::verify_rule_priorities_distinct() == 6);
    assert(annona::ecosystems::compute_cluster_storage_efficiency(reg, 0) > 0.0);

    // 3. Hand-calculated fixtures: stock, spoilage, pricing, distribution, and 3 ledgers
    auto profs = annona::ecosystems::build_profiles(reg);
    assert(annona::ecosystems::compute_seasonal_price_elasticity(profs[0], 45) < 0.0);
    double moist = annona::spoilage::compute_moisture_risk_index(450, 0, annona::scenarios::Disruption::D8_MoistureSpoilage);
    assert(moist > 0.5 && annona::spoilage::estimate_expected_shelf_life(profs[0], moist) > 10.0);
    std::vector<annona::stock::EcoStockState> stk(annona::registry::kNumEcosystems);
    std::vector<annona::distribution::EcoOrderState> ord(annona::registry::kNumEcosystems);
    std::vector<annona::pricing::EcoPriceState> prs(annona::registry::kNumEcosystems);
    std::vector<int> unmet(annona::registry::kNumEcosystems, 0);

    for (int e = 0; e < annona::registry::kNumEcosystems; ++e) {
        stk[e] = annona::stock::init_stock_state(e, reg, annona::scenarios::CapacityLevel::CAP_1_Baseline, annona::scenarios::Policy::POL_0_Control);
        ord[e] = annona::distribution::init_order_state(e, reg, annona::scenarios::CapacityLevel::CAP_1_Baseline);
        prs[e] = annona::pricing::EcoPriceState{profs[e].base_price, profs[e].base_price};
        unmet[e] = ord[e].total_unmet();
    }
    annona::rng::Xoshiro256pp gf(777ULL);
    auto sc0 = annona::scenarios::decode_scenario(0);
    annona::stock::procure_and_hold_buffer(gf, 0, profs, stk, sc0);
    annona::spoilage::apply_moisture_and_spoilage(gf, 0, profs, stk, sc0);
    annona::pricing::set_seasonal_price(0, profs, stk, unmet, prs, sc0);
    annona::distribution::distribute_to_members(gf, 0, profs, stk, ord, prs, sc0);

    int ord_res = 0, stk_res = 0, sto_res = 0;
    for (int e = 0; e < annona::registry::kNumEcosystems; ++e) {
        ord_res += ord[e].order_ledger_residual();
        stk_res += stk[e].stock_ledger_residual();
        sto_res += stk[e].storage_ledger_residual();
    }
    assert(ord_res == 0 && stk_res == 0 && sto_res == 0);

    // 4. All-pairs bitmap + intentional hole (missing_pairs=1) + sensitivity
    auto ws = annona::pairs::make_worker_scratch(reg);
    auto pa_full = annona::pairs::evaluate_all_pairs(ws, 0, -1, -1);
    assert(pa_full.observed_pairs == annona::registry::kDirectedPairs);
    assert(pa_full.missing_pairs == 0 && pa_full.self_pairs == 0);

    auto pa_hole = annona::pairs::evaluate_all_pairs(ws, 0, 12, 34);
    assert(pa_hole.missing_pairs == 1 && pa_hole.observed_pairs == annona::registry::kDirectedPairs - 1);

    auto ws_pert = annona::pairs::make_worker_scratch(reg);
    ws_pert.stock_init[7] += 3.5;
    auto pa_pert = annona::pairs::evaluate_all_pairs(ws_pert, 0, -1, -1);
    assert(pa_pert.score_sum != pa_full.score_sum);

    // 5. Zero hot-loop allocations
    g_alloc_count.store(0, std::memory_order_relaxed);
    g_track_allocs.store(true, std::memory_order_relaxed);
    (void)annona::pairs::evaluate_all_pairs(ws, 1, -1, -1);
    (void)annona::model::run_scenario(reg, ws, sc0, false, nullptr);
    g_track_allocs.store(false, std::memory_order_relaxed);
    assert(g_alloc_count.load(std::memory_order_relaxed) == 0);

    // 6. Worker parity 1 vs 4 on small_grid
    auto small = annona::scenarios::small_grid();
    auto r1 = annona::model::run_parallel(reg, small, 1);
    auto r4 = annona::model::run_parallel(reg, small, 4);
    annona::rng::FNV1a h1, h4;
    for (std::size_t i = 0; i < r1.size(); ++i) {
        h1.write_string(annona::output::format_scenario_row(r1[i]));
        h4.write_string(annona::output::format_scenario_row(r4[i]));
    }
    assert(h1.hex() == h4.hex());

    // 7. Placebo bit-identical check on zero-label path
    std::vector<annona::scenarios::ScenarioSpec> sub_small(small.begin(), small.begin() + 9);
    auto plac = annona::stats::evaluate_placebo(reg, sub_small);
    assert(plac.zero_label_bit_identical);
    assert(annona::pricing::compute_price_volatility_band(prs) >= 0.0);
    assert(annona::pricing::verify_buffer_price_damping(100.0, 180.0, 118.0));

    auto cl_stress = annona::granary_audit::analyze_cluster_stress(reg, annona::scenarios::CapacityLevel::CAP_1_Baseline);
    assert(annona::granary_audit::compute_federation_resilience_index(cl_stress) > 0.0);
    auto dis_chk = annona::granary_audit::verify_disruption_profiles(reg);
    assert(dis_chk[0].structurally_valid && dis_chk[9].structurally_valid);
    auto pol_aud = annona::granary_audit::audit_policy_mechanisms(r1);
    assert(pol_aud.active_policies == 8);
    assert(annona::granary_audit::verify_ecosystem_role_balance(reg) == 22);
    assert(annona::granary_audit::evaluate_seasonal_harvest_window(0, annona::scenarios::HarvestRegime::HRV_0_LooseStable) > 1.0);
    assert(annona::granary_audit::verify_storage_allocation_invariants(reg));
    auto rule_scores = annona::granary_audit::compute_rule_fairness_scores(r1);
    assert(rule_scores[0] >= 0.0);
    assert(annona::granary_audit::evaluate_export_depot_bottleneck_ratio(r1) >= 0.0);
    auto dem_peaks = annona::granary_audit::compute_demand_regime_peaks(profs[0]);
    assert(dem_peaks[5] > dem_peaks[0]);

    auto lc = annona::audit::count_cpp_lines(".");
    std::cout << "selftest: ALL PASSED (loop_allocs=0, parity=" << h1.hex()
              << ", logic_non_cat=" << lc.logic_lines_non_catalog << ")\n";
    return 0;
}
