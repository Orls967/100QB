#include "spoilage.hpp"

#include <cmath>

namespace annona::spoilage {

void apply_moisture_and_spoilage(
    rng::Xoshiro256pp& g,
    int t,
    const std::array<ecosystems::EcoProfile, registry::kNumEcosystems>& profs,
    std::vector<stock::EcoStockState>& states,
    const scenarios::ScenarioSpec& sc
) noexcept {
    for (int e = 0; e < registry::kNumEcosystems; ++e) {
        auto& st = states[e];
        if (st.buffer_stock <= 0) {
            continue;
        }
        const auto& prof = profs[e];
        double wb = g.weibull(prof.spoilage_weibull_k, prof.spoilage_scale);
        double rate = 1.0 / (wb + 18.0);

        if (sc.disruption == scenarios::Disruption::D8_MoistureSpoilage && t >= 420 && t < 630) {
            rate *= 1.85;
        }
        if ((sc.disruption == scenarios::Disruption::D3_PestOutbreak ||
             sc.disruption == scenarios::Disruption::D9_CompoundDroughtPest) &&
            t >= 180 && t < 220 && (st.cluster_id == 0 || st.cluster_id == 2)) {
            rate *= 2.25;
        }
        if (sc.policy == scenarios::Policy::POL_3_ExtraBufferStores ||
            sc.policy == scenarios::Policy::POL_8_BundlePol2Pol3) {
            rate *= 0.78;
        }

        int spoiled = static_cast<int>(std::floor(static_cast<double>(st.buffer_stock) * rate));
        if (spoiled > st.buffer_stock) {
            spoiled = st.buffer_stock;
        }
        if (spoiled > 0) {
            st.buffer_stock -= spoiled;
            st.spoiled_stock += spoiled;
        }
    }
}

double compute_moisture_risk_index(int t, int cluster_id, scenarios::Disruption dis) noexcept {
    int season_tick = t % registry::kSeasonLength;
    double base_humidity = 0.48 + 0.14 * std::sin(2.0 * 3.141592653589793 * static_cast<double>(season_tick) / static_cast<double>(registry::kSeasonLength));
    double cluster_offset = 0.03 * static_cast<double>(cluster_id % 4);
    double idx = base_humidity + cluster_offset;
    if (dis == scenarios::Disruption::D8_MoistureSpoilage && t >= 420 && t < 630) {
        idx *= 1.55;
    }
    if (dis == scenarios::Disruption::D6_FloodRoadCut && t >= 300 && t < 330 && (cluster_id == 1 || cluster_id == 8)) {
        idx *= 1.30;
    }
    if (idx > 1.50) {
        idx = 1.50;
    }
    return std::round(idx * 10000.0) / 10000.0;
}

double estimate_expected_shelf_life(const ecosystems::EcoProfile& prof, double moisture_idx) noexcept {
    if (moisture_idx <= 0.0) {
        moisture_idx = 0.1;
    }
    double gamma_approx = 1.0 - 0.15 * (prof.spoilage_weibull_k - 1.0);
    if (gamma_approx < 0.5) {
        gamma_approx = 0.5;
    }
    double life = (prof.spoilage_scale * gamma_approx) / (0.65 + moisture_idx);
    return std::round(life * 10000.0) / 10000.0;
}

} // namespace annona::spoilage
