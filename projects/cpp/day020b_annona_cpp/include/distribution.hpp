#pragma once

#include "ecosystems.hpp"
#include "pricing.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"
#include "stock.hpp"
#include <vector>

namespace annona::distribution {

struct EcoOrderState {
    int eco_id{0};
    int cluster_id{0};
    int unmet_smallholder{0};
    int unmet_wholesaler{0};
    int unmet_export{0};
    int init_unmet{0};
    int arriving{0};
    int fulfilled{0};
    int lapsed{0};
    int internal_transfer_in{0};
    int internal_transfer_out{0};
    double order_wait_ticks{0.0};
    double smallholder_wait_ticks{0.0};
    double grain_wait_ticks{0.0};
    double export_wait_ticks{0.0};

    int total_unmet() const noexcept {
        return unmet_smallholder + unmet_wholesaler + unmet_export;
    }
    int order_ledger_residual() const noexcept {
        return (init_unmet + arriving + internal_transfer_in) -
               (fulfilled + lapsed + internal_transfer_out + total_unmet());
    }
};

EcoOrderState init_order_state(int e, const registry::Registry& reg, scenarios::CapacityLevel cap) noexcept;

double dispatch_priority(
    scenarios::DistributionRule rule,
    const EcoOrderState& ord,
    const stock::EcoStockState& st,
    const pricing::EcoPriceState& ps,
    const ecosystems::EcoProfile& prof
) noexcept;

double compute_order_demand(
    int t,
    int e,
    const ecosystems::EcoProfile& prof,
    const pricing::EcoPriceState& ps,
    scenarios::DemandRegime dem,
    scenarios::Disruption dis,
    scenarios::Policy pol
) noexcept;

void distribute_to_members(
    rng::Xoshiro256pp& g,
    int t,
    const std::array<ecosystems::EcoProfile, registry::kNumEcosystems>& profs,
    std::vector<stock::EcoStockState>& stock_states,
    std::vector<EcoOrderState>& order_states,
    const std::vector<pricing::EcoPriceState>& price_states,
    const scenarios::ScenarioSpec& sc
) noexcept;

} // namespace annona::distribution
