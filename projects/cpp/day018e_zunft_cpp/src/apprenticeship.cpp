#include "apprenticeship.hpp"

#include <algorithm>
#include <cmath>

namespace zunft {

void TransferMasterSkill(
    Xoshiro256Pp& g,
    std::size_t tick,
    std::vector<WorkshopState>& states,
    SkillRegime skill_reg,
    CapacityLevel cap,
    DisruptionProfile disruption,
    PolicyId pol) {
    const double cap_mult = capacity_multiplier(cap);
    const bool in_d2 =
        (disruption == DisruptionProfile::D2MasterRetirementWave ||
         disruption == DisruptionProfile::D9CompoundShortageRetirement) &&
        (tick >= 180 && tick < 225);
    const bool in_d8 = (disruption == DisruptionProfile::D8MaterialSubstitution) &&
                       (tick >= 210 && tick < 290);

    double alpha = 4.0;
    double beta = 2.0;
    double lag_factor = 1.0;
    switch (skill_reg) {
        case SkillRegime::Skill0FastShortLag: alpha = 6.0; beta = 1.6; lag_factor = 1.25; break;
        case SkillRegime::Skill1Moderate: alpha = 4.2; beta = 2.2; lag_factor = 1.00; break;
        case SkillRegime::Skill2SlowTransfer: alpha = 2.5; beta = 3.5; lag_factor = 0.72; break;
        case SkillRegime::Skill3SingleKeyMaster: alpha = 3.0; beta = 2.8; lag_factor = 0.80; break;
        case SkillRegime::Skill4ClusterCorrelated: alpha = 3.4; beta = 2.5; lag_factor = 0.88; break;
    }

    const bool has_apprentice =
        (pol == PolicyId::Pol2ApprenticeExpansion || pol == PolicyId::Pol8ComboReserveApprentice);
    const bool has_rotation = (pol == PolicyId::Pol5GuildMasterRotation);

    for (std::size_t e = 0; e < states.size(); ++e) {
        WorkshopState& st = states[e];
        const double beta_succ = g.next_beta(alpha, beta);

        double base_train = (7.0 + static_cast<double>(e % 4) * 1.1) *
                            cap_mult * lag_factor * (0.65 + 0.65 * beta_succ);
        if (has_apprentice) {
            base_train *= 1.48;
            // POL_8 synergy: reserve materials let apprentices practice directly
            if (pol == PolicyId::Pol8ComboReserveApprentice && st.reserve_stock > 0) {
                base_train *= 1.14;
            }
        }
        if (in_d8) {
            base_train *= 0.82;
        }

        const std::int64_t trained = static_cast<std::int64_t>(
            std::max(0.0, std::llround(base_train) * 1.0));
        st.skill_hours += trained;
        st.trained_skill_hour_unit += trained;

        // Master retirement / departure risk
        double loss_rate = 0.025;
        if (skill_reg == SkillRegime::Skill3SingleKeyMaster && (e % 5 == 0)) {
            loss_rate += 0.04;
        }
        if (in_d2 && (st.cluster_id % 2 == 0)) {
            loss_rate += 0.14;
        }
        if (has_rotation) {
            // Guild rotation buffers single-guild retirement, at travel-hour cost
            loss_rate *= 0.72;
            st.travel_hour_unit += 2 + static_cast<std::int64_t>(e % 3);
        }

        const std::int64_t lost = std::min(
            st.skill_hours,
            static_cast<std::int64_t>(
                std::llround(static_cast<double>(st.skill_hours) * loss_rate)));
        st.skill_hours -= lost;
        st.lost_skill_hour_unit += lost;
    }
}

} // namespace zunft
