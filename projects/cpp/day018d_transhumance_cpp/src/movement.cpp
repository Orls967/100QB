#include "movement.hpp"

#include <algorithm>
#include <cmath>

namespace transhumance {

std::int64_t EcoCorridorState::population_ledger_residual() const {
    std::int64_t lhs = init_animals + recruited + immigrated + internal_in;
    std::int64_t rhs = natural_mortality + collision_mortality + emigrated + internal_out + animals;
    return lhs - rhs;
}

std::int64_t EcoCorridorState::crossing_ledger_residual() const {
    std::int64_t lhs = init_waiting_crossing + attempted_crossing;
    std::int64_t rhs = safe_crossing + failed_crossing + turned_back_crossing + waiting_crossing;
    return lhs - rhs;
}

double capacity_multiplier(CapacityLevel cap) {
    switch (cap) {
        case CapacityLevel::Cap0Tight: return 0.78;
        case CapacityLevel::Cap1Baseline: return 1.00;
        case CapacityLevel::Cap2Expanded: return 1.26;
        case CapacityLevel::Cap3Abundant: return 1.52;
    }
    return 1.00;
}

double rule_priority(
    OperationRule rule,
    std::int64_t waiting_cross,
    double connectivity,
    double traffic_intensity,
    double cost_factor) {
    double w = static_cast<double>(waiting_cross);
    switch (rule) {
        case OperationRule::Rule0ConnectivityFirst:
            return w * (1.0 + connectivity);
        case OperationRule::Rule1SafetyFirst:
            return w * (1.0 + traffic_intensity * 0.65);
        case OperationRule::Rule2CostFirst:
            return w / (1.0 + cost_factor);
        case OperationRule::Rule3TrafficFirst:
            return traffic_intensity * 10.0 + w * 0.35;
        case OperationRule::Rule4HabitatFirst:
            return connectivity * 18.0 + w * 0.45;
        case OperationRule::Rule5AdaptiveClosure:
            return (traffic_intensity > 6.0) ? (w * 1.65) : (w * 0.85);
    }
    return w;
}

void MoveAlongMigrationRoutes(
    Xoshiro256Pp& g,
    std::size_t tick,
    const Registry& reg,
    std::vector<EcoCorridorState>& states,
    MigrationRegime migr,
    DisruptionProfile disruption,
    PolicyId pol,
    double connectivity_ratio,
    OperationRule rule) {
    std::size_t cyc = tick % 210;
    double season = 0.0;

    switch (migr) {
        case MigrationRegime::Migr0Sedentary:
            season = 0.35;
            break;
        case MigrationRegime::Migr1SingleSeason:
            season = (cyc >= 50 && cyc < 130) ? 1.15 : 0.40;
            break;
        case MigrationRegime::Migr2Bimodal:
            season = ((cyc >= 30 && cyc < 75) || (cyc >= 135 && cyc < 180)) ? 1.20 : 0.45;
            break;
        case MigrationRegime::Migr3ShortPulse:
            season = (cyc >= 90 && cyc < 115) ? 1.65 : 0.38;
            break;
        case MigrationRegime::Migr4RightTail:
            season = (cyc % 42 < 9) ? 1.50 : 0.42;
            break;
        case MigrationRegime::Migr5WaterFollow:
            season = 0.60 + 0.45 * std::sin(static_cast<double>(cyc) * 0.03);
            break;
        case MigrationRegime::Migr6Intermittent:
            season = (tick % 12 < 5) ? 1.10 : 0.30;
            break;
        case MigrationRegime::Migr7DelayedPulse:
            season = (cyc >= 120 && cyc < 165) ? 1.35 : 0.38;
            break;
        case MigrationRegime::Migr8ClusterCorrelated:
            season = 0.85;
            break;
    }

    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        auto& st = states[e];
        if (st.animals <= 1) continue;

        double local_drive = season * (0.65 + 0.45 * connectivity_ratio);
        if (migr == MigrationRegime::Migr8ClusterCorrelated && st.cluster_id < 4) {
            local_drive *= 1.35;
        }
        if (disruption == DisruptionProfile::D1SeasonalMigrationPulse &&
            tick >= 160 && tick < 200 && st.cluster_id < 5) {
            local_drive *= 1.85;
        }
        if (disruption == DisruptionProfile::D9CompoundPulseTrafficBlock &&
            tick >= 280 && tick < 320 && st.cluster_id < 5) {
            local_drive *= 1.70;
        }
        if (disruption == DisruptionProfile::D6DroughtWaterShift && tick >= 210 && tick < 420) {
            local_drive *= 1.22;
        }
        if (disruption == DisruptionProfile::D7FireClosure &&
            tick >= 120 && tick < 150 && st.cluster_id == 3) {
            local_drive *= 0.45;
        }
        if (pol == PolicyId::Pol7LandownerAgreement) {
            // Landowner agreements expand corridor access with uneven participation
            if (g.next_f64() < 0.60) local_drive *= 1.14;
        }

        // Gamma-distributed herd group size
        double herd_raw = g.next_gamma(2.2) * local_drive;
        std::int64_t movers = std::min(st.animals - 1, static_cast<std::int64_t>(std::round(herd_raw)));
        if (movers <= 0) continue;

        std::size_t dst = (e + 1) % NUM_ECOSYSTEMS;
        if (reg.ecosystems[e].kind == EcoKind::MigrationCorridor ||
            reg.ecosystems[e].kind == EcoKind::CrossingStructure) {
            // Attempt road crossing
            st.waiting_crossing += movers;
            st.attempted_crossing += movers;
        } else {
            // Internal movement along migration link
            double _prio = rule_priority(rule, st.waiting_crossing, connectivity_ratio, 3.0, 1.0);
            (void)_prio;
            st.animals -= movers;
            st.internal_out += movers;
            states[dst].animals += movers;
            states[dst].internal_in += movers;
        }
    }
}

} // namespace transhumance
