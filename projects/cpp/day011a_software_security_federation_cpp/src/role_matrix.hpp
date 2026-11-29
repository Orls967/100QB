#pragma once
#include "config.hpp"
#include "registry.hpp"
#include <array>
#include <string>

namespace fed {

struct RoleGroupEcoMatrix {
    std::array<std::array<int, NUM_ECOSYSTEMS>, NUM_ROLE_GROUPS> entity_counts{};
    std::array<std::array<int64_t, NUM_ECOSYSTEMS>, NUM_ROLE_GROUPS> capacity_sum_fp{};
    std::array<std::array<int64_t, NUM_ECOSYSTEMS>, NUM_ROLE_GROUPS> disc_weight_sum_fp{};
    std::array<std::array<int64_t, NUM_ECOSYSTEMS>, NUM_ROLE_GROUPS> patch_weight_sum_fp{};
    std::array<int, NUM_ROLE_GROUPS> group_totals{};
    int active_cells = 0;
};

RoleGroupEcoMatrix build_role_group_eco_matrix(const Registry& reg);
std::string format_role_group_matrix_csv(const RoleGroupEcoMatrix& mat);
std::string format_entity_specialization_audit_csv(const Registry& reg);

} // namespace fed
