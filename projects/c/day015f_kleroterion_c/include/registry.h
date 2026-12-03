#ifndef KL_REGISTRY_H
#define KL_REGISTRY_H

#include <stdint.h>

#define KL_NUM_ENTITIES 1020
#define KL_NUM_ROLES 330
#define KL_NUM_FAMILIES 22
#define KL_ROLES_PER_FAMILY 15
#define KL_NUM_ECOSYSTEMS 30
#define KL_ENTITIES_PER_ECO 34
#define KL_NUM_CLUSTERS 12
#define KL_NUM_HUBS 6

#define KL_ACT_OFFER    (1u << 0)
#define KL_ACT_ALLOCATE (1u << 1)
#define KL_ACT_RECEIVE  (1u << 2)
#define KL_ACT_CROSSMATCH (1u << 3)
#define KL_ACT_DISPATCH (1u << 4)
#define KL_ACT_RESERVE  (1u << 5)
#define KL_ACT_AUDIT    (1u << 6)

typedef enum {
    KL_BIPARTITE_SOURCE = 0,
    KL_BIPARTITE_RECIPIENT = 1
} kl_bipartite_side_t;

typedef struct {
    int id;
    int family;
    int tier;
    char code[8];
    char name[48];
    char jobdesk[128];
    int auth_cap_u;
    uint32_t action_mask;
    kl_bipartite_side_t side;
} kl_role_t;

typedef struct {
    int id;
    char code[16];
    int role_id;
    int eco_id;
    int cluster_id;
    int hub_id;
    int syn_class;
    kl_bipartite_side_t side;
    int base_supply_u;
    int base_demand_u;
} kl_entity_t;

typedef struct {
    kl_role_t roles[KL_NUM_ROLES];
    kl_entity_t entities[KL_NUM_ENTITIES];
    int role_usage[KL_NUM_ROLES];
    int eco_usage[KL_NUM_ECOSYSTEMS];
    int cluster_dist_su[KL_NUM_CLUSTERS][KL_NUM_CLUSTERS];
    int hub_dist_su[KL_NUM_HUBS][KL_NUM_HUBS];
    int source_count;
    int recipient_count;
} kl_registry_t;

void kl_registry_init(kl_registry_t *reg);
int kl_registry_audit(const kl_registry_t *reg, int *unused_roles, int *min_role_use,
                      int *eco_min, int *dup_jobdesks);
const char *kl_eco_name(int eco_id);
const char *kl_family_name(int family_id);
const char *kl_cluster_name(int cluster_id);

#endif
