#ifndef DJ_REGISTRY_H
#define DJ_REGISTRY_H

#include <stdbool.h>
#include <stdint.h>

#define DJ_NUM_ENTITIES     1360U
#define DJ_NUM_FAMILIES     40U
#define DJ_ROLES_PER_FAMILY 11U
#define DJ_NUM_ROLES        440U
#define DJ_NUM_ECOSYSTEMS   40U
#define DJ_ENTITIES_PER_ECO 34U
#define DJ_NUM_STEPS        825U
#define DJ_NUM_PAIRS        1848240U
#define DJ_BITMAP_WORDS     28900U /* (1360 * 1360 + 63) / 64 */

#define DJ_NUM_DISRUPTIONS  10U
#define DJ_NUM_QUALITIES    12U
#define DJ_NUM_TARIFFS      5U
#define DJ_NUM_CAPACITIES   5U
#define DJ_NUM_CONTRACTS    5U
#define DJ_NUM_POLICIES     9U
#define DJ_NUM_SCENARIOS    135000U
#define DJ_SMALL_SCENARIOS  180U

#define DJ_NUM_STAGES       219U
#define DJ_NUM_CRITERIA     30U
#define DJ_NUM_SVGS         8700U
#define DJ_NUM_SAMPLES      60U

typedef enum {
    ZONE_UPSTREAM = 0,
    ZONE_MIDSTREAM = 1,
    ZONE_DOWNSTREAM = 2
} DjEcoZone;

enum {
    ACT_OFFER  = 1U << 0,
    ACT_ALLOC  = 1U << 1,
    ACT_TRADE  = 1U << 2,
    ACT_FILTER = 1U << 3,
    ACT_STORE  = 1U << 4,
    ACT_REUSE  = 1U << 5,
    ACT_AUDIT  = 1U << 6
};

typedef struct {
    uint16_t id;
    const char *code;
    const char *name;
    DjEcoZone zone;
    int32_t base_supply_kl;
    int32_t base_demand_kl;
    int32_t tol_sal_ppm;
    int32_t tol_turb_ntu;
    int32_t base_loss_ppm;
    int32_t base_cap_kl;
    int32_t store_cap_kl;
    int32_t reuse_bp;
    int32_t priority_wt;
    const char *metric_name;
    int32_t benchmark_target_bp;
} DjEcosystemSpec;

typedef struct {
    uint16_t id;
    uint16_t family_id;
    uint16_t tier_id;
    char code[8];
    char name[48];
    char jobdesk[128];
    int32_t auth_kl;
    uint32_t action_mask;
    int32_t quality_strict_bp;
} DjRoleSpec;

typedef struct {
    uint16_t id;
    char code[12];
    uint16_t eco_id;
    uint16_t role_id;
    uint8_t zone;
    int32_t supply_kl;
    int32_t demand_kl;
    int32_t canal_cap_kl;
    int32_t store_cap_kl;
    int32_t tol_sal_ppm;
    int32_t tol_turb_ntu;
    int32_t loss_ppm;
    int32_t reuse_bp;
    int32_t rights_priority;
    int32_t sal_base_ppm;
    int32_t turb_base_ntu;
} DjEntitySpec;

typedef struct {
    uint16_t id;
    const char *code;
    const char *name;
    int32_t supply_bp;
    int32_t demand_bp;
    int32_t loss_add_ppm;
    int32_t cap_bp;
    int32_t sal_add_ppm;
    int32_t turb_add_ntu;
    int32_t conflict_bp;
} DjDisruptionSpec;

typedef struct {
    uint16_t id;
    const char *code;
    const char *name;
    int32_t sal_ppm;
    int32_t turb_ntu;
    int32_t treatment_cost_bp;
} DjQualitySpec;

typedef struct {
    uint16_t id;
    const char *code;
    const char *name;
    int32_t unit_cost_bp;
    int32_t prog_surcharge_bp;
    int32_t conservation_bonus_bp;
} DjTariffSpec;

typedef struct {
    uint16_t id;
    const char *code;
    const char *name;
    int32_t cap_bp;
    int32_t store_bp;
} DjCapacitySpec;

typedef struct {
    uint16_t id;
    const char *code;
    const char *name;
    int32_t priority_strict_bp;
    int32_t rotation_equity_bp;
    int32_t friction_bp;
} DjContractSpec;

typedef struct {
    uint16_t id;
    const char *code;
    const char *name;
    int32_t loss_reduction_bp;
    int32_t cap_boost_bp;
    int32_t store_boost_bp;
    int32_t sal_filter_bp;
    int32_t rights_trade_bp;
    int32_t tariff_incentive_bp;
    int32_t rotation_boost_bp;
    int32_t priority_enforce_bp;
    int32_t conflict_damp_bp;
} DjPolicySpec;

typedef struct {
    const char *id;
    const char *description;
    const char *threshold;
} DjCriterionSpec;

typedef struct {
    DjEcosystemSpec ecosystems[DJ_NUM_ECOSYSTEMS];
    DjRoleSpec roles[DJ_NUM_ROLES];
    DjEntitySpec entities[DJ_NUM_ENTITIES];
    DjDisruptionSpec disruptions[DJ_NUM_DISRUPTIONS];
    DjQualitySpec qualities[DJ_NUM_QUALITIES];
    DjTariffSpec tariffs[DJ_NUM_TARIFFS];
    DjCapacitySpec capacities[DJ_NUM_CAPACITIES];
    DjContractSpec contracts[DJ_NUM_CONTRACTS];
    DjPolicySpec policies[DJ_NUM_POLICIES];
    DjCriterionSpec criteria[DJ_NUM_CRITERIA];
} DjRegistry;

typedef struct {
    uint32_t unused_roles;
    uint32_t min_role_entities;
    uint32_t max_role_entities;
    uint32_t eco_min_entities;
    uint32_t eco_max_entities;
    uint32_t duplicate_jobdesks;
    bool all_ok;
} DjRegistryAudit;

void dj_registry_init(DjRegistry *reg);
DjRegistryAudit dj_registry_audit(const DjRegistry *reg);

#endif /* DJ_REGISTRY_H */
