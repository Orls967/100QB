#pragma once
#include "config.hpp"
#include <array>
#include <string>

namespace fed {

struct RoleSpec {
    int id;
    int group_id;
    const char* code;
    const char* name;
    const char* group_name;
    const char* jobdesk;
    int64_t disclosure_w_fp;
    int64_t validation_w_fp;
    int64_t patch_w_fp;
    int64_t block_w_fp;
    int64_t deploy_w_fp;
};

struct EntitySpec {
    int id;
    std::string entity_id;
    int role_id;
    int ecosystem_id;
    std::string specialization;
    std::string jobdesk;
    int64_t capacity_fp;
    int64_t patch_skill_fp;
    int64_t trust_score_fp;
    int64_t exposure_weight_fp;
    int64_t response_speed_fp;
};

struct Registry {
    std::array<RoleSpec, NUM_ROLES> roles;
    std::array<EntitySpec, NUM_ENTITIES> entities;
    std::array<int, NUM_ROLES> role_usage{};
    std::array<int, NUM_ECOSYSTEMS> eco_counts{};

    bool validate(std::string& err) const;
};

const Registry& canonical_registry();

} // namespace fed
