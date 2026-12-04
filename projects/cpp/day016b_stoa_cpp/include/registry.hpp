#pragma once

#include "types.hpp"
#include <array>
#include <string>
#include <vector>

namespace stoa {

struct RoleDef {
    int32_t role_id = 0;
    int32_t family_id = 0;
    std::string code;
    std::string name;
    std::string jobdesk;
    std::string auth_scope;
    std::string allowed_action;
};

struct EcoDef {
    int32_t eco_id = 0;
    std::string code;
    std::string name;
    double base_capacity = 1.0;
    double base_wear_rate = 0.03;
    double zipf_alpha_offset = 0.0;
    double base_drift_rate = 0.02;
    double interlib_bias = 0.25;
    double benchmark_filled_target = 0.75;
    std::string primary_metric;
};

struct EntityDef {
    int32_t entity_id = 0;
    std::string code;
    int32_t role_id = 0;
    int32_t eco_id = 0;
    double capacity_weight = 1.0;
    double wear_sensitivity = 1.0;
    double catalog_reliability = 0.95;
    int32_t tier_affinity = 0;
};

struct RegistryAudit {
    int32_t total_entities = 0;
    int32_t total_roles = 0;
    int32_t total_ecosystems = 0;
    int32_t unused_roles = 0;
    int32_t min_role_count = 0;
    int32_t min_eco_entities = 0;
    int32_t max_eco_entities = 0;
    int32_t duplicate_jobdesks = 0;
    bool ok = false;
};

class Registry {
public:
    void build();
    RegistryAudit audit() const;

    const std::vector<RoleDef>& roles() const { return roles_; }
    const std::vector<EcoDef>& ecosystems() const { return ecosystems_; }
    const std::vector<EntityDef>& entities() const { return entities_; }

private:
    std::vector<RoleDef> roles_;
    std::vector<EcoDef> ecosystems_;
    std::vector<EntityDef> entities_;
};

} // namespace stoa
