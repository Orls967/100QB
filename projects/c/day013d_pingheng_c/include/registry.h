#ifndef PH_REGISTRY_H
#define PH_REGISTRY_H

#include "pingheng.h"

typedef enum {
    ECO_CAT_THERMAL = 0,
    ECO_CAT_HYDRO_GEO = 1,
    ECO_CAT_VRE = 2,
    ECO_CAT_STORAGE = 3,
    ECO_CAT_FLEX_LOAD = 4,
    ECO_CAT_GRID_INFRA = 5,
    ECO_CAT_MARKET_SYS = 6,
    ECO_CAT_FUEL_SUPPLY = 7,
    ECO_CAT_HEAVY_LOAD = 8,
    ECO_CAT_GOVERNANCE = 9
} PhEcoCategory;

typedef enum {
    PROFILE_BASELOAD = 0,
    PROFILE_VARIABLE = 1,
    PROFILE_STORAGE = 2,
    PROFILE_FLEX_LOAD = 3,
    PROFILE_GRID_INFRA = 4,
    PROFILE_MARKET_OP = 5
} PhProfileType;

typedef struct {
    int id;
    char code[8];
    char name[40];
    PhEcoCategory category;
    PhProfileType profile_type;
    int32_t base_capacity_mw;
    int32_t base_unit_cost;
    int32_t emission_gco2_kwh;
    int32_t line_loss_bps;
    int32_t freq_inertia_bps;
    int32_t storage_headroom_bps;
    int32_t curtailment_sens_bps;
    int32_t quality_tol_bps;
    double supply_scale;
    double demand_scale;
    double benchmark_delivered_pct;
    char primary_metric[32];
    char process_rule[96];
} PhEcoRule;

typedef struct {
    int id;
    int eco_id;
    int local_role_idx;
    char role_code[12];
    char name[48];
    char jobdesk[160];
    int32_t auth_level;
    int32_t cap_mult_bps;
    uint32_t allowed_actions;
} PhRole;

typedef struct {
    int id;
    int eco_id;
    int role_id;
    int local_role_idx;
    char entity_code[16];
    PhProfileType profile_type;
    uint8_t grid_tier; /* 0=HV, 1=MV, 2=LV, 3=Market */
    int32_t capacity_mw;
    int32_t unit_cost;
    int32_t quality_tol_bps;
    int32_t emission_gco2_kwh;
    int32_t supply_bias_bps;
    int32_t demand_bias_bps;
    int32_t storage_cap_mwh;
    int32_t queue_cap_mwh;
} PhEntity;

typedef struct {
    PhEcoRule ecosystems[PH_NUM_ECOSYSTEMS];
    PhRole roles[PH_NUM_ROLES];
    PhEntity entities[PH_NUM_ENTITIES];
} PhRegistry;

void ph_registry_init(PhRegistry *reg, uint64_t seed);
int ph_registry_verify(const PhRegistry *reg, int *out_unused_roles, int *out_min_role_use,
                       int *out_dup_jobdesks, int *out_bad_entities);
const char *ph_eco_category_name(PhEcoCategory cat);
const char *ph_local_role_name(int local_idx);

#endif /* PH_REGISTRY_H */
