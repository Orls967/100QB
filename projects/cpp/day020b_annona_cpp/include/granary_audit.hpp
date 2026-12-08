#pragma once

#include "ecosystems.hpp"
#include "model.hpp"
#include "registry.hpp"
#include "scenarios.hpp"
#include <array>
#include <string>
#include <vector>

namespace annona::granary_audit {

struct ClusterStressSummary {
    int cluster_id{0};
    double mean_utilization{0.0};
    double spoilage_exposure{0.0};
    double price_sensitivity{0.0};
    double buffer_days_cover{0.0};
    bool bottleneck_flagged{false};
};

struct DisruptionResponseCheck {
    scenarios::Disruption disruption{};
    double expected_supply_drop_pct{0.0};
    double expected_price_lift_pct{0.0};
    double expected_spoilage_lift_pct{0.0};
    bool structurally_valid{false};
};

struct PolicyTradeoffAudit {
    int active_policies{0};
    bool pol1_price_damping_ok{false};
    bool pol2_peak_vs_smallholder_ok{false};
    bool pol4_export_vs_idle_ok{false};
    bool pol5_wait_vs_noshow_ok{false};
    bool pol6_smallholder_priority_ok{false};
    bool pol7_transport_equity_ok{false};
};

std::array<ClusterStressSummary, registry::kNumClusters> analyze_cluster_stress(
    const registry::Registry& reg,
    scenarios::CapacityLevel cap
);

std::array<DisruptionResponseCheck, scenarios::kNumDisruptions> verify_disruption_profiles(
    const registry::Registry& reg
);

PolicyTradeoffAudit audit_policy_mechanisms(
    const std::vector<model::ScenarioResult>& small_results
);

double compute_federation_resilience_index(
    const std::array<ClusterStressSummary, registry::kNumClusters>& clusters
) noexcept;

int verify_ecosystem_role_balance(const registry::Registry& reg) noexcept;
double evaluate_seasonal_harvest_window(int season, scenarios::HarvestRegime hrv) noexcept;
bool verify_storage_allocation_invariants(const registry::Registry& reg) noexcept;
std::array<double, scenarios::kNumRules> compute_rule_fairness_scores(
    const std::vector<model::ScenarioResult>& results
);
double evaluate_export_depot_bottleneck_ratio(
    const std::vector<model::ScenarioResult>& results
) noexcept;
std::array<double, scenarios::kNumDemands> compute_demand_regime_peaks(
    const ecosystems::EcoProfile& prof
) noexcept;

} // namespace annona::granary_audit
