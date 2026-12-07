#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace komorebi {

inline constexpr size_t kNumEcosystems = 30;
inline constexpr size_t kEntitiesPerEcosystem = 34;

enum class EcoDomain : uint8_t {
    ChargingSite = 0,
    ChargerHardware = 1,
    GridSupply = 2,
    StorageSolar = 3,
    FleetDemand = 4,
    RoutingPricing = 5,
    OpsSupport = 6
};

struct EcosystemSpec {
    uint8_t id;
    const char* name;
    EcoDomain domain;
    double base_capacity;
    double arrival_weight;
    double load_weight;
    double siting_weight;
    const char* target_metric;
    double benchmark_target;
};

const std::array<EcosystemSpec, kNumEcosystems>& GetEcosystems();
double ComputeEcosystemBenchmark(size_t eco_idx, uint64_t seed);
bool VerifyEcosystemDiversity(const std::vector<double>& benchmarks, double& spread_out, double& sd_out);
double EcosystemFeederUtilization(size_t eco_idx, double active_load_kw, double cap_mult);
double EcosystemSitingHeadroom(size_t eco_idx, double queue_pressure, double cap_mult);
std::vector<double> ComputeAllEcosystemLoads(double base_demand_kw, double cap_mult, uint64_t seed);

}  // namespace komorebi
