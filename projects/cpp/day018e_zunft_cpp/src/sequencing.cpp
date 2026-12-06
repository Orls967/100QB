#include "sequencing.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace zunft {

double rule_priority_score(
    OperationRule rule,
    std::size_t eco_id,
    std::int64_t backlog,
    std::int64_t mat_stock,
    std::int64_t skill_hrs,
    double budget) {
    const double b = static_cast<double>(backlog);
    const double m = static_cast<double>(mat_stock);
    const double s = static_cast<double>(skill_hrs);
    switch (rule) {
        case OperationRule::Rule0MostEndangeredFirst:
            return 1.6 * b + 0.2 * std::min(m, s);
        case OperationRule::Rule1MaterialAvailableFirst:
            return 1.5 * m + 0.4 * b + 0.1 * s;
        case OperationRule::Rule2CostFirst:
            return 1.3 * budget + 0.3 * m - 0.1 * b;
        case OperationRule::Rule3SkillTransferFirst:
            return 1.4 * s + 0.3 * b + 0.2 * static_cast<double>(eco_id % 5);
        case OperationRule::Rule4VisitorValueFirst:
            return 1.1 * b + 8.0 * static_cast<double>((eco_id == 24) ? 5 : (eco_id % 4));
        case OperationRule::Rule5AdaptiveTriage:
            return std::sqrt(std::max(1.0, b * std::min(m, s))) + 0.25 * budget;
    }
    return b;
}

void SequenceRestorationQueue(
    Xoshiro256Pp& g,
    std::size_t tick,
    std::vector<WorkshopState>& states,
    OperationRule rule,
    CapacityLevel cap,
    DisruptionProfile disruption,
    PolicyId pol) {
    const double cap_mult = capacity_multiplier(cap);
    const bool in_d4 = (disruption == DisruptionProfile::D4PermitFreeze) &&
                       (tick >= 120 && tick < 160);
    const bool in_d5 = (disruption == DisruptionProfile::D5FundingGap) &&
                       (tick >= 210 && tick < 420);
    const bool in_d7 = (disruption == DisruptionProfile::D7EmergencyShoring) &&
                       (tick >= 260 && tick < 290);

    std::array<std::size_t, NUM_ECOSYSTEMS> order{};
    for (std::size_t i = 0; i < NUM_ECOSYSTEMS; ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        const double pa = rule_priority_score(
            rule, a, states[a].backlog_work, states[a].material_stock,
            states[a].skill_hours, states[a].budget_pool);
        const double pb = rule_priority_score(
            rule, b, states[b].backlog_work, states[b].material_stock,
            states[b].skill_hours, states[b].budget_pool);
        if (pa != pb) return pa > pb;
        return a < b;
    });

    const bool has_apprentice =
        (pol == PolicyId::Pol2ApprenticeExpansion || pol == PolicyId::Pol8ComboReserveApprentice);
    const bool has_reserve =
        (pol == PolicyId::Pol1StrategicReserve || pol == PolicyId::Pol8ComboReserveApprentice);

    for (std::size_t idx = 0; idx < NUM_ECOSYSTEMS; ++idx) {
        const std::size_t e = order[idx];
        WorkshopState& st = states[e];

        // Donor funding smoothing (POL_7) vs D5 funding gap
        double funding_mult = 1.0;
        if (in_d5) {
            funding_mult = (pol == PolicyId::Pol7DonorSmoothing) ? 0.86 : 0.62;
        } else if (pol == PolicyId::Pol7DonorSmoothing) {
            funding_mult = 1.04;
        }

        // Permit freeze (D4) delays start on affected cluster
        if (in_d4 && (st.cluster_id % 3 == 1)) {
            st.wait_tick_accum += static_cast<double>(st.backlog_work);
            st.wait_samples += 1;
            continue;
        }

        // Scaffolding/shoring dependency must precede restoration completion
        if (st.shoring_ready < 4 && st.material_stock >= 2 && st.skill_hours >= 2) {
            st.shoring_ready += 2;
        }
        if (in_d7) {
            st.shoring_ready = std::max<std::int64_t>(1, st.shoring_ready - 1);
        }

        // Gamma-distributed work duration modulates throughput
        const double dur = std::max(0.4, g.next_gamma(2.2, 0.5));
        double skill_apply_eff = has_apprentice ? 0.65 : 1.00;
        if (pol == PolicyId::Pol5GuildMasterRotation) {
            skill_apply_eff *= 1.06;
        }

        std::int64_t max_work = static_cast<std::int64_t>(
            std::llround((8.0 * cap_mult * funding_mult) / dur));
        if (has_apprentice) {
            // Masters divert workshop hours to apprentice instruction
            max_work = static_cast<std::int64_t>(std::llround(static_cast<double>(max_work) * 0.54));
        }
        if (pol == PolicyId::Pol4VulnerabilityTriage && idx < 10) {
            max_work = static_cast<std::int64_t>(std::llround(static_cast<double>(max_work) * 1.22));
        } else if (pol == PolicyId::Pol4VulnerabilityTriage && idx >= 20) {
            max_work = static_cast<std::int64_t>(std::llround(static_cast<double>(max_work) * 0.82));
        }

        const std::int64_t effective_mat =
            st.material_stock + (has_reserve ? std::min<std::int64_t>(st.reserve_stock, 4) : 0);
        const std::int64_t effective_skill = static_cast<std::int64_t>(
            std::floor(static_cast<double>(st.skill_hours) * skill_apply_eff));

        const std::int64_t done = std::max<std::int64_t>(
            0,
            std::min({st.backlog_work, max_work, effective_mat, effective_skill}));

        if (done > 0) {
            const std::int64_t mat_used = std::min(st.material_stock, done);
            const std::int64_t skill_used = std::min(st.skill_hours, done);
            const std::int64_t actual_done = std::min(mat_used, skill_used);

            st.backlog_work -= actual_done;
            st.completed_work_unit += actual_done;
            st.material_stock -= actual_done;
            st.consumed_material_unit += actual_done;
            st.skill_hours -= actual_done;
            st.applied_skill_hour_unit += actual_done;

            st.recovery_tick_accum += dur * static_cast<double>(actual_done);
            st.recovery_samples += static_cast<std::size_t>(actual_done);
        }

        st.wait_tick_accum += static_cast<double>(st.backlog_work);
        st.wait_samples += 1;
    }
}

} // namespace zunft
