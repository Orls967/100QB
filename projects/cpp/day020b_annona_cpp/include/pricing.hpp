#pragma once

#include "ecosystems.hpp"
#include "registry.hpp"
#include "scenarios.hpp"
#include "stock.hpp"
#include <vector>

namespace annona::pricing {

struct EcoPriceState {
    double current_price{100.0};
    double peak_price{100.0};
};

void set_seasonal_price(
    int t,
    const std::array<ecosystems::EcoProfile, registry::kNumEcosystems>& profs,
    const std::vector<stock::EcoStockState>& stock_states,
    const std::vector<int>& unmet_orders,
    std::vector<EcoPriceState>& price_states,
    const scenarios::ScenarioSpec& sc
) noexcept;

double compute_price_volatility_band(const std::vector<EcoPriceState>& price_states) noexcept;
bool verify_buffer_price_damping(double base_price, double peak_baseline, double peak_pol2) noexcept;

} // namespace annona::pricing
