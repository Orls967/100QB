#include "materials.hpp"

#include <algorithm>
#include <cmath>

namespace zunft {

std::int64_t WorkshopState::material_ledger_residual() const {
    return (initial_material_unit + procured_material_unit + internal_mat_in) -
           (consumed_material_unit + wasted_material_unit + internal_mat_out + material_stock);
}

std::int64_t WorkshopState::skill_ledger_residual() const {
    return (initial_skill_hour_unit + trained_skill_hour_unit) -
           (applied_skill_hour_unit + lost_skill_hour_unit + skill_hours);
}

std::int64_t WorkshopState::workload_ledger_residual() const {
    return (initial_backlog_work_unit + newly_damaged_work_unit) -
           (completed_work_unit + deferred_loss_work_unit + backlog_work);
}

double capacity_multiplier(CapacityLevel cap) {
    switch (cap) {
        case CapacityLevel::Cap0Tight: return 0.72;
        case CapacityLevel::Cap1Baseline: return 1.00;
        case CapacityLevel::Cap2Expanded: return 1.32;
        case CapacityLevel::Cap3Abundant: return 1.65;
    }
    return 1.00;
}

void ProcureAndConsumeMaterials(
    Xoshiro256Pp& g,
    std::size_t tick,
    const Registry& reg,
    std::vector<WorkshopState>& states,
    ScarcityRegime scarc,
    CapacityLevel cap,
    DisruptionProfile disruption,
    PolicyId pol) {
    const double cap_mult = capacity_multiplier(cap);
    const bool in_d1 =
        (disruption == DisruptionProfile::D1MaterialShortage ||
         disruption == DisruptionProfile::D9CompoundShortageRetirement) &&
        (tick >= 160 && tick < 200);
    const bool in_d8 = (disruption == DisruptionProfile::D8MaterialSubstitution) &&
                       (tick >= 210 && tick < 290);

    double scarc_factor = 1.0;
    double lead_scale = 1.0;
    switch (scarc) {
        case ScarcityRegime::Scarc0Abundant: scarc_factor = 1.25; lead_scale = 0.70; break;
        case ScarcityRegime::Scarc1StableLimited: scarc_factor = 0.92; lead_scale = 1.00; break;
        case ScarcityRegime::Scarc2Seasonal:
            scarc_factor = 0.85 + 0.35 * std::sin(0.03 * static_cast<double>(tick));
            lead_scale = 1.15;
            break;
        case ScarcityRegime::Scarc3RightTailLead:
            scarc_factor = 0.90;
            lead_scale = 1.85;
            break;
        case ScarcityRegime::Scarc4SingleMaterialShort: scarc_factor = 0.78; lead_scale = 1.30; break;
        case ScarcityRegime::Scarc5DualMaterialShort: scarc_factor = 0.68; lead_scale = 1.45; break;
        case ScarcityRegime::Scarc6Intermittent:
            scarc_factor = ((tick / 15) % 3 == 0) ? 0.35 : 1.15;
            lead_scale = 1.35;
            break;
        case ScarcityRegime::Scarc7PriceSurge:
            scarc_factor = std::max(0.55, 1.05 - 0.0007 * static_cast<double>(tick));
            lead_scale = 1.25;
            break;
        case ScarcityRegime::Scarc8ClusterCorrelated: scarc_factor = 0.84; lead_scale = 1.40; break;
    }

    const bool has_reserve =
        (pol == PolicyId::Pol1StrategicReserve || pol == PolicyId::Pol8ComboReserveApprentice);
    const bool has_salvage = (pol == PolicyId::Pol3SalvageReuse);

    for (std::size_t e = 0; e < states.size(); ++e) {
        WorkshopState& st = states[e];
        const bool cluster_hit =
            (in_d1 && (st.cluster_id % 3 == 0)) ||
            (scarc == ScarcityRegime::Scarc8ClusterCorrelated && st.cluster_id < 3);

        // Weibull lead-time factor slows delivery when tail is long
        const double lead_draw = g.next_weibull(1.6, lead_scale);
        const double delivery_eff = 1.0 / (1.0 + 0.22 * lead_draw);

        double base_procure = (5.4 + static_cast<double>(e % 5) * 0.7) *
                              cap_mult * scarc_factor * delivery_eff;
        if (cluster_hit) {
            base_procure *= 0.18;
        }
        if (has_salvage) {
            // Salvage & reuse replaces external procurement with salvaged stock
            base_procure *= 0.76;
        }
        if (has_reserve && !in_d1) {
            // Stockpile extra reserve outside shortage window
            base_procure *= 1.24;
        }

        const std::int64_t procured = static_cast<std::int64_t>(
            std::max(0.0, std::llround(base_procure) * 1.0));
        st.material_stock += procured;
        st.procured_material_unit += procured;

        if (has_reserve && !in_d1 && st.material_stock > 25) {
            const std::int64_t to_res = std::min<std::int64_t>(3, st.material_stock / 10);
            st.reserve_stock += to_res;
        }
        if (has_reserve && in_d1 && st.reserve_stock > 0) {
            const std::int64_t release = std::min<std::int64_t>(st.reserve_stock, 16);
            st.reserve_stock -= release;
            st.material_stock += release;
            st.procured_material_unit += release;
        }

        // Material aging & spoilage waste (higher under POL_1 reserve and D8 substitution)
        double waste_rate = 0.035 + (in_d8 ? 0.045 : 0.0);
        if (has_reserve) {
            waste_rate += 0.055;
        }
        if (pol == PolicyId::Pol6ClimateVault) {
            waste_rate *= 0.72;
        }
        const std::int64_t wasted = std::min(
            st.material_stock,
            static_cast<std::int64_t>(
                std::llround(static_cast<double>(st.material_stock) * waste_rate)));
        st.material_stock -= wasted;
        st.wasted_material_unit += wasted;

        // Salvage authenticity loss
        if (has_salvage) {
            const std::int64_t auth_hit = std::max<std::int64_t>(
                1, static_cast<std::int64_t>(std::llround(0.28 * static_cast<double>(procured + 2))));
            st.authenticity_loss_unit += auth_hit;
        } else if (in_d8) {
            st.authenticity_loss_unit += 1;
        }
    }

    // Internal federation transfer from surplus suppliers/workshops to deficit neighbors
    for (std::size_t e = 0; e < states.size(); ++e) {
        if (states[e].material_stock > 60 && !reg.ecosystems[e].neighbors.empty()) {
            const std::size_t nb = reg.ecosystems[e].neighbors[tick % reg.ecosystems[e].neighbors.size()];
            if (nb != e && states[nb].material_stock < 24) {
                const std::int64_t xfer = 4;
                states[e].material_stock -= xfer;
                states[e].internal_mat_out += xfer;
                states[nb].material_stock += xfer;
                states[nb].internal_mat_in += xfer;
            }
        }
    }
}

} // namespace zunft
