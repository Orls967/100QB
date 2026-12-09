#ifndef IRIAI_REGISTRY_H
#define IRIAI_REGISTRY_H

#include <stdint.h>

#define IRIAI_NUM_ENTITIES 1020
#define IRIAI_NUM_ROLES 330
#define IRIAI_NUM_FAMILIES 22
#define IRIAI_ROLES_PER_FAM 15
#define IRIAI_NUM_ECOSYSTEMS 30
#define IRIAI_ENTITIES_PER_ECO 34
#define IRIAI_NUM_CLUSTERS 10
#define IRIAI_DIRECTED_PAIRS ((int64_t)IRIAI_NUM_ENTITIES * (IRIAI_NUM_ENTITIES - 1))

typedef enum {
    IRIAI_ROUTE_NONE = 0,
    IRIAI_ROUTE_HARVEST_QUOTA = 1,
    IRIAI_ROUTE_PATROL = 2,
    IRIAI_ROUTE_REPLANT = 3,
    IRIAI_ROUTE_WATERSHED = 4,
    IRIAI_ROUTE_POACHING = 5
} IriaiRouteKind;

typedef struct {
    int id;
    char code[16];
    char name[48];
    int family_id;
    char jobdesk[96];
    char auth[32];
} IriaiRole;

typedef struct {
    int id;
    const char* name;
    const char* sector;
    const char* dist_family;
    double base_wood_cap;
    double base_poach_risk;
    double base_patrol_eff;
    double control_benchmark;
} IriaiEcosystem;

typedef struct {
    int id;
    char code[16];
    int role_id;
    int eco_id;
    int cluster_id;
    int is_small_hearth;
    double wood_cap;
    double poach_risk;
    double patrol_eff;
} IriaiEntity;

typedef struct {
    IriaiRole roles[IRIAI_NUM_ROLES];
    IriaiEcosystem ecosystems[IRIAI_NUM_ECOSYSTEMS];
    IriaiEntity entities[IRIAI_NUM_ENTITIES];
    int role_usage[IRIAI_NUM_ROLES];

    uint8_t ent_eco[IRIAI_NUM_ENTITIES];
    uint8_t ent_cluster[IRIAI_NUM_ENTITIES];
    uint8_t ent_sector[IRIAI_NUM_ENTITIES];
    double ent_wood_cap[IRIAI_NUM_ENTITIES];
    double ent_poach_risk[IRIAI_NUM_ENTITIES];
    uint8_t route_matrix[IRIAI_NUM_ENTITIES * IRIAI_NUM_ENTITIES];
} IriaiRegistry;

void iriai_build_registry(IriaiRegistry* reg);

#endif
