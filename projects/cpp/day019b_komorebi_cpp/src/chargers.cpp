#include "chargers.hpp"
#include "rng.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace komorebi {

const std::array<EcosystemSpec, kNumEcosystems>& GetEcosystems() {
    static const std::array<EcosystemSpec, kNumEcosystems> kEcos = {{
        {0, "HighwayHubs", EcoDomain::ChargingSite, 130.0, 1.35, 1.25, 1.20, "highway_wait_tick", 0.86},
        {1, "CityDepots", EcoDomain::ChargingSite, 120.0, 1.20, 1.15, 1.05, "city_turnover_rate", 0.82},
        {2, "HomeChargers", EcoDomain::ChargingSite, 145.0, 0.85, 0.75, 0.90, "home_offpeak_share", 0.88},
        {3, "FleetYards", EcoDomain::FleetDemand, 125.0, 1.15, 1.30, 1.10, "fleet_dispatch_readiness", 0.84},
        {4, "FastChargers", EcoDomain::ChargerHardware, 110.0, 1.30, 1.45, 1.25, "fast_bay_utilization", 0.79},
        {5, "SlowChargers", EcoDomain::ChargerHardware, 155.0, 0.75, 0.65, 0.85, "overnight_fill_rate", 0.90},
        {6, "BatterySwapStations", EcoDomain::ChargerHardware, 90.0, 1.10, 0.95, 1.15, "swap_cycle_rate", 0.81},
        {7, "SubstationFeeders", EcoDomain::GridSupply, 140.0, 0.90, 1.50, 0.80, "feeder_headroom_margin", 0.77},
        {8, "SolarCanopies", EcoDomain::StorageSolar, 105.0, 0.70, 1.10, 0.95, "solar_peak_offset", 0.74},
        {9, "GridStorage", EcoDomain::StorageSolar, 115.0, 0.80, 1.35, 1.10, "storage_curtail_avoided", 0.83},
        {10, "TariffDesks", EcoDomain::RoutingPricing, 95.0, 0.95, 1.15, 0.75, "tariff_response_elasticity", 0.76},
        {11, "ParkingLots", EcoDomain::ChargingSite, 135.0, 1.00, 0.85, 1.05, "lot_dwell_efficiency", 0.80},
        {12, "RestAreas", EcoDomain::ChargingSite, 100.0, 1.25, 1.15, 1.20, "corridor_throughput", 0.85},
        {13, "TruckStops", EcoDomain::FleetDemand, 112.0, 1.20, 1.40, 1.15, "heavy_bay_uptime", 0.78},
        {14, "TaxiPools", EcoDomain::FleetDemand, 98.0, 1.30, 1.10, 0.95, "shift_turnaround_rate", 0.83},
        {15, "BusDepots", EcoDomain::FleetDemand, 128.0, 1.05, 1.45, 1.00, "overnight_schedule_fit", 0.87},
        {16, "DeliveryFleets", EcoDomain::FleetDemand, 118.0, 1.15, 1.25, 1.05, "route_readiness_pct", 0.84},
        {17, "RideShareHubs", EcoDomain::FleetDemand, 108.0, 1.25, 1.05, 1.10, "midday_topup_ratio", 0.80},
        {18, "ApartmentGarages", EcoDomain::ChargingSite, 132.0, 0.90, 0.80, 0.95, "resident_access_share", 0.82},
        {19, "WorkplaceChargers", EcoDomain::ChargingSite, 122.0, 0.95, 0.90, 1.00, "daytime_solar_match", 0.85},
        {20, "MallChargers", EcoDomain::ChargingSite, 116.0, 1.05, 0.95, 1.05, "retail_bay_turnover", 0.79},
        {21, "RouteApps", EcoDomain::RoutingPricing, 140.0, 1.10, 0.90, 1.15, "queue_diversion_gain", 0.86},
        {22, "PaymentGateways", EcoDomain::OpsSupport, 150.0, 1.00, 0.55, 0.70, "session_auth_success", 0.94},
        {23, "MaintenanceCrews", EcoDomain::OpsSupport, 88.0, 0.85, 0.95, 1.30, "mttr_recovery_index", 0.81},
        {24, "PermitOffices", EcoDomain::OpsSupport, 76.0, 0.75, 0.85, 1.35, "siting_approval_speed", 0.73},
        {25, "UtilityOperators", EcoDomain::GridSupply, 136.0, 0.85, 1.45, 1.15, "grid_curtailment_ratio", 0.78},
        {26, "WeatherSensors", EcoDomain::OpsSupport, 124.0, 0.70, 1.00, 0.85, "solar_forecast_skill", 0.85},
        {27, "PriceSignals", EcoDomain::RoutingPricing, 118.0, 1.05, 1.25, 0.90, "peak_shift_ratio", 0.80},
        {28, "FundingPrograms", EcoDomain::OpsSupport, 102.0, 0.80, 0.95, 1.40, "grant_siting_leverage", 0.82},
        {29, "TrafficCounters", EcoDomain::RoutingPricing, 126.0, 1.20, 0.85, 1.10, "corridor_flow_accuracy", 0.88}
    }};
    return kEcos;
}

