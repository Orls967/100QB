#ifndef DAY011E_CONFIG_H
#define DAY011E_CONFIG_H

#include <stdint.h>

#define PROJECT_ID "day011e_nemawashi_c"
#define PROJECT_TITLE "Nemawashi: Simulasi Koordinasi Konsensus & Penyelarasan Lintas-Sektor"
#define SESSION_DAY 11
#define SESSION_LETTER "e"

#define NUM_ENTITIES 680
#define ENTITIES_PER_ECO 34
#define NUM_ECOSYSTEMS 20
#define NUM_ROLE_FAMILIES 22
#define ROLES_PER_FAMILY 10
#define NUM_ROLES (NUM_ROLE_FAMILIES * ROLES_PER_FAMILY) /* 220 */
#define MIN_ENTITIES_PER_ROLE 3

#define NUM_STEPS 420
#define EXPECTED_DIRECTED_PAIRS (NUM_ENTITIES * (NUM_ENTITIES - 1)) /* 461,720 */
#define NUM_STAGES 110
#define NUM_CRITERIA 15

#define NUM_DISRUPTION 10
#define NUM_QUALITY 9
#define NUM_COST 5
#define NUM_CAP 4
#define NUM_CONTRACT 4
#define NUM_POLICY 9
#define TOTAL_SCENARIOS (NUM_DISRUPTION * NUM_QUALITY * NUM_COST * NUM_CAP * NUM_CONTRACT * NUM_POLICY) /* 64,800 */

#define SMALL_SCENARIOS 180
#define SAMPLE_SCENARIOS 60
#define NUM_SENTINELS 48
#define SENTINEL_REPS 16

#define MIN_SVGS 4320
#define MAX_SVG_BYTES 15360
#define MIN_MANIFEST_ENTRIES 70000
#define MIN_EFFECTIVE_C_LINES 8750

#define MASTER_SEED 0x4E454D4157415348ULL /* "NEMAWASH" */

typedef struct {
    int eco_id;
    const char *code;
    const char *name;
    const char *flow_category;
    const char *primary_metric;
    const char *secondary_metric;
    double benchmark_align_target;
    int32_t base_yield_bp;
    int32_t base_degrade_bp;
    int32_t base_reject_thresh_ppm;
    int32_t base_coord_cost;
    int32_t base_impact_per_k;
    int32_t uncoord_impact_per_k;
    int32_t capacity_base;
    uint32_t synergy_mask;
} EcosystemConfig;

typedef struct {
    int id;
    const char *code;
    int32_t drop_bp;
    int32_t cap_bp;
} DisruptionProfile;

typedef struct {
    int id;
    const char *code;
    int32_t contam_add_ppm;
    int32_t yield_bp;
} QualityRegime;

typedef struct {
    int id;
    const char *code;
    int32_t cost_mult_bp;
} CostRegime;

typedef struct {
    int id;
    const char *code;
    int32_t cap_mult_bp;
} CapacityRegime;

typedef struct {
    int id;
    const char *code;
    int32_t friction_cost;
    int32_t match_bonus_bp;
} ContractRule;

typedef struct {
    int id;
    const char *code;
    const char *label;
    int32_t incentive_bonus;
    int32_t penalty_fee;
    int32_t contam_mitigation_bp;
    int32_t compat_boost_bp;
    int32_t cap_coord_bp;
    int32_t friction_red_bp;
    int32_t direct_align_boost_bp;
    int32_t admin_cost;
} PolicyConfig;

typedef struct {
    const char *id;
    const char *description;
    const char *threshold;
} CriterionSpec;

extern const EcosystemConfig ECOSYSTEMS[NUM_ECOSYSTEMS];
extern const DisruptionProfile DISRUPTIONS[NUM_DISRUPTION];
extern const QualityRegime QUALITIES[NUM_QUALITY];
extern const CostRegime COSTS[NUM_COST];
extern const CapacityRegime CAPACITIES[NUM_CAP];
extern const ContractRule CONTRACTS[NUM_CONTRACT];
extern const PolicyConfig POLICIES[NUM_POLICY];
extern const CriterionSpec CRITERIA_SPECS[NUM_CRITERIA];

#endif
