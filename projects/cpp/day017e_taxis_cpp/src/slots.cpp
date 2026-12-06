#include "slots.hpp"

#include <algorithm>
#include <cmath>

namespace taxis {

namespace {
constexpr double kTwoPi = 6.28318530717958647692;
} // namespace

double rule_priority_score(uint8_t rule, int64_t commuter_q, int64_t freight_q, int64_t cluster_delay, int64_t serviceable_ts, double crew_avail) {
    switch (rule) {
        case 0: // RULE_0_OnTimeFirst
            return std::max(0.0, 120.0 - static_cast<double>(cluster_delay) * 2.5) + 0.6 * static_cast<double>(commuter_q);
        case 1: // RULE_1_ThroughputFirst
            return 1.8 * static_cast<double>(commuter_q + freight_q) + 0.4 * static_cast<double>(serviceable_ts);
        case 2: // RULE_2_ConnectionProtect
            return 2.1 * static_cast<double>(commuter_q) + std::max(0.0, 80.0 - static_cast<double>(cluster_delay));
        case 3: // RULE_3_RollingStockFirst
            return 3.2 * static_cast<double>(serviceable_ts) + 0.5 * static_cast<double>(commuter_q + freight_q);
        case 4: // RULE_4_CrewFirst
            return 90.0 * crew_avail + 0.8 * static_cast<double>(commuter_q);
        case 5: // RULE_5_AdaptiveHold
            return 1.2 * static_cast<double>(commuter_q) + 0.9 * static_cast<double>(freight_q) - 0.7 * static_cast<double>(cluster_delay);
        default:
            return static_cast<double>(commuter_q + freight_q);
    }
}

void demand_lambda(uint8_t regime, int tick, int cluster, double& lambda_out, double& commuter_share_out) {
    const int phase = (tick + cluster * 11) % 210;
    switch (regime) {
        case 0: // DEMAND_0_LowSteady
            lambda_out = 20.0;
            commuter_share_out = 0.62;
            break;
        case 1: // DEMAND_1_HighSteady
            lambda_out = 40.0;
            commuter_share_out = 0.65;
            break;
        case 2: // DEMAND_2_TwoPeakDaily
            lambda_out = 20.0 + 24.0 * std::abs(std::sin(kTwoPi * static_cast<double>(phase) / 210.0));
            commuter_share_out = 0.70;
            break;
        case 3: // DEMAND_3_ShortSpikes
            if ((phase >= 35 && phase < 55) || (phase >= 145 && phase < 165)) {
                lambda_out = 54.0;
            } else {
                lambda_out = 22.0;
            }
            commuter_share_out = 0.66;
            break;
        case 4: // DEMAND_4_RightTailBurst
            lambda_out = 26.0;
            commuter_share_out = 0.64;
            break;
        case 5: // DEMAND_5_CommuterDominant
            lambda_out = 34.0;
            commuter_share_out = 0.84;
            break;
        case 6: // DEMAND_6_FreightDominant
            lambda_out = 32.0;
            commuter_share_out = 0.30;
            break;
        case 7: // DEMAND_7_DelayedPulse
            if (((phase + 40) % 210) >= 90 && ((phase + 40) % 210) < 130) {
                lambda_out = 46.0;
            } else {
                lambda_out = 23.0;
            }
            commuter_share_out = 0.62;
            break;
        case 8: // DEMAND_8_ClusterCorrelated
            lambda_out = (cluster <= 2) ? 45.0 : 19.0;
            commuter_share_out = 0.68;
            break;
        default:
            lambda_out = 24.0;
            commuter_share_out = 0.65;
            break;
    }
}

SlotAllocResult allocate_track_slots(
    Xoshiro256PP& prng,
    int tick,
    uint8_t demand_regime,
    uint8_t disruption,
    uint8_t rule,
    const PolicyConfig& pol,
    const std::array<int64_t, kNumClusters>& base_slot_cap,
    const std::array<int64_t, kNumClusters>& serviceable_ts,
    const std::array<double, kNumClusters>& crew_avail,
    const std::array<int64_t, kNumClusters>& cluster_delay,
    std::array<int64_t, kNumClusters>& commuter_q,
    std::array<int64_t, kNumClusters>& freight_q
) {
    SlotAllocResult res;
    constexpr int64_t kMaxQueue = 280;
    const int phase = tick % 210;

    for (int c = 0; c < kNumClusters; ++c) {
        double lam = 22.0;
        double c_share = 0.65;
        demand_lambda(demand_regime, tick, c, lam, c_share);
        if (demand_regime == 4 && prng.uniform01() < 0.14) {
            lam *= 1.0 + 0.55 * prng.log_normal(0.0, 0.45);
        }
        if ((disruption == 4 || disruption == 9) && tick >= 140 && tick < 190) { // D4_PeakSurge / D9
            lam *= 1.50;
        }
        int64_t arr = prng.poisson(lam);
        if (arr < 0) arr = 0;

        int64_t c_arr = static_cast<int64_t>(std::llround(static_cast<double>(arr) * c_share));
        if (c_arr > arr) c_arr = arr;
        const int64_t f_arr = arr - c_arr;

        commuter_q[c] += c_arr;
        freight_q[c] += f_arr;
        res.arrived_load += arr;

        // Effective slot capacity for this cluster
        int64_t cap_c = base_slot_cap[c];

        // D1_SignalFailureCluster (ticks 150..179, clusters 0..3)
        if ((disruption == 1 || disruption == 9) && tick >= 150 && tick < 180 && c <= 3) {
            cap_c = (cap_c * 62) / 100;
        }
        // D2_TrackSpeedRestriction (ticks 260..299)
        if (disruption == 2 && tick >= 260 && tick < 300) {
            cap_c = (cap_c * 72) / 100;
        }
        // D6_JunctionBlockage (ticks 350..379, clusters 1..4)
        if (disruption == 6 && tick >= 350 && tick < 380 && c >= 1 && c <= 4) {
            cap_c = (cap_c * 65) / 100;
        }
        // D7_WeatherClosure (ticks 440..479, clusters 2..5)
        if (disruption == 7 && tick >= 440 && tick < 480 && c >= 2 && c <= 5) {
            cap_c = (cap_c * 58) / 100;
        }

        // POL_2_ScheduleTimeBuffer: inserts headway buffer -> reduces slot capacity by ~22%
        if (pol.schedule_time_buffer) {
            cap_c = (cap_c * 78) / 100;
        }

        // POL_7_ShortTurnAffected: recovers slot frequency on healthy side (c>=4) during D1/disruptions, strands far-end (c<=3)
        int64_t stranded_here = 0;
        const bool d1_window = (disruption == 1 || disruption == 9) && tick >= 150 && tick < 180;
        const bool affected_other = (disruption == 2 && tick >= 260 && tick < 300) || (disruption == 6 && tick >= 350 && tick < 380 && c >= 1 && c <= 4);
        if (pol.short_turn_affected) {
            if (d1_window && c <= 3) {
                const int64_t strand_take = std::min<int64_t>(commuter_q[c] / 5 + 3, commuter_q[c]);
                commuter_q[c] -= strand_take;
                stranded_here = strand_take;
                res.stranded_load += strand_take;
                res.abandoned_load += strand_take;
            } else if ((d1_window && c >= 4) || affected_other) {
                cap_c = (cap_c * 145) / 100;
                if (affected_other) {
                    const int64_t strand_take = std::min<int64_t>(commuter_q[c] / 6 + 2, commuter_q[c]);
                    commuter_q[c] -= strand_take;
                    stranded_here = strand_take;
                    res.stranded_load += strand_take;
                    res.abandoned_load += strand_take;
                }
            }
        }

        // Rolling stock & crew bottleneck cap
        const int64_t ts_cap = serviceable_ts[c] * 3 + 6;
        const int64_t crew_cap = static_cast<int64_t>(std::floor(static_cast<double>(cap_c) * crew_avail[c]));
        int64_t eff_cap = std::min(cap_c, std::min(ts_cap, std::max<int64_t>(4, crew_cap)));

        // POL_4_ExpressPriority: boosts express throughput (+10% effective speed) but holds slow freight
        if (pol.express_priority) {
            eff_cap = (eff_cap * 108) / 100;
        }

        (void)rule_priority_score(rule, commuter_q[c], freight_q[c], cluster_delay[c], serviceable_ts[c], crew_avail[c]);

        // POL_6_FreightSlotWindow: dedicated freight window in phase [120, 175), restricted outside
        int64_t c_cap = eff_cap;
        int64_t f_cap = eff_cap;
        if (pol.freight_slot_window) {
            if (phase >= 120 && phase < 175) {
                c_cap = (eff_cap * 55) / 100;
            } else {
                f_cap = (eff_cap * 35) / 100;
            }
        } else if (pol.express_priority) {
            f_cap = (eff_cap * 60) / 100;
        }

        const int64_t c_done = std::min(commuter_q[c], c_cap);
        commuter_q[c] -= c_done;
        const int64_t rem_cap = std::max<int64_t>(0, eff_cap - c_done);
        const int64_t f_done = std::min(freight_q[c], std::min(f_cap, rem_cap));
        freight_q[c] -= f_done;

        const int64_t carried = c_done + f_done;
        res.carried_load += carried;
        res.carried_per_cluster[c] = carried;
        res.active_services[c] = std::max<int64_t>(1, (carried + 7) / 8);

        const double util = base_slot_cap[c] > 0 ? std::min(1.0, static_cast<double>(carried) / static_cast<double>(base_slot_cap[c])) : 0.0;
        res.slot_util_sum += util;

        // Connection attempts & success (POL_3 holds services for higher connection success)
        const int64_t conn_att = 10 + (c % 4);
        res.conn_attempts += conn_att;
        double conn_prob = 0.80 - std::min(0.45, static_cast<double>(cluster_delay[c]) * 0.008);
        if (pol.hold_for_connections) {
            conn_prob = std::min(0.97, conn_prob + 0.14);
        }
        const int64_t conn_ok = static_cast<int64_t>(std::llround(static_cast<double>(conn_att) * std::max(0.10, conn_prob)));
        res.conn_success += std::min(conn_att, conn_ok);

        // Overflow abandonment (excluding stranded_here already counted in abandoned_load)
        (void)stranded_here;
        const int64_t q_rem = commuter_q[c] + freight_q[c];
        if (q_rem > kMaxQueue) {
            const int64_t excess = q_rem - kMaxQueue;
            const int64_t drop_f = std::min(excess, freight_q[c]);
            freight_q[c] -= drop_f;
            const int64_t drop_c = std::min(excess - drop_f, commuter_q[c]);
            commuter_q[c] -= drop_c;
            res.abandoned_load += drop_f + drop_c;
        }
    }

    return res;
}

} // namespace taxis
