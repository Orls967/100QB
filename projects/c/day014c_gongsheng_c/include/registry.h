#ifndef GONGSHENG_REGISTRY_H
#define GONGSHENG_REGISTRY_H

#include <stdbool.h>
#include <stdint.h>

#define GS_NUM_ENTITIES 680
#define GS_NUM_ROLES 220
#define GS_NUM_FAMILIES 22
#define GS_ROLES_PER_FAMILY 10
#define GS_NUM_ECOSYSTEMS 20
#define GS_ENTITIES_PER_ECO 34
#define GS_NUM_STEPS 420
#define GS_NUM_STAGES 110
#define GS_NUM_CRITERIA 15
#define GS_NUM_SVGS 4370
#define GS_NUM_SAMPLES 60

#define GS_NUM_DISRUPTIONS 10
#define GS_NUM_HABS 9
#define GS_NUM_COSTS 5
#define GS_NUM_CAPACITIES 4
#define GS_NUM_CONTRACTS 4
#define GS_NUM_POLICIES 9
#define GS_NUM_SCENARIOS 64800
#define GS_EXPECTED_PAIRS 461720ULL
#define GS_BITMAP_WORDS 7225

#define GS_SE_FLOOR 1.0e-6

enum {
    GS_ACT_OFFER    = 1U << 0,
    GS_ACT_OCCUPY   = 1U << 1,
    GS_ACT_SUBLET   = 1U << 2,
    GS_ACT_INSPECT  = 1U << 3,
    GS_ACT_REPAIR   = 1U << 4,
    GS_ACT_MEDIATE  = 1U << 5,
    GS_ACT_RELOCATE = 1U << 6
};

typedef struct {
    uint16_t eco_id;
    const char *code;
    const char *name;
    uint8_t social_tier; /* 0=Commercial, 1=Mixed, 2=Priority/Vulnerable */
    int32_t hab_req_bp;
    int32_t decay_bp;
    int32_t void_bp;
    int32_t unit_cap_u;
    int32_t sublet_bp;
    int32_t rent_bp;
    int32_t bench_target_bp;
    const char *special_metric;
} GsEcosystemDef;

typedef struct {
    uint16_t role_id;
    uint8_t family_id;
    uint8_t tier;
    char name[48];
    char jobdesk[96];
    int32_t auth_cap_u;
    uint32_t action_mask;
} GsRole;

typedef struct {
    uint16_t entity_id;
    uint16_t role_id;
    uint16_t eco_id;
    uint8_t district_id;   /* 0..5 synthetic urban district */
    uint8_t unit_size_cls; /* 0..4 household/unit size */
    int32_t unit_offer_u;
    int32_t unit_demand_u;
    int32_t hab_quality_bp;
    int32_t sanit_bp;
    int32_t bldg_cap_u;
    int32_t rent_ask_bp;
} GsEntity;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t offer_mult_bp;
    int32_t damage_add_bp;
    int32_t evict_add_bp;
    int32_t cap_mult_bp;
    int32_t hab_pen_bp;
} GsDisruptionDef;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t hab_bp;
    int32_t sanit_bp;
} GsHabDef;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t rent_mult_bp;
    int32_t move_fee_bp;
} GsCostDef;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t cap_mult_bp;
} GsCapacityDef;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t permit_strict_bp;
    int32_t sublet_allow_bp;
} GsContractDef;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t cap_boost_bp;
    int32_t hab_boost_bp;
    int32_t rent_cap_bp;
    int32_t sublet_boost_bp;
    int32_t decay_red_bp;
    int32_t evict_mit_bp;
} GsPolicyDef;

typedef struct {
    const char *id;
    const char *description;
    const char *threshold;
} GsCriterionMeta;

typedef struct {
    GsRole roles[GS_NUM_ROLES];
    GsEntity entities[GS_NUM_ENTITIES];
    uint16_t role_usage[GS_NUM_ROLES];
    uint16_t eco_counts[GS_NUM_ECOSYSTEMS];
} GsRegistry;

extern const GsEcosystemDef k_ecosystems[GS_NUM_ECOSYSTEMS];
extern const GsDisruptionDef k_disruptions[GS_NUM_DISRUPTIONS];
extern const GsHabDef k_habs[GS_NUM_HABS];
extern const GsCostDef k_costs[GS_NUM_COSTS];
extern const GsCapacityDef k_capacities[GS_NUM_CAPACITIES];
extern const GsContractDef k_contracts[GS_NUM_CONTRACTS];
extern const GsPolicyDef k_policies[GS_NUM_POLICIES];
extern const GsCriterionMeta k_criteria_meta[GS_NUM_CRITERIA];

void gs_registry_init(GsRegistry *reg, uint64_t master_seed);
bool gs_registry_audit(const GsRegistry *reg, uint16_t *unused_roles, uint16_t *min_role_use,
                       uint16_t *min_eco_cnt, uint16_t *dup_jobdesks, uint16_t *bad_entities);

#endif
