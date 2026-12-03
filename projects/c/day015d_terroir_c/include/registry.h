#ifndef TR_REGISTRY_H
#define TR_REGISTRY_H

#include <stdbool.h>
#include <stdint.h>

#define TR_NUM_ENTITIES 1020U
#define TR_NUM_ROLES 330U
#define TR_NUM_FAMILIES 22U
#define TR_ROLES_PER_FAMILY 15U
#define TR_NUM_ECOSYSTEMS 30U
#define TR_ENTITIES_PER_ECO 34U
#define TR_NUM_STEPS 630U
#define TR_NUM_STAGES 165U
#define TR_NUM_SCENARIOS 97200U
#define TR_EXPECTED_PAIRS 1039380U

#define TR_NUM_POLICIES 9U
#define TR_NUM_DISTURBANCES 10U
#define TR_NUM_REVERSALS 9U
#define TR_NUM_PRICES 5U
#define TR_NUM_CAPS 4U
#define TR_NUM_RULES 6U

#define TR_CRN_REPS 40U
#define TR_SE_FLOOR 1e-6
#define TR_MASTER_SEED 0x544552524F495231ULL

enum {
    TR_ACT_OFFER = 1U << 0,
    TR_ACT_ISSUE = 1U << 1,
    TR_ACT_BUFFER = 1U << 2,
    TR_ACT_VERIFY = 1U << 3,
    TR_ACT_INSURE = 1U << 4,
    TR_ACT_PATROL = 1U << 5,
    TR_ACT_QUEUE = 1U << 6
};

typedef struct {
    uint16_t role_id;
    uint8_t family_id;
    uint8_t tier;
    uint16_t auth_cap_u;
    uint16_t action_mask;
    char id_str[8];
    char name[48];
    char jobdesk[96];
} TrRole;

typedef struct {
    uint16_t entity_id;
    uint16_t role_id;
    uint8_t ecosystem_id;
    uint8_t permanence_cls;
    uint8_t additionality_cls;
    uint8_t status;
    int32_t carbon_offer_u;
    int32_t credit_demand_u;
    int32_t buffer_cap_u;
    int32_t integrity_bp;
    char id_str[12];
} TrEntity;

typedef struct {
    uint8_t ecosystem_id;
    char name[32];
    int32_t stock_base_u;
    int32_t reversal_sens_bp;
    int32_t leakage_bp;
    int32_t price_mult_bp;
    int32_t bench_issued_bp;
} TrEcosystemSpec;

typedef struct {
    TrRole roles[TR_NUM_ROLES];
    TrEntity entities[TR_NUM_ENTITIES];
    TrEcosystemSpec ecosystems[TR_NUM_ECOSYSTEMS];
} TrRegistry;

void tr_registry_init(TrRegistry *reg);
bool tr_registry_audit(const TrRegistry *reg, uint32_t *unused_roles,
                       uint32_t *min_role_use, uint32_t *min_eco_cnt,
                       uint32_t *dup_jobdesks);
const char *tr_eco_name(uint8_t eco_id);
const char *tr_family_name(uint8_t fam_id);

#endif
