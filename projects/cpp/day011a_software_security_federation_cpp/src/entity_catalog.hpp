#pragma once
#include "config.hpp"
#include <array>

namespace fed {

struct EntityCatalogEntry {
    int id;
    const char* entity_code;
    int ecosystem_id;
    int role_id;
    const char* component_name;
    int64_t base_capacity_fp;
    int64_t base_trust_fp;
    int64_t base_exposure_fp;
};

const std::array<EntityCatalogEntry, NUM_ENTITIES>& entity_catalog_256();

} // namespace fed
