#ifndef SHAKKEI_REGISTRY_H
#define SHAKKEI_REGISTRY_H

#include <stdbool.h>
#include <stdint.h>

#define SH_NUM_ENTITIES 1360
#define SH_NUM_ROLES 440
#define SH_NUM_FAMILIES 40
#define SH_ROLES_PER_FAMILY 11
#define SH_NUM_ECOSYSTEMS 40
#define SH_ENTITIES_PER_ECO 34
#define SH_NUM_STEPS 825
#define SH_NUM_STAGES 219
#define SH_NUM_CRITERIA 30
#define SH_NUM_SVGS 8700
#define SH_NUM_SAMPLES 60

#define SH_NUM_DISRUPTIONS 10
#define SH_NUM_QUALITIES 12
#define SH_NUM_COSTS 5
#define SH_NUM_CAPACITIES 5
#define SH_NUM_CONTRACTS 5
#define SH_NUM_POLICIES 9
#define SH_NUM_SCENARIOS 135000
#define SH_EXPECTED_PAIRS 1848240ULL
#define SH_BITMAP_WORDS 28900

#define SH_SE_FLOOR 1.0e-6

enum {
    SH_ACT_OFFER      = 1U << 0,
    SH_ACT_CLEAR      = 1U << 1,
    SH_ACT_SUBLIC     = 1U << 2,
    SH_ACT_AUDIT_META = 1U << 3,
    SH_ACT_COLLECT    = 1U << 4,
    SH_ACT_MEDIATE    = 1U << 5,
    SH_ACT_ENFORCE    = 1U << 6
};

typedef struct {
    uint16_t eco_id;
    const char *code;
    const char *name;
    uint8_t rights_density; /* 0=Simple, 1=Medium, 2=Dense */
    uint8_t ter_scope;      /* 0=National, 1=Regional, 2=Global */
    int32_t meta_req_bp;    /* minimum metadata quality (bp) */
    int32_t expiry_bp;      /* base expiry rate (bp) */
    int32_t leak_bp;        /* base piracy/leakage rate (bp) */
    int32_t clear_cap_u;    /* base clearance capacity (license units) */
    int32_t sublic_bp;      /* base sublicense share (bp) */
    int32_t royalty_bp;     /* base royalty rate (bp) */
    int32_t bench_target_bp;
    const char *special_metric;
} ShEcosystemDef;

typedef struct {
    uint16_t role_id;
    uint8_t family_id;
    uint8_t tier;
    char name[48];
    char jobdesk[96];
    int32_t auth_cap_u;
    uint32_t action_mask;
} ShRole;

typedef struct {
    uint16_t entity_id;
    uint16_t role_id;
    uint16_t eco_id;
    uint8_t territory_id;   /* 0..7 synthetic regions */
    uint8_t rights_type;    /* 0..5 license type */
    int32_t catalog_units;
    int32_t demand_units;
    int32_t meta_quality_bp;
    int32_t ownership_clarity_bp;
    int32_t clearance_cap_u;
    int32_t royalty_expect_bp;
} ShEntity;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t offer_mult_bp;
    int32_t piracy_add_bp;
    int32_t dispute_add_bp;
    int32_t cap_mult_bp;
    int32_t meta_pen_bp;
} ShDisruptionDef;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t completeness_bp;
    int32_t clarity_bp;
} ShQualityDef;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t tx_fee_bp;
    int32_t royalty_mult_bp;
} ShCostDef;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t cap_mult_bp;
} ShCapacityDef;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t term_strict_bp;
    int32_t ter_lock_bp;
    int32_t sublic_allow_bp;
} ShContractDef;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t clear_boost_bp;
    int32_t meta_boost_bp;
    int32_t ter_relax_bp;
    int32_t dispute_mit_bp;
    int32_t piracy_mit_bp;
    int32_t sublic_boost_bp;
    int32_t cost_red_bp;
} ShPolicyDef;

typedef struct {
    const char *id;
    const char *description;
    const char *threshold;
} ShCriterionMeta;

typedef struct {
    ShRole roles[SH_NUM_ROLES];
    ShEntity entities[SH_NUM_ENTITIES];
    uint16_t role_usage[SH_NUM_ROLES];
    uint16_t eco_counts[SH_NUM_ECOSYSTEMS];
} ShRegistry;

extern const ShEcosystemDef k_ecosystems[SH_NUM_ECOSYSTEMS];
extern const ShDisruptionDef k_disruptions[SH_NUM_DISRUPTIONS];
extern const ShQualityDef k_qualities[SH_NUM_QUALITIES];
extern const ShCostDef k_costs[SH_NUM_COSTS];
extern const ShCapacityDef k_capacities[SH_NUM_CAPACITIES];
extern const ShContractDef k_contracts[SH_NUM_CONTRACTS];
extern const ShPolicyDef k_policies[SH_NUM_POLICIES];
extern const ShCriterionMeta k_criteria_meta[SH_NUM_CRITERIA];

void sh_registry_init(ShRegistry *reg, uint64_t master_seed);
bool sh_registry_audit(const ShRegistry *reg, uint16_t *unused_roles, uint16_t *min_role_use,
                       uint16_t *min_eco_cnt, uint16_t *dup_jobdesks, uint16_t *bad_entities);

#endif
