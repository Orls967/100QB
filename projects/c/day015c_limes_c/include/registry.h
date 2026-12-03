#ifndef LM_REGISTRY_H
#define LM_REGISTRY_H

#include <stdbool.h>
#include <stdint.h>

#define LM_NUM_ENTITIES 680U
#define LM_NUM_ROLES 220U
#define LM_NUM_FAMILIES 22U
#define LM_ROLES_PER_FAMILY 10U
#define LM_NUM_ECOSYSTEMS 20U
#define LM_ENTITIES_PER_ECO 34U
#define LM_NUM_SCENARIOS 64800U
#define LM_EXPECTED_PAIRS 461720U
#define LM_NUM_STEPS 420U
#define LM_NUM_STAGES 110U
#define LM_MASTER_SEED 0x4C494D4553303135ULL

enum {
    LM_ACT_OFFER = 1U << 0,
    LM_ACT_DEPLOY = 1U << 1,
    LM_ACT_LEND = 1U << 2,
    LM_ACT_FIREBREAK = 1U << 3,
    LM_ACT_WATER = 1U << 4,
    LM_ACT_ROTATE = 1U << 5,
    LM_ACT_QUEUE = 1U << 6
};

typedef struct {
    uint8_t id;
    const char *code;
    const char *name;
    const char *metric_name;
    uint8_t priority_tier;
    int32_t fuel_moist_bp;
    int32_t decay_bp;
    int32_t hazard_bp;
    int32_t tank_cap_u;
    int32_t lend_bp;
    int32_t deploy_cost_bp;
    int32_t bench_target_bp;
} LmEcosystemSpec;

typedef struct {
    uint16_t id;
    uint8_t family_id;
    uint8_t tier;
    char code[8];
    char name[40];
    char jobdesk[72];
    uint16_t auth_cap_u;
    uint32_t action_mask;
} LmRoleSpec;

typedef struct {
    uint16_t id;
    uint16_t role_id;
    uint8_t eco_id;
    uint8_t sector_id;
    uint8_t fuel_cls;
    int32_t cap_offer_u;
    int32_t cap_demand_u;
    int32_t firebreak_bp;
    int32_t water_access_bp;
    int32_t tank_cap_u;
    int32_t deploy_ask_bp;
    int32_t burn_risk_bp;
} LmEntity;

typedef struct {
    LmEcosystemSpec ecos[LM_NUM_ECOSYSTEMS];
    LmRoleSpec roles[LM_NUM_ROLES];
    LmEntity entities[LM_NUM_ENTITIES];
    uint16_t role_counts[LM_NUM_ROLES];
    uint16_t eco_counts[LM_NUM_ECOSYSTEMS];
} LmRegistry;

void lm_registry_init(LmRegistry *reg, uint64_t master_seed);
bool lm_registry_audit(const LmRegistry *reg, uint16_t *unused_roles,
                       uint16_t *min_role_use, uint16_t *min_eco_cnt,
                       uint16_t *dup_jobdesks, uint16_t *bad_entities);
const LmEcosystemSpec *lm_get_ecosystem(const LmRegistry *reg, uint8_t eco_id);

#endif
