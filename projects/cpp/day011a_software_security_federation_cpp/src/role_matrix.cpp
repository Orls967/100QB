#include "role_matrix.hpp"
#include "rng.hpp"
#include <sstream>

namespace fed {

RoleGroupEcoMatrix build_role_group_eco_matrix(const Registry& reg) {
    RoleGroupEcoMatrix mat;
    for (const auto& ent : reg.entities) {
        int g = reg.roles[ent.role_id].group_id;
        int e = ent.ecosystem_id;
        if (mat.entity_counts[g][e] == 0) {
            mat.active_cells += 1;
        }
        mat.entity_counts[g][e] += 1;
        mat.capacity_sum_fp[g][e] += ent.capacity_fp;
        mat.disc_weight_sum_fp[g][e] += reg.roles[ent.role_id].disclosure_w_fp;
        mat.patch_weight_sum_fp[g][e] += reg.roles[ent.role_id].patch_w_fp;
        mat.group_totals[g] += 1;
    }
    return mat;
}

std::string format_role_group_matrix_csv(const RoleGroupEcoMatrix& mat) {
    const auto& ecos = ecosystem_specs();
    std::ostringstream os;
    os << "group_id,total_entities";
    for (int e = 0; e < NUM_ECOSYSTEMS; ++e) {
        os << "," << ecos[e].code << "_cnt";
    }
    os << ",active_ecosystems\n";

    for (int g = 0; g < NUM_ROLE_GROUPS; ++g) {
        int active = 0;
        os << g << "," << mat.group_totals[g];
        for (int e = 0; e < NUM_ECOSYSTEMS; ++e) {
            os << "," << mat.entity_counts[g][e];
            if (mat.entity_counts[g][e] > 0) active += 1;
        }
        os << "," << active << "\n";
    }
    return os.str();
}

std::string format_entity_specialization_audit_csv(const Registry& reg) {
    std::ostringstream os;
    os << "entity_id,role_code,group_id,ecosystem_id,capacity,patch_skill,trust_score,specialization\n";
    for (const auto& ent : reg.entities) {
        const auto& role = reg.roles[ent.role_id];
        os << ent.entity_id << "," << role.code << "," << role.group_id << ","
           << ent.ecosystem_id << "," << fmt_fp4(ent.capacity_fp) << ","
           << fmt_fp4(ent.patch_skill_fp) << "," << fmt_fp4(ent.trust_score_fp) << ",\""
           << ent.specialization << "\"\n";
    }
    return os.str();
}

} // namespace fed
