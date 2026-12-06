#include "crossing.hpp"

#include <algorithm>
#include <cmath>

namespace transhumance {

void ResolveRoadCrossings(
    Xoshiro256Pp& g,
    std::size_t tick,
    std::vector<EcoCorridorState>& states,
    TrafficRegime traffic,
    CapacityLevel cap,
    DisruptionProfile disruption,
    PolicyId pol,
    CrossingStats& cstats) {
    std::size_t cyc = tick % 210;
    double base_traffic = 4.0;
    switch (traffic) {
        case TrafficRegime::Traffic0LowStable:
            base_traffic = 2.5;
            break;
        case TrafficRegime::Traffic1DailyPeak:
            base_traffic = (tick % 10 < 3) ? 7.5 : 3.5;
            break;
        case TrafficRegime::Traffic2HighStable:
            base_traffic = 8.2;
            break;
        case TrafficRegime::Traffic3WeekendSurge:
            base_traffic = (tick % 7 >= 5) ? 9.0 : 4.2;
            break;
        case TrafficRegime::Traffic4ClusterCorrelated:
            base_traffic = 5.0;
            break;
    }

    bool road_closed = (pol == PolicyId::Pol5SeasonalClosure) &&
                       ((cyc >= 45 && cyc < 135) || (tick >= 160 && tick < 200));

    for (std::size_t e = 0; e < states.size(); ++e) {
        auto& st = states[e];
        double lam = base_traffic;
        if (traffic == TrafficRegime::Traffic4ClusterCorrelated && st.cluster_id < 4) {
            lam *= 1.45;
        }
        if (disruption == DisruptionProfile::D2TrafficSurge &&
            tick >= 150 && tick < 200 && st.cluster_id < 5) {
            lam *= 1.85;
        }
        if (disruption == DisruptionProfile::D9CompoundPulseTrafficBlock &&
            tick >= 280 && tick < 320 && st.cluster_id < 5) {
            lam *= 1.75;
        }

        std::int64_t veh = g.next_poisson(lam);
        if (road_closed) {
            cstats.traffic_diversion_units += veh;
            veh = veh / 8; // diverted road traffic
        }
        if (pol == PolicyId::Pol3SpeedZone) {
            cstats.traffic_delay_ticks += veh * 2;
        } else if (disruption == DisruptionProfile::D8ConstructionDetour && tick >= 210 && tick < 420) {
            cstats.traffic_delay_ticks += veh;
        }

        if (st.waiting_crossing <= 0) continue;

        double struct_cap = static_cast<double>(st.crossing_cap) * capacity_multiplier(cap);
        bool blocked = (disruption == DisruptionProfile::D3StructureBlocked &&
                        tick >= 140 && tick < 180 && st.cluster_id < 4) ||
                       (disruption == DisruptionProfile::D9CompoundPulseTrafficBlock &&
                        tick >= 280 && tick < 320 && st.cluster_id < 4);
        if (blocked) {
            struct_cap *= 0.25;
        }

        // Base Beta crossing probabilities
        double p_safe = g.next_beta(3.2, 2.2) * 0.72;
        double p_fail = std::min(0.45, 0.04 + static_cast<double>(veh) * 0.025);
        double p_turn = 0.22;

        if (pol == PolicyId::Pol1WildlifeBridge) {
            p_safe += 0.16;
            p_fail *= 0.55;
        } else if (pol == PolicyId::Pol2RoadFence) {
            p_fail *= 0.38;
            p_turn += 0.28; // fence without bridge causes barrier effect
            if (disruption == DisruptionProfile::D5FenceBreach &&
                tick >= 180 && tick < 220 && st.cluster_id == 1) {
                p_fail *= 2.2;
            }
        } else if (pol == PolicyId::Pol3SpeedZone) {
            p_fail *= 0.52;
            p_safe += 0.06;
        } else if (pol == PolicyId::Pol5SeasonalClosure && road_closed) {
            p_safe += 0.24;
            p_fail *= 0.20;
        } else if (pol == PolicyId::Pol6UnderpassCulvert) {
            p_safe += 0.08;
            p_turn += 0.10;
            if (blocked) p_turn += 0.18;
        } else if (pol == PolicyId::Pol8ComboBridgeFence) {
            // Fence funnels wildlife to bridge -> synergy
            p_safe += 0.24;
            p_fail *= 0.30;
            p_turn -= 0.06;
        }

        double sum_p = p_safe + p_fail + p_turn;
        if (sum_p > 1e-9) {
            p_safe /= sum_p;
            p_fail /= sum_p;
        }

        std::int64_t attempt = st.waiting_crossing;
        cstats.structure_util_accum += std::min(1.5, static_cast<double>(attempt) / std::max(1.0, struct_cap));
        cstats.structure_samples += 1;

        std::int64_t n_safe = static_cast<std::int64_t>(std::round(static_cast<double>(attempt) * p_safe));
        std::int64_t n_fail = static_cast<std::int64_t>(std::round(static_cast<double>(attempt) * p_fail));
        if (n_safe + n_fail > attempt) {
            n_fail = std::max<std::int64_t>(0, attempt - n_safe);
        }
        std::int64_t n_turn = attempt - n_safe - n_fail;

        st.waiting_crossing = 0;
        st.safe_crossing += n_safe;
        st.failed_crossing += n_fail;
        st.turned_back_crossing += n_turn;

        // Failed crossings cause collision mortality (bounded by available animals)
        std::int64_t deaths = std::min(n_fail, st.animals);
        st.animals -= deaths;
        st.collision_mortality += deaths;

        // Safe crossings advance to next ecosystem patch (internal transfer)
        std::size_t dst = (e + 1) % states.size();
        std::int64_t move_ok = std::min(n_safe, st.animals);
        if (move_ok > 0 && dst != e) {
            st.animals -= move_ok;
            st.internal_out += move_ok;
            states[dst].animals += move_ok;
            states[dst].internal_in += move_ok;
        }
    }
}

} // namespace transhumance
