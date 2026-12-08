#include "distribution.hpp"

#include <algorithm>
#include <cmath>

namespace annona::distribution {

EcoOrderState init_order_state(int e, const registry::Registry& reg, scenarios::CapacityLevel cap) noexcept {
    const auto& meta = reg.ecosystems[e];
    double mult = scenarios::capacity_multiplier(cap);
    int init_s = 2 + (e % 3);
    int init_w = 2 + static_cast<int>(mult);
    int init_x = (meta.cluster_id == 3) ? 3 : 1;
    EcoOrderState o;
    o.eco_id = e;
    o.cluster_id = meta.cluster_id;
    o.unmet_smallholder = init_s;
    o.unmet_wholesaler = init_w;
    o.unmet_export = init_x;
    o.init_unmet = init_s + init_w + init_x;
    return o;
}

double dispatch_priority(
    scenarios::DistributionRule rule,
    const EcoOrderState& ord,
    const stock::EcoStockState& st,
    const pricing::EcoPriceState& ps,
    const ecosystems::EcoProfile& prof
) noexcept {
    double q = static_cast<double>(ord.total_unmet());
    double stk = static_cast<double>(st.buffer_stock);
    switch (rule) {
    case scenarios::DistributionRule::RULE_0_FirstCome:
        return 1.0 + 0.10 * q;
    case scenarios::DistributionRule::RULE_1_OldestOrderFirst:
        return 1.2 + 0.18 * (ord.order_wait_ticks / (q + 1.0));
    case scenarios::DistributionRule::RULE_2_StockAware:
        return 0.9 * (stk / static_cast<double>(st.storage_capacity + 1)) + 0.25;
    case scenarios::DistributionRule::RULE_3_FairShare:
        return 1.6 / (1.0 + 0.15 * static_cast<double>(ord.fulfilled % 10));
    case scenarios::DistributionRule::RULE_4_SmallholderPriority:
        return 1.1 + 0.45 * static_cast<double>(ord.unmet_smallholder);
    case scenarios::DistributionRule::RULE_5_AdaptivePrice:
        return 1.3 * (prof.base_price / (ps.current_price + 1.0)) + 0.05 * q;
    default:
        return 1.0;
    }
}

double compute_order_demand(
    int t,
    int e,
    const ecosystems::EcoProfile& prof,
    const pricing::EcoPriceState& ps,
    scenarios::DemandRegime dem,
    scenarios::Disruption dis,
    scenarios::Policy pol
) noexcept {
    double base = prof.order_arrival_rate * 0.35;
    int season_tick = t % registry::kSeasonLength;

    switch (dem) {
    case scenarios::DemandRegime::DEM_0_LowStable:
        base *= 0.72;
        break;
    case scenarios::DemandRegime::DEM_1_ModerateStable:
        base *= 1.00;
        break;
    case scenarios::DemandRegime::DEM_2_HolidayPeak:
        if (season_tick >= 160) {
            base *= 1.85;
        }
        break;
    case scenarios::DemandRegime::DEM_3_LeanSeasonPeak:
        if (season_tick >= 75 && season_tick < 130) {
            base *= 1.95;
        }
        break;
    case scenarios::DemandRegime::DEM_4_ReliefPulse:
        if (season_tick >= 100 && season_tick < 120) {
            base *= 2.50;
        }
        break;
    case scenarios::DemandRegime::DEM_5_RightTailSpike:
        if ((t * 17 + e * 11) % 47 == 0) {
            base *= 2.80;
        }
        break;
    case scenarios::DemandRegime::DEM_6_WeeklyMarketWave:
        base *= 1.0 + 0.35 * std::sin(2.0 * 3.141592653589793 * static_cast<double>(t % 7) / 7.0);
        break;
    case scenarios::DemandRegime::DEM_7_SeasonalShift: {
        int season = t / registry::kSeasonLength;
        if ((season % 2 == 0 && prof.cluster_id < 5) || (season % 2 == 1 && prof.cluster_id >= 5)) {
            base *= 1.30;
        } else {
            base *= 0.82;
        }
        break;
    }
    case scenarios::DemandRegime::DEM_8_ClusterCorrelated:
        if (prof.cluster_id == (t / 70) % registry::kNumClusters) {
            base *= 1.90;
        }
        break;
    }

    if (dis == scenarios::Disruption::D7_ReliefSurge && t >= 100 && t < 130) {
        base *= 2.25;
    }
    double price_rel = prof.base_price / (ps.current_price + 1.0);
    base *= std::clamp(price_rel, 0.65, 1.45);
    if (pol == scenarios::Policy::POL_5_PreOrderSystem) {
        base *= 1.05;
    }
    return base;
}

void distribute_to_members(
    rng::Xoshiro256pp& g,
    int t,
    const std::array<ecosystems::EcoProfile, registry::kNumEcosystems>& profs,
    std::vector<stock::EcoStockState>& stock_states,
    std::vector<EcoOrderState>& order_states,
    const std::vector<pricing::EcoPriceState>& price_states,
    const scenarios::ScenarioSpec& sc
) noexcept {
    int season_tick = t % registry::kSeasonLength;

    for (int e = 0; e < registry::kNumEcosystems; ++e) {
        auto& st = stock_states[e];
        auto& ord = order_states[e];
        const auto& ps = price_states[e];
        const auto& prof = profs[e];

        // 1. Order arrivals (Poisson)
        double lam = compute_order_demand(t, e, prof, ps, sc.demand, sc.disruption, sc.policy);
        int arr = g.poisson(lam);
        ord.arriving += arr;

        int arr_small = arr / 3;
        int arr_exp = (ord.cluster_id == 3) ? (arr / 2) : (arr / 5);
        int arr_whole = arr - arr_small - arr_exp;
        ord.unmet_smallholder += arr_small;
        ord.unmet_wholesaler += arr_whole;
        ord.unmet_export += arr_exp;

        // 2. Distribution capacity & priority
        double prio = dispatch_priority(sc.rule, ord, st, ps, prof);
        int dist_cap = std::min(st.buffer_stock, st.free_storage);
        if (sc.disruption == scenarios::Disruption::D4_PortCongestion &&
            t >= 210 && t < 420 && ord.cluster_id == 3) {
            dist_cap = dist_cap / 2;
        }
        if (sc.disruption == scenarios::Disruption::D6_FloodRoadCut &&
            t >= 300 && t < 330 && (ord.cluster_id == 1 || ord.cluster_id == 8)) {
            dist_cap = (dist_cap * 3) / 10;
        }
        if (sc.policy == scenarios::Policy::POL_4_ExportDepotExpansion && ord.cluster_id == 3) {
            dist_cap = std::min(st.buffer_stock, static_cast<int>(std::llround(static_cast<double>(dist_cap) * 1.35)));
        }
        if (sc.policy == scenarios::Policy::POL_5_PreOrderSystem) {
            dist_cap = std::min(st.buffer_stock, static_cast<int>(std::llround(static_cast<double>(dist_cap) * 1.30)));
        }
        if (prio > 1.7 && dist_cap > 1) {
            dist_cap = std::min(st.buffer_stock, dist_cap + 1);
        }
        if (dist_cap < 0) {
            dist_cap = 0;
        }

        // POL_5 reservation no-shows waste storage without fulfilling orders
        int no_show_storage = 0;
        if (sc.policy == scenarios::Policy::POL_5_PreOrderSystem && st.free_storage > 2) {
            no_show_storage = std::max(1, st.free_storage / 6);
            if (no_show_storage > st.free_storage) {
                no_show_storage = st.free_storage;
            }
            st.free_storage -= no_show_storage;
            st.idle_lost_storage += no_show_storage;
            st.no_show_idle_storage += no_show_storage;
        } else if (st.free_storage >= 10) {
            int base_ns = st.free_storage / 30;
            if (base_ns > 0) {
                st.free_storage -= base_ns;
                st.idle_lost_storage += base_ns;
                st.no_show_idle_storage += base_ns;
            }
        }

        int avail_to_fill = std::min(dist_cap, st.free_storage);
        int filled_total = 0;

        auto fill_bucket = [&](int& bucket, int limit) {
            int take = std::min(bucket, limit);
            bucket -= take;
            filled_total += take;
            return take;
        };

        int budget = avail_to_fill;
        if (sc.policy == scenarios::Policy::POL_6_SmallholderPriorityTrack) {
            budget -= fill_bucket(ord.unmet_smallholder, budget);
            budget -= fill_bucket(ord.unmet_export, budget);
            budget -= fill_bucket(ord.unmet_wholesaler, budget);
        } else if (sc.policy == scenarios::Policy::POL_2_ScheduledBufferRelease ||
                   sc.policy == scenarios::Policy::POL_8_BundlePol2Pol3) {
            // Scheduled release serves wholesalers/exports first, delaying smallholders
            budget -= fill_bucket(ord.unmet_wholesaler, budget);
            budget -= fill_bucket(ord.unmet_export, budget);
            int small_cap = std::max(0, budget / 3);
            budget -= fill_bucket(ord.unmet_smallholder, small_cap);
        } else if (sc.policy == scenarios::Policy::POL_4_ExportDepotExpansion && ord.cluster_id == 3) {
            budget -= fill_bucket(ord.unmet_export, budget);
            budget -= fill_bucket(ord.unmet_smallholder, budget);
            budget -= fill_bucket(ord.unmet_wholesaler, budget);
        } else {
            budget -= fill_bucket(ord.unmet_smallholder, budget);
            budget -= fill_bucket(ord.unmet_wholesaler, budget);
            budget -= fill_bucket(ord.unmet_export, budget);
        }

        ord.fulfilled += filled_total;
        st.buffer_stock -= filled_total;
        st.distributed_stock += filled_total;
        st.free_storage -= filled_total;
        st.used_storage += filled_total;

        // 3. Wait tick accounting
        double w_tot = static_cast<double>(ord.total_unmet());
        double wait_scale = (sc.policy == scenarios::Policy::POL_5_PreOrderSystem) ? 0.58 : 1.0;
        ord.order_wait_ticks += w_tot * wait_scale;
        ord.smallholder_wait_ticks += static_cast<double>(ord.unmet_smallholder);
        if (ord.cluster_id == 0) {
            ord.grain_wait_ticks += w_tot * wait_scale;
        }
        if (ord.cluster_id == 3) {
            double exp_scale = (sc.policy == scenarios::Policy::POL_4_ExportDepotExpansion) ? 0.68 : 1.0;
            ord.export_wait_ticks += static_cast<double>(ord.unmet_export) * exp_scale;
        }

        // 4. Order lapse via Beta(alpha, beta)
        double lapse_prob = g.beta(prof.lapse_alpha, prof.lapse_beta) * 0.14;
        if (sc.policy == scenarios::Policy::POL_1_DynamicPricing) {
            lapse_prob *= 1.32;
        }
        if (sc.policy == scenarios::Policy::POL_3_ExtraBufferStores ||
            sc.policy == scenarios::Policy::POL_8_BundlePol2Pol3) {
            lapse_prob *= 0.75;
        }
        if (sc.policy == scenarios::Policy::POL_7_TransportSubsidy) {
            lapse_prob *= (ord.cluster_id % 2 == 0) ? 0.62 : 0.88;
        }

        int l_s = std::min(ord.unmet_smallholder, static_cast<int>(std::floor(static_cast<double>(ord.unmet_smallholder) * lapse_prob)));
        int l_w = std::min(ord.unmet_wholesaler, static_cast<int>(std::floor(static_cast<double>(ord.unmet_wholesaler) * lapse_prob)));
        int l_x = std::min(ord.unmet_export, static_cast<int>(std::floor(static_cast<double>(ord.unmet_export) * lapse_prob)));
        ord.unmet_smallholder -= l_s;
        ord.unmet_wholesaler -= l_w;
        ord.unmet_export -= l_x;
        ord.lapsed += (l_s + l_w + l_x);

        // 5. Idle storage expiration above carry-over cap
        int carry_cap = st.storage_capacity / 4;
        if (st.free_storage > carry_cap) {
            int expired = st.free_storage - carry_cap;
            st.free_storage -= expired;
            st.idle_lost_storage += expired;
            if (season_tick < 60 || season_tick > 150 || st.cluster_id == 3) {
                st.offseason_idle_storage += expired;
            }
        }
    }

    // 6. Internal order transfers between congested and surplus stores (zero-sum)
    for (int e = 0; e < registry::kNumEcosystems - 1; ++e) {
        auto& src = order_states[e];
        auto& dst = order_states[e + 1];
        if (src.unmet_wholesaler > 5 && stock_states[e + 1].buffer_stock > 6) {
            int xfer = std::min(2, src.unmet_wholesaler - 4);
            if (xfer > 0) {
                src.unmet_wholesaler -= xfer;
                src.internal_transfer_out += xfer;
                dst.unmet_wholesaler += xfer;
                dst.internal_transfer_in += xfer;
            }
        }
    }
}

} // namespace annona::distribution
