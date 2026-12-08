#pragma once

#include "ecosystems.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"
#include <vector>

namespace annona::stock {

struct EcoStockState {
    int eco_id{0};
    int cluster_id{0};
    int storage_capacity{0};
    int buffer_stock{0};
    int init_buffer_stock{0};
    int procured_stock{0};
    int distributed_stock{0};
    int spoiled_stock{0};

    int free_storage{0};
    int init_free_storage{0};
    int opened_storage{0};
    int used_storage{0};
    int idle_lost_storage{0};
    int no_show_idle_storage{0};
    int offseason_idle_storage{0};

    int stock_ledger_residual() const noexcept {
        return (init_buffer_stock + procured_stock) - (distributed_stock + spoiled_stock + buffer_stock);
    }
    int storage_ledger_residual() const noexcept {
        return (init_free_storage + opened_storage) - (used_storage + idle_lost_storage + free_storage);
    }
};

EcoStockState init_stock_state(int e, const registry::Registry& reg, scenarios::CapacityLevel cap, scenarios::Policy pol) noexcept;

void procure_and_hold_buffer(
    rng::Xoshiro256pp& g,
    int t,
    const std::array<ecosystems::EcoProfile, registry::kNumEcosystems>& profs,
    std::vector<EcoStockState>& states,
    const scenarios::ScenarioSpec& sc
) noexcept;

} // namespace annona::stock
