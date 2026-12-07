#include "slots.hpp"
#include <algorithm>
#include <cmath>

namespace agora {

SlotTickOutcome AllocateStallSlots(
    std::size_t tick,
    const ScenarioConfig& sc,
    std::array<int64_t, kNumClusters>& vacant_slots,
    const std::array<int64_t, kNumClusters>& valid_permits,
    Xoshiro256Pp& rng
) {
    const CapacitySpec cap = GetCapacitySpec(sc.cap_level);
    int64_t target_slots = cap.total_slots;
    if (sc.disruption == 6 && tick >= 320 && tick < 350) {
        target_slots = (target_slots * 65) / 100; // D6_FireClosure
    }
    if (sc.disruption == 4 && tick >= 160 && tick < 200) {
        target_slots = (target_slots * 72) / 100; // D4_SupplierDisruption
    }
    if (sc.policy == 5 || sc.policy == 8) {
        // POL_5_RainCanopies consumes ~8% space for canopy structures
        target_slots = (target_slots * 92) / 100;
    }

    const int64_t per_cluster_target = std::max<int64_t>(2, target_slots / static_cast<int64_t>(kNumClusters));
    int64_t rel_tot = 0;
    int64_t alloc_tot = 0;
    int64_t with_tot = 0;
    double util_acc = 0.0;
    double disrupt_acc = 0.0;
    double match_acc = 0.0;

    for (std::size_t c = 0; c < kNumClusters; ++c) {
        // Turnover / release from prior shift
        int64_t rel = std::max<int64_t>(1, per_cluster_target / 3);
        if (sc.policy == 2 || sc.policy == 8) {
            // POL_2_ShiftRotation rotates stalls per shift, releasing & reallocating more slots
            rel = std::max<int64_t>(2, (per_cluster_target * 62) / 100);
            disrupt_acc += static_cast<double>(rel) * 1.45;
        } else {
            disrupt_acc += static_cast<double>(rel) * 0.45;
        }
        vacant_slots[c] += rel;
        rel_tot += rel;

        // Allocation depends on valid permits and rule
        double alloc_eff = 0.72;
        if (sc.rule == 1) alloc_eff = 0.76; // FairnessFirst
        if (sc.rule == 2) alloc_eff = 0.80; // TurnoverFirst
        if (sc.policy == 1) alloc_eff = 0.78; // LotterySlots
        if (sc.policy == 2 || sc.policy == 8) alloc_eff = std::min(0.96, alloc_eff + 0.14);

        const int64_t permit_bound = std::max<int64_t>(1, valid_permits[c] + 2);
        const int64_t want = static_cast<int64_t>(std::round(static_cast<double>(vacant_slots[c]) * alloc_eff));
        const int64_t alloc = std::min(vacant_slots[c], std::min(want, permit_bound));
        vacant_slots[c] -= alloc;
        alloc_tot += alloc;

        int64_t withd = 0;
        if (vacant_slots[c] > per_cluster_target) {
            withd = (vacant_slots[c] - per_cluster_target) / 2;
            vacant_slots[c] -= withd;
        }
        with_tot += withd;

        const double occ_ratio = std::clamp(
            static_cast<double>(alloc) / static_cast<double>(std::max<int64_t>(1, per_cluster_target)),
            0.05,
            1.0
        );
        util_acc += occ_ratio;

        double match_q = 0.82 + 0.08 * (rng.NextF64() - 0.5);
        if (sc.policy == 1) {
            match_q -= 0.16; // Lottery reduces stall-to-goods location match
        }
        match_acc += std::clamp(match_q, 0.30, 0.99);
    }

    return SlotTickOutcome{
        rel_tot,
        alloc_tot,
        with_tot,
        util_acc / static_cast<double>(kNumClusters),
        disrupt_acc,
        match_acc / static_cast<double>(kNumClusters),
    };
}

} // namespace agora
