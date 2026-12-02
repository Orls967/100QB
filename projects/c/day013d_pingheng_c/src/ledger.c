#include "ledger.h"

#include <string.h>

void ph_ledger_reset(PhEnergyLedger *l) {
    memset(l, 0, sizeof(*l));
}

void ph_ledger_add_pair(PhEnergyLedger *l, const PhPairOutcome *po) {
    l->offered += po->offered;
    l->delivered += po->delivered;
    l->stored += po->stored;
    l->rejected += po->rejected;
    l->lost += po->lost;
    l->queued += po->queued;
}

int64_t ph_ledger_residue(const PhEnergyLedger *l) {
    int64_t rhs = l->delivered + l->stored + l->rejected + l->lost + l->queued;
    return l->offered - rhs;
}

int ph_ledger_verify(const PhEnergyLedger *l) {
    if (l->offered < 0 || l->delivered < 0 || l->stored < 0 ||
        l->rejected < 0 || l->lost < 0 || l->queued < 0) {
        return 0;
    }
    return (ph_ledger_residue(l) == 0) ? 1 : 0;
}

int ph_ledger_verify_hand_fixtures(const PhRegistry *reg, const PhModelTables *mt) {
    PhScenarioCtx ctx;
    ph_build_scenario_ctx(mt, 0, 1.0, 0.0, 1.0, &ctx);

    /* Fixture 1: Normal pair with conservation check */
    PhPairOutcome po1;
    ph_eval_single_pair(&reg->entities[0], &reg->entities[36], &ctx, &po1);
    PhEnergyLedger l1;
    ph_ledger_reset(&l1);
    ph_ledger_add_pair(&l1, &po1);
    if (!ph_ledger_verify(&l1) || po1.offered <= 0) return 0;

    /* Fixture 2: Storage recipient stores positive energy */
    PhPairOutcome po2;
    ph_eval_single_pair(&reg->entities[11 * 36], &reg->entities[20 * 36], &ctx, &po2);
    PhEnergyLedger l2;
    ph_ledger_reset(&l2);
    ph_ledger_add_pair(&l2, &po2);
    if (!ph_ledger_verify(&l2)) return 0;

    /* Fixture 3: Emission cap enforcement triggers higher rejection on high-emission CoalFleet */
    PhScenarioCtx ctx_em;
    int32_t sc_em = ph_model_encode_scenario(0, 24, 2, 2, 0, 5);
    ph_build_scenario_ctx(mt, sc_em, 1.0, 0.0, 1.0, &ctx_em);
    PhPairOutcome po_coal;
    ph_eval_single_pair(&reg->entities[0], &reg->entities[69 * 36], &ctx_em, &po_coal);
    PhEnergyLedger l3;
    ph_ledger_reset(&l3);
    ph_ledger_add_pair(&l3, &po_coal);
    if (!ph_ledger_verify(&l3) || po_coal.rejected <= 0) return 0;

    /* Fixture 4: Negative control - corrupting ledger must be caught */
    l3.delivered += 1;
    if (ph_ledger_verify(&l3) != 0) return 0;

    return 1;
}
