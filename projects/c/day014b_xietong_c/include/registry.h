#ifndef XIETONG_REGISTRY_H
#define XIETONG_REGISTRY_H

#include <stdbool.h>
#include <stdint.h>

#define XT_NUM_ENTITIES 680
#define XT_NUM_ROLES 220
#define XT_NUM_FAMILIES 22
#define XT_ROLES_PER_FAMILY 10
#define XT_NUM_ECOSYSTEMS 20
#define XT_ENTITIES_PER_ECO 34
#define XT_NUM_STEPS 420
#define XT_NUM_STAGES 110
#define XT_NUM_CRITERIA 15
#define XT_NUM_SVGS 4370
#define XT_NUM_SAMPLES 60

#define XT_NUM_DISRUPTIONS 10
#define XT_NUM_SIGNALS 9
#define XT_NUM_COSTS 5
#define XT_NUM_CAPACITIES 4
#define XT_NUM_CONTRACTS 4
#define XT_NUM_POLICIES 9
#define XT_NUM_SCENARIOS 64800
#define XT_EXPECTED_PAIRS 461720ULL
#define XT_BITMAP_WORDS 7225

#define XT_SE_FLOOR 1.0e-6

enum {
    XT_ACT_OFFER     = 1U << 0,
    XT_ACT_USE       = 1U << 1,
    XT_ACT_SHARE     = 1U << 2,
    XT_ACT_GUARD     = 1U << 3,
    XT_ACT_AUDIT_SIR = 1U << 4,
    XT_ACT_PREEMPT   = 1U << 5,
    XT_ACT_MEDIATE   = 1U << 6
};

typedef struct {
    uint16_t eco_id;
    const char *code;
    const char *name;
    uint8_t priority_tier; /* 0=Standard, 1=Important, 2=Critical/Emergency */
    int32_t sir_req_bp;
    int32_t guard_bp;
    int32_t atten_bp;
    int32_t band_cap_u;
    int32_t share_bp;
    int32_t coord_bp;
    int32_t bench_target_bp;
    const char *special_metric;
} XtEcosystemDef;

typedef struct {
    uint16_t role_id;
    uint8_t family_id;
    uint8_t tier;
    char name[48];
    char jobdesk[96];
    int32_t auth_cap_u;
    uint32_t action_mask;
} XtRole;

typedef struct {
    uint16_t entity_id;
    uint16_t role_id;
    uint16_t eco_id;
    uint8_t band_zone;     /* 0..5 synthetic frequency zone */
    uint8_t service_class; /* 0..4 service profile */
    int32_t slot_offer_u;
    int32_t slot_demand_u;
    int32_t sir_quality_bp;
    int32_t tx_power_bp;
    int32_t band_cap_u;
    int32_t coord_fee_bp;
} XtEntity;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t offer_mult_bp;
    int32_t noise_add_bp;
    int32_t dispute_add_bp;
    int32_t cap_mult_bp;
    int32_t sir_pen_bp;
} XtDisruptionDef;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t sir_bp;
    int32_t noise_floor_bp;
} XtSignalDef;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t coord_fee_bp;
    int32_t lease_mult_bp;
} XtCostDef;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t cap_mult_bp;
} XtCapacityDef;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t excl_lock_bp;
    int32_t share_allow_bp;
} XtContractDef;

typedef struct {
    uint8_t id;
    const char *name;
    int32_t cap_boost_bp;
    int32_t sir_boost_bp;
    int32_t guard_add_bp;
    int32_t share_boost_bp;
    int32_t dispute_delta_bp;
    int32_t power_cap_bp;
} XtPolicyDef;

typedef struct {
    const char *id;
    const char *description;
    const char *threshold;
} XtCriterionMeta;

typedef struct {
    XtRole roles[XT_NUM_ROLES];
    XtEntity entities[XT_NUM_ENTITIES];
    uint16_t role_usage[XT_NUM_ROLES];
    uint16_t eco_counts[XT_NUM_ECOSYSTEMS];
} XtRegistry;

extern const XtEcosystemDef k_ecosystems[XT_NUM_ECOSYSTEMS];
extern const XtDisruptionDef k_disruptions[XT_NUM_DISRUPTIONS];
extern const XtSignalDef k_signals[XT_NUM_SIGNALS];
extern const XtCostDef k_costs[XT_NUM_COSTS];
extern const XtCapacityDef k_capacities[XT_NUM_CAPACITIES];
extern const XtContractDef k_contracts[XT_NUM_CONTRACTS];
extern const XtPolicyDef k_policies[XT_NUM_POLICIES];
extern const XtCriterionMeta k_criteria_meta[XT_NUM_CRITERIA];

void xt_registry_init(XtRegistry *reg, uint64_t master_seed);
bool xt_registry_audit(const XtRegistry *reg, uint16_t *unused_roles, uint16_t *min_role_use,
                       uint16_t *min_eco_cnt, uint16_t *dup_jobdesks, uint16_t *bad_entities);

#endif
