#ifndef DAY011E_REGISTRY_H
#define DAY011E_REGISTRY_H

#include "config.h"
#include <stdint.h>

typedef struct {
    int ent_idx;
    char entity_id[16];
    int role_idx;
    const char *role_id;
    int eco_id;
    const char *eco_code;
    int32_t capacity_units;
    int32_t unit_cost;
    int32_t qual_tol_ppm;
    int32_t init_stock;
    const char *op_state;
} EntitySpec;

typedef struct {
    int num_entities;
    int num_roles;
    int unused_roles;
    int min_ent_per_role;
    int max_ent_per_role;
    int eco_min;
    int eco_max;
    int ok;
} RegistryAudit;

void build_entities_680(EntitySpec out[NUM_ENTITIES]);
RegistryAudit audit_entities_680(const EntitySpec ents[NUM_ENTITIES]);

#endif
