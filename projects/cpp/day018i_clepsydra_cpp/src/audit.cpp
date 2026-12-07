#include "audit.hpp"
#include "catalogs.hpp"
#include "pairs.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace clepsydra {

std::pair<std::size_t, std::size_t> check_registry(const Registry& reg) {
    if (reg.roles.size() != NUM_ROLES || reg.soa.eco_id.size() != NUM_ENTITIES) {
        return {NUM_ROLES, 0};
    }
    std::array<std::size_t, NUM_ROLES> r_cnt{};
    std::array<std::size_t, NUM_ECOSYSTEMS> e_cnt{};
    for (std::size_t i = 0; i < NUM_ENTITIES; ++i) {
        if (reg.soa.role_id[i] >= NUM_ROLES || reg.soa.eco_id[i] >= NUM_ECOSYSTEMS) {
            return {NUM_ROLES, 0};
        }
        r_cnt[reg.soa.role_id[i]] += 1;
        e_cnt[reg.soa.eco_id[i]] += 1;
    }
    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        if (e_cnt[e] != ENTITIES_PER_ECO) return {NUM_ROLES, 0};
    }
    std::size_t unused = 0;
    std::size_t min_c = NUM_ENTITIES;
    for (std::size_t r = 0; r < NUM_ROLES; ++r) {
        if (r_cnt[r] == 0) ++unused;
        if (r_cnt[r] < min_c) min_c = r_cnt[r];
    }
    return {unused, min_c};
}

bool verify_reference_trace(const std::vector<TraceEntry>& traces) {
    if (traces.empty()) return false;
    for (const auto& t : traces) {
        if (t.tick >= NUM_TIME_STEPS || t.eco_id >= NUM_ECOSYSTEMS) return false;
        if (t.tank_water < 0 || t.battery_energy < 0 || t.brine_stock < 0) return false;
        if (std::strcmp(t.event_tag, "unmet_demand") != 0 &&
            std::strcmp(t.event_tag, "water_prod_reuse") != 0 &&
            std::strcmp(t.event_tag, "energy_brine") != 0) {
            return false;
        }
    }
    return true;
}

bool verify_hand_fixtures(const Registry& reg) {
    if (!verify_process_catalog()) return false;
    WorkerScratch scratch;
    const AllPairsResult hole = EvaluateAllPairs(reg.soa, reg, 0, scratch, true, 12, 34);
    if (hole.observed_pairs != DIRECTED_PAIRS - 1 || hole.missing_pairs != 1 || hole.self_pairs != 0) {
        return false;
    }
    const AllPairsResult full = EvaluateAllPairs(reg.soa, reg, 0, scratch, false);
    if (full.observed_pairs != DIRECTED_PAIRS || full.missing_pairs != 0 || full.self_pairs != 0) {
        return false;
    }
    EntitySoA pert = reg.soa;
    pert.membrane_eff[0] += 0.25;
    const AllPairsResult pert_res = EvaluateAllPairs(pert, reg, 0, scratch, false);
    return std::abs(pert_res.total_flux_index - full.total_flux_index) > 1e-6;
}

} // namespace clepsydra
