#pragma once
#include <cstddef>
#include <cstdint>

namespace agora {

struct MarketZoneSpec {
    const char* zone_code;
    const char* eco_group;
    std::size_t cluster_id;
    uint16_t stall_capacity;
    uint16_t canopy_slots;
    double base_fee_unit;
    double foot_traffic_index;
};

struct LaneCorridorSpec {
    const char* lane_id;
    std::size_t from_cluster;
    std::size_t to_cluster;
    double width_m;
    double weather_exposure;
    uint8_t patrol_posts;
};

struct PermitClassSpec {
    const char* permit_code;
    uint16_t validity_ticks;
    double renewal_fee_unit;
    double inspection_weight;
    bool night_eligible;
};

struct StageDescriptor {
    std::size_t stage_no;
    char group;
    const char* code;
    const char* artifact_hint;
};

bool VerifyAgoraCatalogs();
uint64_t CatalogChecksum();

} // namespace agora
