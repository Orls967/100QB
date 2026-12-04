#ifndef CURSUS_REGISTRY_H
#define CURSUS_REGISTRY_H

#include <stdint.h>

#define CR_NUM_ENTITIES   1020
#define CR_NUM_ROLES      330
#define CR_NUM_FAMILIES   22
#define CR_ROLES_PER_FAM  15
#define CR_NUM_ECOSYSTEMS 30
#define CR_ENT_PER_ECO    34
#define CR_NUM_CLUSTERS   12
#define CR_NUM_HUBS       6

typedef enum {
    CR_STAGE_ORIGIN = 0,
    CR_STAGE_CONSOLIDATION = 1,
    CR_STAGE_RELAY = 2,
    CR_STAGE_HANDOFF = 3
} cr_flow_stage_t;

typedef struct {
    int32_t role_idx;
    int32_t family_idx;
    int32_t member_idx;
    cr_flow_stage_t stage;
    char id[16];
    char family[16];
    char jobdesk[80];
    char authorization[48];
    char action[48];
} cr_role_t;

typedef struct {
    int32_t ent_idx;
    int32_t role_idx;
    int32_t eco_idx;
    int32_t cluster_idx;
    int32_t hub_idx;
    cr_flow_stage_t stage;
    int32_t capacity;
    int32_t relay_slot;
    double service_rate;
    double reliability;
    char id[16];
} cr_entity_t;

typedef struct {
    cr_role_t roles[CR_NUM_ROLES];
    cr_entity_t entities[CR_NUM_ENTITIES];
    int32_t role_usage[CR_NUM_ROLES];
    int32_t eco_counts[CR_NUM_ECOSYSTEMS];
    int32_t stage_counts[4];
} cr_registry_t;

void cr_registry_init(cr_registry_t *reg, uint64_t seed);
int cr_registry_validate(const cr_registry_t *reg, int *out_unused, int *out_min_role, int *out_dup_jobdesk, int *out_eco_min);
int cr_registry_write_csv(const char *out_dir, const cr_registry_t *reg);
const char *cr_ecosystem_name(int32_t eco_idx);
const char *cr_stage_name(cr_flow_stage_t st);

#endif
