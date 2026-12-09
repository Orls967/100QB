#include "rotation.hpp"
#include "forage.hpp"
#include "scenarios.hpp"
#include <algorithm>
#include <cmath>

namespace allmend {

double compute_rotation_priority(uint8_t rule, const PastureState& st, int tick) noexcept {
    double sum = 0.0;
    switch (rule) {
        case 0: // RULE_0_FirstCome
            sum = static_cast<double>((tick % 30) + 1) * 1.1;
            break;
        case 1: { // RULE_1_HighestForageFirst
            double mx = 0.0;
            for (int c = 0; c < NUM_CLUSTERS; ++c) {
                if (st.cluster_biomass[c] > mx) mx = st.cluster_biomass[c];
            }
            sum = mx * 0.05;
            break;
        }
        case 2: // RULE_2_RestPriority
            for (int c = 0; c < NUM_CLUSTERS; ++c) {
                sum += static_cast<double>(st.recovery_streak[c]) * 1.4;
            }
            break;
        case 3: { // RULE_3_FairClanShare (Jain-style dispersion)
            double s1 = 0.0, s2 = 0.0;
            for (int c = 0; c < NUM_CLUSTERS; ++c) {
                double v = st.cluster_biomass[c] + 1.0;
                s1 += v;
                s2 += v * v;
            }
            sum = (s2 > 0.0) ? ((s1 * s1) / (NUM_CLUSTERS * s2) * 20.0) : 0.0;
            break;
        }
        case 4: // RULE_4_SmallFlockPriority
            sum = 18.0 + static_cast<double>(tick % 12) * 0.8;
            break;
        default: // RULE_5_AdaptiveRotation
            for (int c = 0; c < NUM_CLUSTERS; ++c) {
                sum += st.cluster_biomass[c] * 0.02 - static_cast<double>(st.recovery_streak[c]) * 0.5;
            }
            break;
    }
    return sum;
}

RotationStepOutput RotateHerdsAndWater(const RotationStepInput& in, RotationQueueState& q, const PastureState& st) {
    auto cp = capacity_profile(in.capacity, in.policy, in.placebo_zero);
    int64_t water_cap = cp.water_flow_cap;

    bool disr_on = is_disruption_active(in.disruption, in.tick);
    if (disr_on && in.disruption == 3) {
        water_cap = (water_cap * 55) / 100; // D3_WaterPointDryup
    }
    if (disr_on && in.disruption == 6) {
        water_cap = (water_cap * 70) / 100; // D6_HerdDiseaseQuarantine
    }

    int64_t sched = static_cast<int64_t>(in.poisson_arrivals);
    if (sched < 2) sched = 2;

    // Split incoming herds: 55% small flocks, 45% large herds
    int64_t small_in = (sched * 55) / 100;
    int64_t large_in = sched - small_in;
    q.small_pending += small_in;
    q.large_pending += large_in;

    int64_t admit_cap = static_cast<int64_t>(std::llround(
        static_cast<double>(water_cap) / std::max(0.75, in.gamma_rot_scale)));
    if (admit_cap > in.avail_patrol_slots) admit_cap = in.avail_patrol_slots;
    if (admit_cap < 1) admit_cap = 1;

    int64_t small_share_pct = 52;
    if (!in.placebo_zero) {
        switch (in.policy) {
            case 2: // POL_2 strict rest rotation closes paddocks -> delays small flocks
                small_share_pct = 24;
                admit_cap = (admit_cap * 82) / 100;
                break;
            case 5: // POL_5 pre-booking accelerates rotation throughput
                admit_cap = (admit_cap * 126) / 100;
                break;
            case 6: // POL_6 prioritizes small flocks
                small_share_pct = 80;
                break;
            case 7: // POL_7 winter hay subsidy eases rotation
                admit_cap = (admit_cap * 108) / 100;
                break;
            case 8: // POL_8 shared budget
                small_share_pct = 36;
                admit_cap = (admit_cap * 94) / 100;
                break;
            default:
                break;
        }
    }
    if (in.rule == 4) small_share_pct = std::min<int64_t>(85, small_share_pct + 15);

    int64_t small_target = (admit_cap * small_share_pct) / 100;
    int64_t large_target = admit_cap - small_target;

    int64_t small_adm = std::min(q.small_pending, small_target);
    int64_t large_adm = std::min(q.large_pending, large_target);
    int64_t rem = admit_cap - (small_adm + large_adm);
    if (rem > 0 && q.large_pending > large_adm) {
        int64_t ex = std::min(rem, q.large_pending - large_adm);
        large_adm += ex;
        rem -= ex;
    }
    if (rem > 0 && q.small_pending > small_adm) {
        int64_t ex = std::min(rem, q.small_pending - small_adm);
        small_adm += ex;
    }

    q.small_pending -= small_adm;
    q.large_pending -= large_adm;
    int64_t admitted = small_adm + large_adm;

    // Border trespass: overflow from pending herds attempting unauthorized border crossings
    int64_t trespass_rate_pct = in.is_summer ? 8 : 3;
    if (disr_on && (in.disruption == 2 || in.disruption == 5 || in.disruption == 9)) {
        trespass_rate_pct = 18; // D2_TrespassWave / D5_FenceBreach
    }
    if (!in.placebo_zero && in.policy == 4) {
        trespass_rate_pct = std::max<int64_t>(2, (trespass_rate_pct * 65) / 100);
    } else if (!in.placebo_zero && in.policy == 7 && !in.is_summer) {
        trespass_rate_pct = std::max<int64_t>(1, (trespass_rate_pct * 70) / 100);
    }

    int64_t tres_small = (q.small_pending * trespass_rate_pct) / 100;
    int64_t tres_large = (q.large_pending * trespass_rate_pct) / 100;
    q.small_pending -= tres_small;
    q.large_pending -= tres_large;
    int64_t trespass = tres_small + tres_large;

    int64_t wait_inc = (q.small_pending + q.large_pending) / 10;
    int64_t small_wait_inc = q.small_pending / 6;
    if (!in.placebo_zero && in.policy == 5) {
        wait_inc = (wait_inc * 72) / 100;
    }
    if (!in.placebo_zero && (in.policy == 2 || in.policy == 1)) {
        small_wait_inc = (small_wait_inc * 135) / 100;
    }

    q.small_wait_accum += small_wait_inc;
    q.total_wait_accum += wait_inc;

    double w_stress = std::min(1.0, static_cast<double>(admitted + trespass) / std::max(1.0, static_cast<double>(water_cap) * 2.0));
    double gap = (q.small_pending + q.large_pending > 0)
                     ? std::min(1.0, static_cast<double>(q.small_pending) / static_cast<double>(q.small_pending + q.large_pending))
                     : 0.0;
    double prio = compute_rotation_priority(in.rule, st, in.tick);

    return {
        sched,
        admitted,
        trespass,
        std::min(in.avail_patrol_slots, admitted / 2),
        w_stress,
        gap,
        prio
    };
}

} // namespace allmend
