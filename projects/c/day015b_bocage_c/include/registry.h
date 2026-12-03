#ifndef BC_REGISTRY_H
#define BC_REGISTRY_H

#include <stdbool.h>
#include <stdint.h>

#define BC_NUM_ENTITIES 680U
#define BC_NUM_ROLES 220U
#define BC_NUM_FAMILIES 22U
#define BC_ROLES_PER_FAMILY 10U
#define BC_NUM_ECOSYSTEMS 20U
#define BC_ENTITIES_PER_ECO 34U
#define BC_NUM_SCENARIOS 64800U
#define BC_EXPECTED_PAIRS 461720U
#define BC_NUM_STEPS 420U
#define BC_NUM_STAGES 110U
#define BC_MASTER_SEED 0x424F434147453135ULL

enum {
    BC_ACT_OFFER = 1U << 0,
    BC_ACT_POLLINATE = 1U << 1,
    BC_ACT_RELOCATE = 1U << 2,
    BC_ACT_INSPECT = 1U << 3,
    BC_ACT_SHELTER = 1U << 4,
    BC_ACT_CORRIDOR = 1U << 5,
    BC_ACT_QUEUE = 1U << 6
};

typedef struct {
    uint8_t id;
    const char *code;
    const char *name;
    const char *metric_name;
    uint8_t priority_tier;
    int32_t bloom_overlap_bp;
    int32_t decay_bp;
    int32_t pest_risk_bp;
    int32_t hive_cap_u;
    int32_t reloc_bp;
    int32_t lease_bp;
    int32_t bench_target_bp;
} BcEcosystemSpec;

typedef struct {
    uint16_t id;
    uint8_t family_id;
    uint8_t tier;
    char code[8];
    char name[40];
    char jobdesk[72];
    uint16_t auth_cap_u;
    uint32_t action_mask;
} BcRoleSpec;

typedef struct {
    uint16_t id;
    uint16_t role_id;
    uint8_t eco_id;
    uint8_t zone_id;
    uint8_t crop_cls;
    int32_t service_offer_u;
    int32_t service_demand_u;
    int32_t bloom_phase_bp;
    int32_t forage_cap_bp;
    int32_t hive_cap_u;
    int32_t lease_ask_bp;
    int32_t nectar_value_bp;
} BcEntity;

typedef struct {
    BcEcosystemSpec ecos[BC_NUM_ECOSYSTEMS];
    BcRoleSpec roles[BC_NUM_ROLES];
    BcEntity entities[BC_NUM_ENTITIES];
    uint16_t role_counts[BC_NUM_ROLES];
    uint16_t eco_counts[BC_NUM_ECOSYSTEMS];
} BcRegistry;

void bc_registry_init(BcRegistry *reg, uint64_t master_seed);
bool bc_registry_audit(const BcRegistry *reg, uint16_t *unused_roles,
                       uint16_t *min_role_use, uint16_t *min_eco_cnt,
                       uint16_t *dup_jobdesks, uint16_t *bad_entities);
const BcEcosystemSpec *bc_get_ecosystem(const BcRegistry *reg, uint8_t eco_id);

#endif
