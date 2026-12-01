#ifndef NG_ENTITY_LEDGER_H
#define NG_ENTITY_LEDGER_H

#include "nagare.h"
#include "registry.h"

typedef struct {
    int64_t offered;
    int64_t settled;
    int64_t netted;
    int64_t rejected;
    int64_t lost;
    int64_t buffered;
} NgEntityFlow;

typedef struct {
    NgEntityFlow entity_flows[NG_NUM_ENTITIES];
    NgEntityFlow role_flows[NG_NUM_ROLES];
    NgEntityFlow eco_flows[NG_NUM_ECOSYSTEMS];
    NgEntityFlow slot_flows[NG_ROLES_PER_FAMILY];
    NgEntityFlow cat_flows[7];
    int conserved_entities;
    int conserved_roles;
    int conserved_ecos;
    int conserved_slots;
    int conserved_cats;
} NgEntityLedgerAudit;

void ng_entity_ledger_simulate(const NgRegistry *reg, int d, int q, int p, NgEntityLedgerAudit *out);
int ng_entity_ledger_verify(const NgEntityLedgerAudit *audit);

#endif /* NG_ENTITY_LEDGER_H */
