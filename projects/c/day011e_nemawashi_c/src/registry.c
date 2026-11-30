#include "registry.h"
#include "roles_catalog.h"
#include "rng.h"
#include <stdio.h>
#include <string.h>

void build_entities_680(EntitySpec out[NUM_ENTITIES]) {
    static const char *OP_STATES[4] = {"READY", "BUFFERED", "HIGH_UTIL", "AUDIT_WATCH"};
    for (int i = 0; i < NUM_ENTITIES; i++) {
        int eco_id = i / ENTITIES_PER_ECO;
        int role_idx = i % NUM_ROLES; /* 0..19 used 4x, 20..219 used 3x => 80+600=680 */
        const EcosystemConfig *eco = &ECOSYSTEMS[eco_id];
        const RoleSpec *role = &ROLES_220[role_idx];

        Xoshiro256 rng;
        xoshiro256_seed(&rng, derive_entity_seed(MASTER_SEED, (uint32_t)i));

        int32_t cap = (eco->capacity_base * 10) / ENTITIES_PER_ECO + xoshiro_range_i32(&rng, -350, 750);
        if (cap < 800) {
            cap = 800;
        }
        int32_t cost = eco->base_coord_cost + xoshiro_range_i32(&rng, -18, 28) + role->cap_tier * 4;
        int32_t tol = eco->base_reject_thresh_ppm + xoshiro_range_i32(&rng, -320, 420);
        if (tol < 700) {
            tol = 700;
        }
        int32_t stock = xoshiro_range_i32(&rng, 1200, 5800);

        EntitySpec *e = &out[i];
        e->ent_idx = i;
        snprintf(e->entity_id, sizeof(e->entity_id), "ENT_%03d", i);
        e->role_idx = role_idx;
        e->role_id = role->role_id;
        e->eco_id = eco_id;
        e->eco_code = eco->code;
        e->capacity_units = cap;
        e->unit_cost = cost;
        e->qual_tol_ppm = tol;
        e->init_stock = stock;
        e->op_state = OP_STATES[(i + role->family_idx) % 4];
    }
}

RegistryAudit audit_entities_680(const EntitySpec ents[NUM_ENTITIES]) {
    int role_cnt[NUM_ROLES];
    int eco_cnt[NUM_ECOSYSTEMS];
    memset(role_cnt, 0, sizeof(role_cnt));
    memset(eco_cnt, 0, sizeof(eco_cnt));

    for (int i = 0; i < NUM_ENTITIES; i++) {
        if (ents[i].role_idx >= 0 && ents[i].role_idx < NUM_ROLES) {
            role_cnt[ents[i].role_idx]++;
        }
        if (ents[i].eco_id >= 0 && ents[i].eco_id < NUM_ECOSYSTEMS) {
            eco_cnt[ents[i].eco_id]++;
        }
    }

    int unused = 0, min_r = 999999, max_r = 0;
    for (int r = 0; r < NUM_ROLES; r++) {
        if (role_cnt[r] == 0) {
            unused++;
        }
        if (role_cnt[r] < min_r) min_r = role_cnt[r];
        if (role_cnt[r] > max_r) max_r = role_cnt[r];
    }

    int eco_min = 999999, eco_max = 0;
    for (int e = 0; e < NUM_ECOSYSTEMS; e++) {
        if (eco_cnt[e] < eco_min) eco_min = eco_cnt[e];
        if (eco_cnt[e] > eco_max) eco_max = eco_cnt[e];
    }

    RegistryAudit a;
    a.num_entities = NUM_ENTITIES;
    a.num_roles = NUM_ROLES;
    a.unused_roles = unused;
    a.min_ent_per_role = min_r;
    a.max_ent_per_role = max_r;
    a.eco_min = eco_min;
    a.eco_max = eco_max;
    a.ok = (unused == 0 && min_r >= MIN_ENTITIES_PER_ROLE && eco_min == ENTITIES_PER_ECO && eco_max == ENTITIES_PER_ECO);
    return a;
}
