#ifndef EP_REGISTRY_H
#define EP_REGISTRY_H

#include <stdbool.h>
#include <stdint.h>

#define EP_NUM_ENTITIES 1020U
#define EP_NUM_ROLES 330U
#define EP_NUM_FAMILIES 22U
#define EP_ROLES_PER_FAMILY 15U
#define EP_NUM_ECOSYSTEMS 30U
#define EP_ENTITIES_PER_ECO 34U
#define EP_NUM_STEPS 630U
#define EP_NUM_STAGES 165U
#define EP_NUM_SCENARIOS 97200U
#define EP_EXPECTED_PAIRS 1039380U

#define EP_NUM_POLICIES 9U
#define EP_NUM_DISTURBANCES 10U
#define EP_NUM_DECAYS 9U
#define EP_NUM_DEMANDS 5U
#define EP_NUM_CAPS 4U
#define EP_NUM_RULES 6U

#define EP_CRN_REPS 40U
#define EP_SE_FLOOR 1e-6
#define EP_MASTER_SEED 0x455049444F534953ULL

enum {
    EP_ACT_OFFER = 1U << 0,
    EP_ACT_TRANSFER = 1U << 1,
    EP_ACT_RETAIN = 1U << 2,
    EP_ACT_TEST = 1U << 3,
    EP_ACT_REGEN = 1U << 4,
    EP_ACT_BACKUP = 1U << 5,
    EP_ACT_AUDIT = 1U << 6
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
} EpRole;

typedef struct {
    uint16_t entity_id;
    uint16_t role_id;
    uint8_t ecosystem_id;
    uint8_t viability_cls;
    uint8_t regen_priority_cls;
    uint8_t status;
    int32_t accession_offer_u;
    int32_t exchange_demand_u;
    int32_t vault_cap_u;
    int32_t viability_bp;
    char id_str[12];
} EpEntity;

typedef struct {
    uint8_t ecosystem_id;
    char name[32];
    int32_t lot_base_u;
    int32_t decay_sens_bp;
    int32_t transit_loss_bp;
    int32_t regen_cost_bp;
    int32_t bench_fulfill_bp;
} EpEcosystemSpec;

typedef struct {
    EpRole roles[EP_NUM_ROLES];
    EpEntity entities[EP_NUM_ENTITIES];
    EpEcosystemSpec ecosystems[EP_NUM_ECOSYSTEMS];
} EpRegistry;

void ep_registry_init(EpRegistry *reg);
bool ep_registry_audit(const EpRegistry *reg, uint32_t *unused_roles,
                       uint32_t *min_role_use, uint32_t *min_eco_cnt,
                       uint32_t *dup_jobdesks);
const char *ep_eco_name(uint8_t eco_id);
const char *ep_family_name(uint8_t fam_id);

#endif
