#ifndef CLOACA_REGISTRY_H
#define CLOACA_REGISTRY_H

#include <stdint.h>

#define CL_NUM_ENTITIES 1020
#define CL_NUM_ROLES 330
#define CL_NUM_FAMILIES 22
#define CL_ROLES_PER_FAMILY 15
#define CL_NUM_ECOSYSTEMS 30
#define CL_ENTITIES_PER_ECO 34
#define CL_NUM_CLUSTERS 10
#define CL_NUM_TIME_STEPS 630
#define CL_SEASON_LENGTH 210
#define CL_NUM_STAGES 165
#define CL_DIRECTED_PAIRS (CL_NUM_ENTITIES * (CL_NUM_ENTITIES - 1))

typedef enum {
    CL_EDGE_NO_PROCESS_ROUTE = 0,
    CL_EDGE_SEPTIC_ROUTE,
    CL_EDGE_DRAIN_LINK,
    CL_EDGE_WATER_CONTAMINATION,
    CL_EDGE_CREW_DISPATCH,
    CL_EDGE_CAPACITY_CONFLICT
} cl_edge_kind_t;

typedef struct {
    int id;
    char code[16];
    int family_id;
    char family_name[32];
    char name[64];
    char jobdesk[96];
    char authorization[48];
    char action[24];
} cl_role_t;

typedef struct {
    int id;
    char name[32];
    int cluster_id;
    uint8_t category; /* 0=SanitationSeptic, 1=FleetTreatment, 2=DrainageFlood, 3=WaterHygiene, 4=LabGovernance */
    int base_septic_cap;
    int base_drain_cap;
    int base_water_stock;
    int base_crew_slots;
} cl_ecosystem_meta_t;

typedef struct {
    int id;
    char code[16];
    int role_id;
    int ecosystem_id;
    int cluster_id;
    double septic_load_init;
    double drain_cap;
    double water_quality;
    double flood_elev;
    double alley_density;
} cl_entity_t;

typedef struct {
    cl_role_t roles[CL_NUM_ROLES];
    cl_ecosystem_meta_t ecosystems[CL_NUM_ECOSYSTEMS];
    cl_entity_t entities[CL_NUM_ENTITIES];
    int role_counts[CL_NUM_ROLES];
    int eco_counts[CL_NUM_ECOSYSTEMS];
    cl_edge_kind_t eco_graph[CL_NUM_ECOSYSTEMS * CL_NUM_ECOSYSTEMS];
} cl_registry_t;

const char *cl_edge_kind_name(cl_edge_kind_t k);
void cl_build_registry(cl_registry_t *reg);

#endif
