#include "entity_ledger.h"

#include <string.h>

static int flow_conserved(const NgEntityFlow *f) {
    return (f->offered == (f->settled + f->netted + f->rejected + f->lost + f->buffered)) ? 1 : 0;
}

static void add_flow(NgEntityFlow *dst, const NgEntityFlow *src) {
    dst->offered += src->offered;
    dst->settled += src->settled;
    dst->netted += src->netted;
    dst->rejected += src->rejected;
    dst->lost += src->lost;
    dst->buffered += src->buffered;
}

static NgEntityFlow compute_entity_flow(const NgEntity *ent, const NgEcoRule *er,
                                        double stress, double pol_lift, int d) {
    int64_t off = ent->base_liquidity;
    double set_f = er->benchmark_settled_pct * (1.0 - stress * 0.5) + pol_lift;
    if (set_f > 0.85) set_f = 0.85;
    if (set_f < 0.20) set_f = 0.20;

    double net_f = er->netting_affinity * 0.24;
    double rej_f = (1.0 - ent->limit_multiplier * 0.5) * 0.08;
    if (rej_f < 0.01) rej_f = 0.01;
    double los_f = (er->default_loss_bps / 10000.0) * (1.0 + (double)d * 0.2);
    if (los_f > 0.12) los_f = 0.12;

    NgEntityFlow ef;
    ef.offered = off;
    ef.settled = (int64_t)((double)off * set_f);
    ef.netted = (int64_t)((double)off * net_f);
    ef.rejected = (int64_t)((double)off * rej_f);
    ef.lost = (int64_t)((double)off * los_f);
    ef.buffered = off - ef.settled - ef.netted - ef.rejected - ef.lost;
    if (ef.buffered < 0) {
        ef.settled += ef.buffered;
        ef.buffered = 0;
    }
    return ef;
}

void ng_entity_ledger_simulate(const NgRegistry *reg, int d, int q, int p, NgEntityLedgerAudit *out) {
    memset(out, 0, sizeof(*out));

    double stress = 0.04 * (double)d + 0.015 * (double)q;
    if (stress > 0.55) stress = 0.55;
    double pol_lift = (p == 8) ? 0.12 : ((p == 1 || p == 2) ? 0.07 : 0.0);

    for (int i = 0; i < NG_NUM_ENTITIES; ++i) {
        const NgEntity *ent = &reg->entities[i];
        const NgEcoRule *er = &reg->ecosystems[ent->eco_id];
        int slot = reg->roles[ent->role_id].role_slot;
        int cat = (int)er->category;

        NgEntityFlow ef = compute_entity_flow(ent, er, stress, pol_lift, d);
        out->entity_flows[i] = ef;
        add_flow(&out->role_flows[ent->role_id], &ef);
        add_flow(&out->eco_flows[ent->eco_id], &ef);
        if (slot >= 0 && slot < NG_ROLES_PER_FAMILY) add_flow(&out->slot_flows[slot], &ef);
        if (cat >= 0 && cat < 7) add_flow(&out->cat_flows[cat], &ef);
    }

    for (int i = 0; i < NG_NUM_ENTITIES; ++i) {
        if (flow_conserved(&out->entity_flows[i])) out->conserved_entities++;
    }
    for (int r = 0; r < NG_NUM_ROLES; ++r) {
        if (flow_conserved(&out->role_flows[r])) out->conserved_roles++;
    }
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        if (flow_conserved(&out->eco_flows[e])) out->conserved_ecos++;
    }
    for (int s = 0; s < NG_ROLES_PER_FAMILY; ++s) {
        if (flow_conserved(&out->slot_flows[s])) out->conserved_slots++;
    }
    for (int c = 0; c < 7; ++c) {
        if (flow_conserved(&out->cat_flows[c])) out->conserved_cats++;
    }
}

int ng_entity_ledger_verify(const NgEntityLedgerAudit *audit) {
    return (audit->conserved_entities == NG_NUM_ENTITIES &&
            audit->conserved_roles == NG_NUM_ROLES &&
            audit->conserved_ecos == NG_NUM_ECOSYSTEMS &&
            audit->conserved_slots == NG_ROLES_PER_FAMILY &&
            audit->conserved_cats == 7) ? 1 : 0;
}
