#ifndef SY_REGISTRY_H
#define SY_REGISTRY_H

#include <stdbool.h>
#include <stdint.h>

#define SY_NUM_ENTITIES     1700U
#define SY_NUM_FAMILIES     50U
#define SY_ROLES_PER_FAMILY 11U
#define SY_NUM_ROLES        550U
#define SY_NUM_ECOSYSTEMS   50U
#define SY_ENTITIES_PER_ECO 34U
#define SY_NUM_STEPS        1032U
#define SY_NUM_PAIRS        2888300U
#define SY_BITMAP_WORDS     45157U /* (1700 * 1700 + 63) / 64 */

#define SY_NUM_DISRUPTIONS  10U
#define SY_NUM_QUALITIES    15U
#define SY_NUM_PRICES       5U
#define SY_NUM_CAPACITIES   5U
#define SY_NUM_CONTRACTS    5U
#define SY_NUM_POLICIES     9U
#define SY_NUM_SCENARIOS    168750U
#define SY_SMALL_SCENARIOS  180U

#define SY_NUM_STAGES       274U
#define SY_NUM_CRITERIA     38U
#define SY_NUM_SVGS         14800U
#define SY_NUM_SAMPLES      30U

typedef enum {
    SEASON_STEADY = 0,
    SEASON_MODERATE = 1,
    SEASON_STRONG = 2
} SySeasonClass;

typedef enum {
    CAT_NATURE = 0,
    CAT_CULTURE = 1,
    CAT_HUB = 2
} SyEcoCategory;

enum {
    ACT_OFFER    = 1U << 0,
    ACT_SERVE    = 1U << 1,
    ACT_DIVERT   = 1U << 2,
    ACT_FILTER   = 1U << 3,
    ACT_WAITLIST = 1U << 4,
    ACT_BUNDLE   = 1U << 5,
    ACT_AUDIT    = 1U << 6
};

typedef struct {
    uint16_t id;
    const char *code;
    const char *name;
    SySeasonClass season;
    SyEcoCategory category;
    int32_t base_quota_ph;
    int32_t base_demand_ph;
    int32_t carrying_cap_ph;
    int32_t waitlist_cap_ph;
    int32_t tol_density_bp;
    int32_t noshow_ppm;
    int32_t divert_bp;
    int32_t eco_fragility_bp;
    const char *metric_name;
    int32_t benchmark_target_bp;
} SyEcosystemSpec;

typedef struct {
    uint16_t id;
    uint16_t family_id;
    uint16_t tier_id;
    char code[8];
    char name[48];
    char jobdesk[128];
    int32_t auth_ph;
    uint32_t action_mask;
    int32_t quality_strict_bp;
} SyRoleSpec;

typedef struct {
    uint16_t id;
    char code[12];
    uint16_t eco_id;
    uint16_t role_id;
    uint8_t season;
    uint8_t category;
    int32_t quota_ph;
    int32_t demand_ph;
    int32_t carrying_cap_ph;
    int32_t waitlist_cap_ph;
    int32_t tol_density_bp;
    int32_t noshow_ppm;
    int32_t divert_bp;
    int32_t eco_fragility_bp;
    int32_t permit_prio;
    int32_t density_base_bp;
} SyEntitySpec;

typedef struct {
    uint16_t id;
    const char *code;
    const char *name;
    int32_t supply_bp;
    int32_t demand_bp;
    int32_t noshow_add_ppm;
    int32_t cap_bp;
    int32_t density_add_bp;
    int32_t conflict_bp;
} SyDisruptionSpec;

typedef struct {
    uint16_t id;
    const char *code;
    const char *name;
    int32_t density_bp;
    int32_t experience_bp;
    int32_t service_cost_bp;
} SyQualitySpec;

typedef struct {
    uint16_t id;
    const char *code;
    const char *name;
    int32_t unit_price_bp;
    int32_t demand_damp_bp;
} SyPriceSpec;

typedef struct {
    uint16_t id;
    const char *code;
    const char *name;
    int32_t cap_bp;
    int32_t wait_bp;
} SyCapacitySpec;

typedef struct {
    uint16_t id;
    const char *code;
    const char *name;
    int32_t permit_strict_bp;
    int32_t cross_friction_bp;
} SyContractSpec;

typedef struct {
    uint16_t id;
    const char *code;
    const char *name;
    int32_t daily_quota_cap_bp;
    int32_t dynamic_price_bp;
    int32_t noshow_reduce_bp;
    int32_t divert_boost_bp;
    int32_t bundle_boost_bp;
    int32_t seasonal_cap_bp;
    int32_t offseason_shift_bp;
    int32_t conflict_damp_bp;
} SyPolicySpec;

typedef struct {
    const char *id;
    const char *description;
    const char *threshold;
} SyCriterionSpec;

typedef struct {
    SyEcosystemSpec ecosystems[SY_NUM_ECOSYSTEMS];
    SyRoleSpec roles[SY_NUM_ROLES];
    SyEntitySpec entities[SY_NUM_ENTITIES];
    SyDisruptionSpec disruptions[SY_NUM_DISRUPTIONS];
    SyQualitySpec qualities[SY_NUM_QUALITIES];
    SyPriceSpec prices[SY_NUM_PRICES];
    SyCapacitySpec capacities[SY_NUM_CAPACITIES];
    SyContractSpec contracts[SY_NUM_CONTRACTS];
    SyPolicySpec policies[SY_NUM_POLICIES];
    SyCriterionSpec criteria[SY_NUM_CRITERIA];
} SyRegistry;

typedef struct {
    uint32_t unused_roles;
    uint32_t min_role_entities;
    uint32_t max_role_entities;
    uint32_t eco_min_entities;
    uint32_t eco_max_entities;
    uint32_t duplicate_jobdesks;
    bool all_ok;
} SyRegistryAudit;

void sy_registry_init(SyRegistry *reg);
SyRegistryAudit sy_registry_audit(const SyRegistry *reg);

#endif /* SY_REGISTRY_H */
