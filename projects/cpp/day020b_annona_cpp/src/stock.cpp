#include "stock.hpp"

#include <cmath>

namespace annona::stock {

EcoStockState init_stock_state(int e, const registry::Registry& reg, scenarios::CapacityLevel cap, scenarios::Policy pol) noexcept {
    const auto& meta = reg.ecosystems[e];
    double mult = scenarios::capacity_multiplier(cap);
    int st_cap = static_cast<int>(std::llround(static_cast<double>(meta.base_storage) * mult));
    int init_buf = static_cast<int>(std::llround(static_cast<double>(meta.base_buffer_stock) * mult));

    if (pol == scenarios::Policy::POL_3_ExtraBufferStores || pol == scenarios::Policy::POL_8_BundlePol2Pol3) {
        st_cap = static_cast<int>(std::llround(static_cast<double>(st_cap) * 1.25));
        init_buf = static_cast<int>(std::llround(static_cast<double>(init_buf) * 1.20));
    }
    if (pol == scenarios::Policy::POL_4_ExportDepotExpansion && meta.cluster_id == 3) {
        st_cap = static_cast<int>(std::llround(static_cast<double>(st_cap) * 1.45));
    }
    if (st_cap < 8) {
        st_cap = 8;
    }
    if (init_buf > st_cap) {
        init_buf = st_cap / 2;
    }
    int init_free = st_cap - init_buf;
    if (init_free < 2) {
        init_free = 2;
    }

    EcoStockState s;
    s.eco_id = e;
    s.cluster_id = meta.cluster_id;
    s.storage_capacity = st_cap;
    s.buffer_stock = init_buf;
    s.init_buffer_stock = init_buf;
    s.free_storage = init_free;
    s.init_free_storage = init_free;
    return s;
}

void procure_and_hold_buffer(
    rng::Xoshiro256pp& g,
    int t,
    const std::array<ecosystems::EcoProfile, registry::kNumEcosystems>& profs,
    std::vector<EcoStockState>& states,
    const scenarios::ScenarioSpec& sc
) noexcept {
    int season_tick = t % registry::kSeasonLength;
    for (int e = 0; e < registry::kNumEcosystems; ++e) {
        auto& st = states[e];
        const auto& prof = profs[e];

        // Open storage units each tick up to storage capacity
        int open_units = st.storage_capacity / 3;
        if (open_units < 2) {
            open_units = 2;
        }
        st.opened_storage += open_units;
        st.free_storage += open_units;

        // Harvest procurement rate under HRV_0..HRV_4
        double yield = prof.harvest_yield_rate * 0.45;
        switch (sc.harvest) {
        case scenarios::HarvestRegime::HRV_0_LooseStable:
            yield *= 1.22;
            break;
        case scenarios::HarvestRegime::HRV_1_TightStable:
            yield *= 0.80;
            break;
        case scenarios::HarvestRegime::HRV_2_SeasonalHarvest:
            yield *= 1.0 + 0.35 * std::sin(2.0 * 3.141592653589793 * static_cast<double>(season_tick) / static_cast<double>(registry::kSeasonLength));
            break;
        case scenarios::HarvestRegime::HRV_3_HeavyTailCropFailure:
            if ((t * 19 + e * 13) % 53 == 0) {
                yield *= 0.40;
            }
            break;
        case scenarios::HarvestRegime::HRV_4_CorrelatedProducerFailure:
            if (st.cluster_id == (t / 105) % registry::kNumClusters) {
                yield *= 0.65;
            }
            break;
        }

        if (sc.disruption == scenarios::Disruption::D1_HarvestGlut && t >= 140 && t < 190) {
            yield *= 1.85;
        }
        if ((sc.disruption == scenarios::Disruption::D2_DroughtShortfall ||
             sc.disruption == scenarios::Disruption::D9_CompoundDroughtPest) && t >= 220 && t < 260) {
            yield *= 0.55;
        }

        double mult = 0.85 + 0.30 * g.gamma(2.2, 0.22);
        int proc = static_cast<int>(std::llround(yield * mult));
        if (proc < 0) {
            proc = 0;
        }
        int room = st.storage_capacity - st.buffer_stock;
        if (room < 0) {
            room = 0;
        }
        if (proc > room) {
            proc = room;
        }
        st.buffer_stock += proc;
        st.procured_stock += proc;
    }
}

} // namespace annona::stock
