#include "permit_clearing.h"

#include <math.h>
#include <string.h>

void sy_analyze_permit_clearing(const SyRegistry *reg,
                                SyPermitClearingReport *out) {
    memset(out, 0, sizeof(*out));

    for (uint16_t f = 0; f < SY_NUM_FAMILIES; ++f) {
        out->families[f].family_id = f;
        for (uint16_t t = 0; t < SY_ROLES_PER_FAMILY; ++t) {
            uint16_t rid = (uint16_t)(f * SY_ROLES_PER_FAMILY + t);
            out->families[f].total_auth_ph += reg->roles[rid].auth_ph;
            out->families[f].mean_strict_bp += (double)reg->roles[rid].quality_strict_bp;
        }
        out->families[f].mean_strict_bp /= (double)SY_ROLES_PER_FAMILY;
        out->basin_total_auth_ph += out->families[f].total_auth_ph;
        out->mean_strictness_bp += out->families[f].mean_strict_bp;
    }
    out->mean_strictness_bp /= (double)SY_NUM_FAMILIES;

    for (uint32_t e = 0; e < SY_NUM_ENTITIES; ++e) {
        uint16_t rid = reg->entities[e].role_id;
        uint16_t fid = reg->roles[rid].family_id;
        if (fid < SY_NUM_FAMILIES) {
            out->families[fid].entity_count++;
            out->total_entities_checked++;
        }
    }

    for (uint16_t f = 0; f < SY_NUM_FAMILIES; ++f) {
        out->families[f].auth_per_entity =
            (out->families[f].entity_count > 0U)
                ? ((double)out->families[f].total_auth_ph / (double)out->families[f].entity_count)
                : 0.0;
    }
}

bool sy_verify_permit_clearing_invariants(const SyPermitClearingReport *rep) {
    if (rep->total_entities_checked != SY_NUM_ENTITIES) return false;
    if (rep->basin_total_auth_ph <= 0) return false;
    for (uint16_t f = 0; f < SY_NUM_FAMILIES; ++f) {
        if (rep->families[f].entity_count == 0U) return false;
        if (!isfinite(rep->families[f].mean_strict_bp) ||
            !isfinite(rep->families[f].auth_per_entity)) {
            return false;
        }
    }
    return isfinite(rep->mean_strictness_bp);
}
