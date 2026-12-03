#ifndef HS_REGISTRY_H
#define HS_REGISTRY_H

#include <stdbool.h>
#include <stdint.h>

#define HS_NUM_ENTITIES 680U
#define HS_NUM_ROLES 220U
#define HS_NUM_FAMILIES 22U
#define HS_ROLES_PER_FAMILY 10U
#define HS_NUM_ECOSYSTEMS 20U
#define HS_ENTITIES_PER_ECO 34U
#define HS_NUM_SCENARIOS 64800U
#define HS_EXPECTED_PAIRS 461720U
#define HS_NUM_STEPS 420U
#define HS_NUM_STAGES 110U
#define HS_MASTER_SEED 0x48414E5345303135ULL

enum {
    HS_ACT_OFFER = 1U << 0,
    HS_ACT_BERTH = 1U << 1,
    HS_ACT_DIVERT = 1U << 2,
    HS_ACT_PILOT = 1U << 3,
    HS_ACT_TUG = 1U << 4,
    HS_ACT_INSPECT = 1U << 5,
    HS_ACT_QUEUE = 1U << 6
};

typedef struct {
    uint8_t id;
    const char *code;
    const char *name;
    const char *metric_name;
    uint8_t priority_tier;
    int32_t draft_req_bp;
    int32_t decay_bp;
    int32_t closure_bp;
    int32_t slot_cap_u;
    int32_t divert_bp;
    int32_t tariff_bp;
    int32_t bench_target_bp;
} HsEcosystemSpec;

typedef struct {
    uint16_t id;
    uint8_t family_id;
    uint8_t tier;
    char code[8];
    char name[40];
    char jobdesk[72];
    uint16_t auth_cap_u;
    uint32_t action_mask;
} HsRoleSpec;

typedef struct {
    uint16_t id;
    uint16_t role_id;
    uint8_t eco_id;
    uint8_t basin_id;
    uint8_t vessel_cls;
    int32_t berth_offer_u;
    int32_t berth_demand_u;
    int32_t channel_depth_bp;
    int32_t crane_cap_bp;
    int32_t tug_cap_u;
    int32_t tariff_ask_bp;
    int32_t demurrage_bp;
} HsEntity;

typedef struct {
    HsEcosystemSpec ecos[HS_NUM_ECOSYSTEMS];
    HsRoleSpec roles[HS_NUM_ROLES];
    HsEntity entities[HS_NUM_ENTITIES];
    uint16_t role_counts[HS_NUM_ROLES];
    uint16_t eco_counts[HS_NUM_ECOSYSTEMS];
} HsRegistry;

void hs_registry_init(HsRegistry *reg, uint64_t master_seed);
bool hs_registry_audit(const HsRegistry *reg, uint16_t *unused_roles,
                       uint16_t *min_role_use, uint16_t *min_eco_cnt,
                       uint16_t *dup_jobdesks, uint16_t *bad_entities);
const HsEcosystemSpec *hs_get_ecosystem(const HsRegistry *reg, uint8_t eco_id);

#endif
