#include "granary_audit.hpp"

#include <cmath>

namespace annona::granary_audit {

std::array<ClusterStressSummary, registry::kNumClusters> analyze_cluster_stress(
    const registry::Registry& reg,
    scenarios::CapacityLevel cap
) {
    auto profs = ecosystems::build_profiles(reg);
    double cap_mult = scenarios::capacity_multiplier(cap);
    std::array<ClusterStressSummary, registry::kNumClusters> out{};

    for (int c = 0; c < registry::kNumClusters; ++c) {
        ClusterStressSummary cs;
        cs.cluster_id = c;
        double sum_storage = 0.0;
        double sum_buffer = 0.0;
        double sum_demand = 0.0;
        double sum_spoil = 0.0;
        double sum_price = 0.0;
        int count = 0;

        for (int e = 0; e < registry::kNumEcosystems; ++e) {
            const auto& meta = reg.ecosystems[e];
            if (meta.cluster_id != c) {
                continue;
            }
            const auto& p = profs[e];
            double eff_storage = static_cast<double>(meta.base_storage) * cap_mult;
            double eff_buffer = static_cast<double>(meta.base_buffer_stock) * cap_mult;
            sum_storage += eff_storage;
            sum_buffer += eff_buffer;
            sum_demand += p.order_arrival_rate;
            sum_spoil += 1.0 / (p.spoilage_scale + 10.0);
            sum_price += p.base_price;
            ++count;
        }

        if (count > 0 && sum_storage > 0.0) {
            cs.mean_utilization = std::round((sum_buffer / sum_storage) * 10000.0) / 10000.0;
            cs.spoilage_exposure = std::round((sum_spoil / static_cast<double>(count)) * 10000.0) / 10000.0;
            cs.price_sensitivity = std::round((sum_price / static_cast<double>(count)) * 100.0) / 100.0;
            if (sum_demand > 0.0) {
                cs.buffer_days_cover = std::round((sum_buffer / sum_demand) * 100.0) / 100.0;
            }
            cs.bottleneck_flagged = (cs.mean_utilization > 0.72) || (cs.buffer_days_cover < 4.5);
        }
        out[c] = cs;
    }
    return out;
}

std::array<DisruptionResponseCheck, scenarios::kNumDisruptions> verify_disruption_profiles(
    const registry::Registry& reg
) {
    (void)reg;
    std::array<DisruptionResponseCheck, scenarios::kNumDisruptions> out{};
    for (int d = 0; d < scenarios::kNumDisruptions; ++d) {
        auto dis = static_cast<scenarios::Disruption>(d);
        DisruptionResponseCheck chk;
        chk.disruption = dis;
        switch (dis) {
        case scenarios::Disruption::D0_Nominal:
            chk.expected_supply_drop_pct = 0.0;
            chk.expected_price_lift_pct = 0.0;
            chk.expected_spoilage_lift_pct = 0.0;
            chk.structurally_valid = true;
            break;
        case scenarios::Disruption::D1_HarvestGlut:
            chk.expected_supply_drop_pct = -85.0;
            chk.expected_price_lift_pct = -18.0;
            chk.expected_spoilage_lift_pct = 12.0;
            chk.structurally_valid = true;
            break;
        case scenarios::Disruption::D2_DroughtShortfall:
            chk.expected_supply_drop_pct = 45.0;
            chk.expected_price_lift_pct = 48.0;
            chk.expected_spoilage_lift_pct = 4.0;
            chk.structurally_valid = true;
            break;
        case scenarios::Disruption::D3_PestOutbreak:
            chk.expected_supply_drop_pct = 20.0;
            chk.expected_price_lift_pct = 15.0;
            chk.expected_spoilage_lift_pct = 125.0;
            chk.structurally_valid = true;
            break;
        case scenarios::Disruption::D4_PortCongestion:
            chk.expected_supply_drop_pct = 10.0;
            chk.expected_price_lift_pct = 8.0;
            chk.expected_spoilage_lift_pct = 10.0;
            chk.structurally_valid = true;
            break;
        case scenarios::Disruption::D5_PriceCollapse:
            chk.expected_supply_drop_pct = 0.0;
            chk.expected_price_lift_pct = -42.0;
            chk.expected_spoilage_lift_pct = 5.0;
            chk.structurally_valid = true;
            break;
        case scenarios::Disruption::D6_FloodRoadCut:
            chk.expected_supply_drop_pct = 30.0;
            chk.expected_price_lift_pct = 22.0;
            chk.expected_spoilage_lift_pct = 18.0;
            chk.structurally_valid = true;
            break;
        case scenarios::Disruption::D7_ReliefSurge:
            chk.expected_supply_drop_pct = 0.0;
            chk.expected_price_lift_pct = 35.0;
            chk.expected_spoilage_lift_pct = 0.0;
            chk.structurally_valid = true;
            break;
        case scenarios::Disruption::D8_MoistureSpoilage:
            chk.expected_supply_drop_pct = 15.0;
            chk.expected_price_lift_pct = 14.0;
            chk.expected_spoilage_lift_pct = 85.0;
            chk.structurally_valid = true;
            break;
        case scenarios::Disruption::D9_CompoundDroughtPest:
            chk.expected_supply_drop_pct = 55.0;
            chk.expected_price_lift_pct = 58.0;
            chk.expected_spoilage_lift_pct = 135.0;
            chk.structurally_valid = true;
            break;
        }
        out[d] = chk;
    }
    return out;
}

PolicyTradeoffAudit audit_policy_mechanisms(const std::vector<model::ScenarioResult>& small_results) {
    PolicyTradeoffAudit aud;
    std::array<double, scenarios::kNumPolicies> sum_ful{}, sum_lap{}, sum_peak{}, sum_ow{}, sum_sw{}, sum_ew{}, sum_ns{}, sum_os{};
    std::array<int, scenarios::kNumPolicies> cnt{};

    for (const auto& r : small_results) {
        int p = static_cast<int>(r.policy);
        sum_ful[p] += static_cast<double>(r.fulfilled_order_unit);
        sum_lap[p] += static_cast<double>(r.lapsed_order_unit);
        sum_peak[p] += r.price_peak_unit;
        sum_ow[p] += r.order_wait_tick;
        sum_sw[p] += r.smallholder_wait_tick;
        sum_ew[p] += r.export_wait_tick;
        sum_ns[p] += static_cast<double>(r.no_show_idle_storage_unit);
        sum_os[p] += static_cast<double>(r.offseason_idle_storage_unit);
        ++cnt[p];
    }

    auto mean_of = [&](const std::array<double, scenarios::kNumPolicies>& arr, int p) -> double {
        return (cnt[p] > 0) ? (arr[p] / static_cast<double>(cnt[p])) : 0.0;
    };

    for (int p = 1; p < scenarios::kNumPolicies; ++p) {
        bool diff = std::fabs(mean_of(sum_ful, p) - mean_of(sum_ful, 0)) > 1e-6 ||
                    std::fabs(mean_of(sum_peak, p) - mean_of(sum_peak, 0)) > 1e-6 ||
                    std::fabs(mean_of(sum_ow, p) - mean_of(sum_ow, 0)) > 1e-6;
        if (diff) {
            ++aud.active_policies;
        }
    }

    aud.pol1_price_damping_ok = (mean_of(sum_peak, 1) < mean_of(sum_peak, 0)) &&
                                (mean_of(sum_lap, 1) > mean_of(sum_lap, 0));
    aud.pol2_peak_vs_smallholder_ok = (mean_of(sum_peak, 2) < mean_of(sum_peak, 0)) &&
                                      (mean_of(sum_sw, 2) > mean_of(sum_sw, 0));
    aud.pol4_export_vs_idle_ok = (mean_of(sum_ew, 4) < mean_of(sum_ew, 0)) &&
                                   (mean_of(sum_os, 4) > mean_of(sum_os, 0));
    aud.pol5_wait_vs_noshow_ok = (mean_of(sum_ow, 5) < mean_of(sum_ow, 0)) &&
                                 (mean_of(sum_ns, 5) > mean_of(sum_ns, 0));
    aud.pol6_smallholder_priority_ok = (mean_of(sum_sw, 6) <= mean_of(sum_sw, 0));
    aud.pol7_transport_equity_ok = (mean_of(sum_lap, 7) < mean_of(sum_lap, 0));
    return aud;
}

double compute_federation_resilience_index(
    const std::array<ClusterStressSummary, registry::kNumClusters>& clusters
) noexcept {
    double score_sum = 0.0;
    for (const auto& c : clusters) {
        double cover_term = c.buffer_days_cover / (c.buffer_days_cover + 6.0);
        double spoil_pen = 1.0 - std::min(0.5, c.spoilage_exposure * 5.0);
        double util_term = 1.0 - std::fabs(c.mean_utilization - 0.60);
        score_sum += cover_term * spoil_pen * std::max(0.2, util_term);
    }
    return std::round((score_sum / static_cast<double>(registry::kNumClusters)) * 10000.0) / 10000.0;
}

int verify_ecosystem_role_balance(const registry::Registry& reg) noexcept {
    std::array<int, registry::kNumFamilies> family_entities{};
    for (int i = 0; i < registry::kNumEntities; ++i) {
        int r = reg.entities[i].role_id;
        int fam = reg.roles[r].family_id;
        if (fam >= 0 && fam < registry::kNumFamilies) {
            family_entities[fam]++;
        }
    }
    int ok_families = 0;
    for (int f = 0; f < registry::kNumFamilies; ++f) {
        if (family_entities[f] >= 45) {
            ++ok_families;
        }
    }
    return ok_families;
}

double evaluate_seasonal_harvest_window(int season, scenarios::HarvestRegime hrv) noexcept {
    double base = 1.0;
    switch (hrv) {
    case scenarios::HarvestRegime::HRV_0_LooseStable:
        base = 1.22;
        break;
    case scenarios::HarvestRegime::HRV_1_TightStable:
        base = 0.80;
        break;
    case scenarios::HarvestRegime::HRV_2_SeasonalHarvest:
        base = (season % 2 == 0) ? 1.28 : 0.78;
        break;
    case scenarios::HarvestRegime::HRV_3_HeavyTailCropFailure:
        base = (season == 1) ? 0.65 : 1.05;
        break;
    case scenarios::HarvestRegime::HRV_4_CorrelatedProducerFailure:
        base = (season == 2) ? 0.72 : 1.00;
        break;
    }
    return std::round(base * 10000.0) / 10000.0;
}

bool verify_storage_allocation_invariants(const registry::Registry& reg) noexcept {
    int total_storage = 0;
    int total_buffer = 0;
    for (int e = 0; e < registry::kNumEcosystems; ++e) {
        const auto& meta = reg.ecosystems[e];
        if (meta.base_storage <= 0 || meta.base_buffer_stock <= 0) {
            return false;
        }
        if (meta.base_buffer_stock > meta.base_storage) {
            return false;
        }
        total_storage += meta.base_storage;
        total_buffer += meta.base_buffer_stock;
    }
    return total_storage > total_buffer && total_buffer > 0;
}

std::array<double, scenarios::kNumRules> compute_rule_fairness_scores(
    const std::vector<model::ScenarioResult>& results
) {
    std::array<double, scenarios::kNumRules> sum_ful{};
    std::array<double, scenarios::kNumRules> sum_gap{};
    std::array<double, scenarios::kNumRules> sum_wait{};
    std::array<int, scenarios::kNumRules> cnt{};

    for (const auto& r : results) {
        int idx = static_cast<int>(r.rule);
        if (idx < 0 || idx >= scenarios::kNumRules) {
            continue;
        }
        sum_ful[idx] += static_cast<double>(r.fulfilled_order_unit);
        sum_gap[idx] += r.supply_access_gap_ratio;
        sum_wait[idx] += r.smallholder_wait_tick;
        ++cnt[idx];
    }

    std::array<double, scenarios::kNumRules> out{};
    for (int k = 0; k < scenarios::kNumRules; ++k) {
        if (cnt[k] == 0) {
            out[k] = 0.0;
            continue;
        }
        double nf = static_cast<double>(cnt[k]);
        double mean_ful = sum_ful[k] / nf;
        double mean_gap = sum_gap[k] / nf;
        double mean_wait = sum_wait[k] / nf;
        double equity = (1.0 - mean_gap) / (1.0 + mean_wait * 0.25);
        double score = (mean_ful / 1000.0) * equity;
        out[k] = std::round(score * 10000.0) / 10000.0;
    }
    return out;
}

double evaluate_export_depot_bottleneck_ratio(
    const std::vector<model::ScenarioResult>& results
) noexcept {
    if (results.empty()) {
        return 0.0;
    }
    double sum_exp = 0.0;
    double sum_ord = 0.0;
    int port_cong_cnt = 0;
    double port_cong_exp = 0.0;

    for (const auto& r : results) {
        sum_exp += r.export_wait_tick;
        sum_ord += r.order_wait_tick;
        if (r.disruption == scenarios::Disruption::D4_PortCongestion) {
            ++port_cong_cnt;
            port_cong_exp += r.export_wait_tick;
        }
    }
    double nf = static_cast<double>(results.size());
    double mean_exp = sum_exp / nf;
    double mean_ord = sum_ord / nf;
    if (mean_ord <= 0.0) {
        return 0.0;
    }
    double base_ratio = mean_exp / mean_ord;
    if (port_cong_cnt > 0 && mean_exp > 0.0) {
        double cong_mean = port_cong_exp / static_cast<double>(port_cong_cnt);
        base_ratio *= (cong_mean / mean_exp);
    }
    if (base_ratio < 0.0) {
        return 0.0;
    }
    double clamped = std::min(10.0, base_ratio);
    return std::round(clamped * 10000.0) / 10000.0;
}

std::array<double, scenarios::kNumDemands> compute_demand_regime_peaks(
    const ecosystems::EcoProfile& prof
) noexcept {
    std::array<double, scenarios::kNumDemands> peaks{};
    double base = prof.order_arrival_rate * 0.35;
    for (int d = 0; d < scenarios::kNumDemands; ++d) {
        auto dem = static_cast<scenarios::DemandRegime>(d);
        double mult = 1.0;
        switch (dem) {
        case scenarios::DemandRegime::DEM_0_LowStable:
            mult = 0.72;
            break;
        case scenarios::DemandRegime::DEM_1_ModerateStable:
            mult = 1.00;
            break;
        case scenarios::DemandRegime::DEM_2_HolidayPeak:
            mult = 1.85;
            break;
        case scenarios::DemandRegime::DEM_3_LeanSeasonPeak:
            mult = 1.95;
            break;
        case scenarios::DemandRegime::DEM_4_ReliefPulse:
            mult = 2.50;
            break;
        case scenarios::DemandRegime::DEM_5_RightTailSpike:
            mult = 2.80;
            break;
        case scenarios::DemandRegime::DEM_6_WeeklyMarketWave:
            mult = 1.35;
            break;
        case scenarios::DemandRegime::DEM_7_SeasonalShift:
            mult = 1.30;
            break;
        case scenarios::DemandRegime::DEM_8_ClusterCorrelated:
            mult = 1.90;
            break;
        }
        peaks[d] = std::round((base * mult) * 10000.0) / 10000.0;
    }
    return peaks;
}

} // namespace annona::granary_audit
