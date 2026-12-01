#ifndef NG_REGISTRY_H
#define NG_REGISTRY_H

#include "eco_rules.h"
#include "nagare.h"

typedef struct {
    int id;
    int family_id;
    int role_slot;
    char code[16];
    char name[64];
    char jobdesk[144];
    int assigned_count;
} NgRole;

typedef struct {
    int id;
    int eco_id;
    int role_id;
    char code[16];
    int64_t base_liquidity;
    double credit_score;
    double haircut_sensitivity;
    double limit_multiplier;
    double margin_buffer_ratio;
} NgEntity;

typedef struct {
    NgEcoRule ecosystems[NG_NUM_ECOSYSTEMS];
    NgRole roles[NG_NUM_ROLES];
    NgEntity entities[NG_NUM_ENTITIES];
} NgRegistry;

void ng_registry_init(NgRegistry *reg, uint64_t seed);
int ng_registry_verify(const NgRegistry *reg);

#endif /* NG_REGISTRY_H */
