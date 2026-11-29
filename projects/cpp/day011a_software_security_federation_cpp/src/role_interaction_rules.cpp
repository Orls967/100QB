#include "role_interaction_rules.hpp"
#include <algorithm>

namespace fed {

static std::array<std::array<RoleGroupRule, NUM_ROLE_GROUPS>, NUM_ROLE_GROUPS> build_group_rules() {
    std::array<std::array<RoleGroupRule, NUM_ROLE_GROUPS>, NUM_ROLE_GROUPS> rules{};
    for (int sg = 0; sg < NUM_ROLE_GROUPS; ++sg) {
        for (int dg = 0; dg < NUM_ROLE_GROUPS; ++dg) {
            InteractionType it = InteractionType::AdvisoryDigest;
            int64_t tg = 120;
            int64_t ag = 180;
            if (sg == 4 || dg == 4) {
                it = InteractionType::AdvisoryDigest;
                tg = 180;
                ag = 320;
            } else if (sg == 2 || dg == 2 || sg == 11) {
                it = InteractionType::AttestationSync;
                tg = 260;
                ag = 160;
            } else if (sg == 5 || dg == 5 || sg == 0) {
                it = InteractionType::CompatCheck;
                tg = 150;
                ag = 210;
            } else if (sg == 1 || sg == 7 || sg == 8) {
                it = InteractionType::QuarantineNotice;
                tg = 140;
                ag = 260;
            } else if (sg == 6 || sg == 9 || sg == 12) {
                it = InteractionType::RolloutAck;
                tg = 200;
                ag = 240;
            } else {
                it = InteractionType::PatchSignal;
                tg = 170;
                ag = 220;
            }
            rules[sg][dg] = {sg, dg, it, tg, ag};
        }
    }
    return rules;
}

const RoleGroupRule& lookup_role_group_rule(int src_group, int dst_group) {
    static const auto rules = build_group_rules();
    int sg = std::max(0, std::min(NUM_ROLE_GROUPS - 1, src_group));
    int dg = std::max(0, std::min(NUM_ROLE_GROUPS - 1, dst_group));
    return rules[sg][dg];
}

} // namespace fed