double ComputeEcosystemBenchmark(size_t eco_idx, uint64_t seed) {
    const auto& ecos = GetEcosystems();
    const auto& eco = ecos[eco_idx % kNumEcosystems];
    Xoshiro256Pp rng(seed ^ (static_cast<uint64_t>(eco_idx) << 16));
    const double arr = static_cast<double>(rng.SamplePoisson(7.5 + eco.arrival_weight * 4.0));
    const double charge_gamma = rng.SampleGamma(2.4 + eco.load_weight, 1.15);
    const double balk_beta = rng.SampleBeta(2.1 + eco.siting_weight * 1.8, 2.3);
    const double outage_wb = rng.SampleWeibull(1.7 + eco.siting_weight * 0.25, 1.3);
    const double dom_adj = (eco.domain == EcoDomain::GridSupply) ? -0.025
                         : (eco.domain == EcoDomain::StorageSolar) ? 0.035
                         : (eco.domain == EcoDomain::OpsSupport) ? 0.02
                         : 0.01;
    const double score = (eco.benchmark_target * 0.50)
                       + (balk_beta * 0.25)
                       + (eco.base_capacity / (eco.base_capacity + arr * 2.4 + charge_gamma + outage_wb)) * 0.25
                       + dom_adj;
    return std::clamp(score, 0.10, 0.99);
}

bool VerifyEcosystemDiversity(const std::vector<double>& benchmarks, double& spread_out, double& sd_out) {
    if (benchmarks.size() != kNumEcosystems) {
        spread_out = 0.0;
        sd_out = 0.0;
        return false;
    }
    double mn = std::numeric_limits<double>::infinity();
    double mx = -std::numeric_limits<double>::infinity();
    double sum = 0.0;
    for (double v : benchmarks) {
        if (!std::isfinite(v)) {
            spread_out = 0.0;
            sd_out = 0.0;
            return false;
        }
        mn = std::min(mn, v);
        mx = std::max(mx, v);
        sum += v;
    }
    const double mean = sum / static_cast<double>(kNumEcosystems);
    double var = 0.0;
    for (double v : benchmarks) {
        const double d = v - mean;
        var += d * d;
    }
    sd_out = std::sqrt(var / static_cast<double>(kNumEcosystems));
    spread_out = mx - mn;
    return spread_out > 0.05 && sd_out > 0.01;
}

double EcosystemFeederUtilization(size_t eco_idx, double active_load_kw, double cap_mult) {
    const auto& ecos = GetEcosystems();
    const auto& eco = ecos[eco_idx % kNumEcosystems];
    const double cap = std::max(1.0, eco.base_capacity * cap_mult);
    const double weighted_load = active_load_kw * eco.load_weight;
    return std::clamp(weighted_load / cap, 0.01, 2.50);
}

double EcosystemSitingHeadroom(size_t eco_idx, double queue_pressure, double cap_mult) {
    const auto& ecos = GetEcosystems();
    const auto& eco = ecos[eco_idx % kNumEcosystems];
    const double supply = std::max(1.0, eco.base_capacity * cap_mult * eco.siting_weight);
    const double ratio = (supply - queue_pressure * eco.arrival_weight) / supply;
    return std::clamp(ratio, -1.0, 1.0);
}

std::vector<double> ComputeAllEcosystemLoads(double base_demand_kw, double cap_mult, uint64_t seed) {
    std::vector<double> out;
    out.reserve(kNumEcosystems);
    for (size_t i = 0; i < kNumEcosystems; ++i) {
        Xoshiro256Pp rng(seed ^ (static_cast<uint64_t>(i) * 0x9e3779b97f4a7c15ULL));
        const double jitter = 0.90 + 0.20 * rng.NextF64();
        out.push_back(EcosystemFeederUtilization(i, base_demand_kw * jitter, cap_mult));
    }
    return out;
}

}  // namespace komorebi
