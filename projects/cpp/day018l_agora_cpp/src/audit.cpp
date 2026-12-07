#include "audit.hpp"
#include "pairs.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace agora {

std::pair<std::size_t, std::size_t> CheckRegistry(const Registry& reg) {
    if (reg.entities.entity_id.size() != kNumEntities || reg.roles.size() != kNumRoles) {
        return {kNumRoles, 0};
    }
    std::array<std::size_t, kNumRoles> r_cnt{};
    std::array<std::size_t, kNumEcosystems> e_cnt{};
    for (std::size_t i = 0; i < kNumEntities; ++i) {
        const std::size_t r = reg.entities.role_id[i];
        const std::size_t e = reg.entities.ecosystem_id[i];
        if (r >= kNumRoles || e >= kNumEcosystems) {
            return {kNumRoles, 0};
        }
        r_cnt[r] += 1;
        e_cnt[e] += 1;
    }
    for (std::size_t ec : e_cnt) {
        if (ec != kEntitiesPerEco) {
            return {kNumRoles, 0};
        }
    }
    std::size_t unused = 0;
    std::size_t min_c = kNumEntities;
    for (std::size_t c : r_cnt) {
        if (c == 0) {
            ++unused;
        }
        min_c = std::min(min_c, c);
    }
    return {unused, min_c};
}

bool VerifyReferenceTrace(const std::vector<TraceEntry>& traces) {
    if (traces.empty()) {
        return false;
    }
    for (const auto& t : traces) {
        if (t.tick >= kNumTimeSteps || t.cluster_id >= kNumClusters) {
            return false;
        }
        if (t.vacant_slots < 0 || t.browsing_customers < 0 || t.valid_permits < 0) {
            return false;
        }
        if (std::strcmp(t.event_tag, "permit_revoked") != 0
            && std::strcmp(t.event_tag, "slot_withdrawn") != 0
            && std::strcmp(t.event_tag, "market_turnover") != 0) {
            return false;
        }
    }
    return true;
}

bool VerifyHandFixtures(const Registry& reg) {
    WorkerScratch scratch;
    const AllPairsResult full = EvaluateAllPairs(reg, 0, scratch, false, 0, 0);
    if (full.observed_pairs != kDirectedPairs || full.missing_pairs != 0 || full.self_pairs != 0) {
        return false;
    }
    const AllPairsResult hole = EvaluateAllPairs(reg, 0, scratch, true, 5, 29);
    if (hole.observed_pairs != kDirectedPairs - 1 || hole.missing_pairs != 1 || hole.self_pairs != 0) {
        return false;
    }
    Registry mod_reg = Registry::Build();
    mod_reg.entities.location_score[0] += 5.0;
    const AllPairsResult sens = EvaluateAllPairs(mod_reg, 0, scratch, false, 0, 0);
    return std::abs(sens.pair_flux_index - full.pair_flux_index) > 1e-9;
}

} // namespace agora
