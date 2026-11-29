#pragma once
#include "config.hpp"
#include "interaction.hpp"
#include <array>

namespace fed {

struct RoleGroupRule {
    int src_group;
    int dst_group;
    InteractionType preferred_type;
    int64_t trust_gain_fp;
    int64_t awareness_gain_fp;
};

const RoleGroupRule& lookup_role_group_rule(int src_group, int dst_group);

} // namespace fed
