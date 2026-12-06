#include "decay.hpp"

#include <algorithm>
#include <cmath>

namespace zunft {

void step_heritage_decay(
    Xoshiro256Pp& g,
    std::size_t tick,
    std::vector<WorkshopState>& states,
    DisruptionProfile disruption,
    PolicyId pol) {
    const bool in_d3 = (disruption == DisruptionProfile::D3DamageSurge) &&
                       (tick >= 140 && tick < 180);
    const bool in_d6 = (disruption == DisruptionProfile::D6ClimateDecayWave) &&
                       (tick >= 210 && tick < 420);

    for (std::size_t e = 0; e < states.size(); ++e) {
        WorkshopState& st = states[e];
        double lam = 4.2 + 0.5 * static_cast<double>(e % 5);
        if (in_d3 && (st.cluster_id % 3 == 2)) {
            lam *= 2.10;
        }
        const std::int64_t new_dmg = static_cast<std::int64_t>(g.next_poisson(lam));
        st.backlog_work += new_dmg;
        st.newly_damaged_work_unit += new_dmg;

        // Deferred loss on unattended backlog
        double decay_rate = in_d6 ? 0.048 : 0.018;
        if (pol == PolicyId::Pol6ClimateVault) {
            decay_rate *= 0.62;
        } else if (pol == PolicyId::Pol4VulnerabilityTriage) {
            decay_rate *= 0.85;
        }
        const std::int64_t def_loss = std::min(
            st.backlog_work,
            static_cast<std::int64_t>(
                std::llround(static_cast<double>(st.backlog_work) * decay_rate)));
        st.backlog_work -= def_loss;
        st.deferred_loss_work_unit += def_loss;
    }
}

} // namespace zunft
