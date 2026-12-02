#ifndef PH_LEDGER_H
#define PH_LEDGER_H

#include "pairs.h"
#include "pingheng.h"

typedef struct {
    int64_t offered;
    int64_t delivered;
    int64_t stored;
    int64_t rejected;
    int64_t lost;
    int64_t queued;
} PhEnergyLedger;

void ph_ledger_reset(PhEnergyLedger *l);
void ph_ledger_add_pair(PhEnergyLedger *l, const PhPairOutcome *po);
int64_t ph_ledger_residue(const PhEnergyLedger *l);
int ph_ledger_verify(const PhEnergyLedger *l);
int ph_ledger_verify_hand_fixtures(const PhRegistry *reg, const PhModelTables *mt);

#endif /* PH_LEDGER_H */
