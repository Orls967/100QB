#include "pricing.hpp"

#include <cmath>

namespace annona::pricing {

void set_seasonal_price(
    int t,
    const std::array<ecosystems::EcoProfile, registry::kNumEcosystems>& profs,
    const std::vector<stock::EcoStockState>& stock_states,
    const std::vector<int>& unmet_orders,
    std::vector<EcoPriceState>& price_states,
    const scenarios::ScenarioSpec& sc
) noexcept {
    int season_tick = t % registry::kSeasonLength;
    for (int e = 0; e < registry::kNumEcosystems; ++e) {
        const auto& st = stock_states[e];
        const auto& prof = profs[e];
        auto& ps = price_states[e];

        double stock_ratio = static_cast<double>(st.buffer_stock + 1) / static_cast<double>(st.storage_capacity + 1);
        double demand_pressure = static_cast<double>(unmet_orders[e] + 1) / static_cast<double>(st.buffer_stock + 4);
        double seasonal_wave = 1.0 + 0.14 * std::sin(2.0 * 3.141592653589793 * static_cast<double>(season_tick) / static_cast<double>(registry::kSeasonLength));

        double price = prof.base_price * seasonal_wave * (0.75 + 0.55 * demand_pressure) / (0.65 + 0.55 * stock_ratio);

        if ((sc.disruption == scenarios::Disruption::D2_DroughtShortfall ||
             sc.disruption == scenarios::Disruption::D9_CompoundDroughtPest) && t >= 220 && t < 260) {
            price *= 1.48;
        }
        if (sc.disruption == scenarios::Disruption::D5_PriceCollapse && t >= 210 && t < 420) {
            price *= 0.58;
        }

        // Policy effects on seasonal price
        if (sc.policy == scenarios::Policy::POL_1_DynamicPricing) {
            // Dampen extremes toward base_price
            price = prof.base_price + 0.55 * (price - prof.base_price);
        }
        if (sc.policy == scenarios::Policy::POL_2_ScheduledBufferRelease ||
            sc.policy == scenarios::Policy::POL_8_BundlePol2Pol3) {
            // Scheduled release caps drought/scarcity price spikes
            double cap_p = prof.base_price * 1.18;
            if (price > cap_p) {
                price = cap_p;
            }
        }
        if (sc.policy == scenarios::Policy::POL_3_ExtraBufferStores) {
            price *= 0.94;
        }

        ps.current_price = price;
        if (price > ps.peak_price) {
            ps.peak_price = price;
        }
    }
}

double compute_price_volatility_band(const std::vector<EcoPriceState>& price_states) noexcept {
    if (price_states.empty()) {
        return 0.0;
    }
    double min_p = price_states[0].current_price;
    double max_p = price_states[0].current_price;
    double sum_p = 0.0;
    for (const auto& ps : price_states) {
        if (ps.current_price < min_p) min_p = ps.current_price;
        if (ps.current_price > max_p) max_p = ps.current_price;
        sum_p += ps.current_price;
    }
    double mean_p = sum_p / static_cast<double>(price_states.size());
    if (mean_p <= 0.0) {
        return 0.0;
    }
    return std::round(((max_p - min_p) / mean_p) * 10000.0) / 10000.0;
}

bool verify_buffer_price_damping(double base_price, double peak_baseline, double peak_pol2) noexcept {
    if (base_price <= 0.0 || peak_baseline <= 0.0) {
        return false;
    }
    return peak_pol2 <= peak_baseline && peak_pol2 <= base_price * 2.5;
}

} // namespace annona::pricing
