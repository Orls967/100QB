#include "registry.h"
#include "rng.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static const char *kRoleSlots[NG_ROLES_PER_FAMILY] = {
    "LiquidityProvider", "LiquidityTaker", "CollateralAgent", "ClearingBroker",
    "MarginController", "NettingOperator", "SettlementOfficer", "RiskMonitor",
    "RepoDesk", "TreasuryAllocator", "CustodyVerifier", "ResolutionLiaison"
};

static double role_slot_liquidity_bias(int slot) {
    switch (slot) {
        case 0: return 1.18; /* LiquidityProvider */
        case 1: return 0.92; /* LiquidityTaker */
        case 2: return 1.05; /* CollateralAgent */
        case 3: return 1.10; /* ClearingBroker */
        case 4: return 0.96; /* MarginController */
        case 5: return 1.04; /* NettingOperator */
        case 6: return 1.02; /* SettlementOfficer */
        case 7: return 0.88; /* RiskMonitor */
        case 8: return 1.14; /* RepoDesk */
        case 9: return 1.08; /* TreasuryAllocator */
        case 10: return 0.94; /* CustodyVerifier */
        default: return 0.90; /* ResolutionLiaison */
    }
}

static double role_slot_buffer_addon(int slot) {
    switch (slot) {
        case 4:
        case 7:
        case 11:
            return 0.015;
        case 0:
        case 8:
            return 0.005;
        default:
            return 0.010;
    }
}

static void init_single_role(NgRole *role, const NgEcoRule *eco, int family_id, int slot_id) {
    int rid = family_id * NG_ROLES_PER_FAMILY + slot_id;
    role->id = rid;
    role->family_id = family_id;
    role->role_slot = slot_id;
    snprintf(role->code, sizeof(role->code), "R%03d", rid);
    snprintf(role->name, sizeof(role->name), "%s_%s", eco->code, kRoleSlots[slot_id]);
    snprintf(role->jobdesk, sizeof(role->jobdesk),
             "Execute %s clearing, collateral validation (tier=%d, tenor=%dd), and RTGS settlement for %s",
             kRoleSlots[slot_id], eco->collateral_tier, eco->tenor_days, eco->code);
    role->assigned_count = 0;
}

static void init_single_entity(NgEntity *ent, const NgEcoRule *er, int entity_id,
                               int eco_id, int role_id, int role_slot, NgXoshiro256 *rng) {
    ent->id = entity_id;
    ent->eco_id = eco_id;
    ent->role_id = role_id;
    snprintf(ent->code, sizeof(ent->code), "ENT_%04d", entity_id);

    double jitter = 0.85 + 0.30 * ng_rng_uniform(rng);
    double slot_bias = role_slot_liquidity_bias(role_slot);
    ent->base_liquidity = (int64_t)(1200.0 * er->liquidity_scale * jitter * slot_bias);
    if (ent->base_liquidity < 100) ent->base_liquidity = 100;

    ent->credit_score = 0.52 + 0.44 * (1.0 - (double)(er->collateral_tier - 1) * 0.18)
                      + 0.04 * ng_rng_signed_unit(rng);
    if (ent->credit_score < 0.25) ent->credit_score = 0.25;
    if (ent->credit_score > 0.99) ent->credit_score = 0.99;

    ent->haircut_sensitivity = 0.70 + 0.25 * (double)er->collateral_tier * 0.25
                             + 0.08 * ng_rng_signed_unit(rng);
    ent->limit_multiplier = 0.85 + 0.30 * ng_rng_uniform(rng);
    ent->margin_buffer_ratio = 0.04 + 0.02 * (double)er->collateral_tier
                             + role_slot_buffer_addon(role_slot)
                             + 0.01 * ng_rng_uniform(rng);
}

void ng_registry_init(NgRegistry *reg, uint64_t seed) {
    ng_eco_rules_init(reg->ecosystems);

    for (int f = 0; f < NG_ROLE_FAMILIES; ++f) {
        for (int s = 0; s < NG_ROLES_PER_FAMILY; ++s) {
            int rid = f * NG_ROLES_PER_FAMILY + s;
            init_single_role(&reg->roles[rid], &reg->ecosystems[f], f, s);
        }
    }

    NgXoshiro256 rng;
    ng_rng_seed(&rng, seed ^ 0x517CC1B727220A95ULL);

    for (int i = 0; i < NG_NUM_ENTITIES; ++i) {
        int eco_id = i / NG_ENTITIES_PER_ECO;
        int local_idx = i % NG_ENTITIES_PER_ECO;
        int role_slot = local_idx % NG_ROLES_PER_FAMILY;
        int role_id = (eco_id * NG_ROLES_PER_FAMILY) + role_slot;

        reg->roles[role_id].assigned_count++;
        init_single_entity(&reg->entities[i], &reg->ecosystems[eco_id], i, eco_id, role_id, role_slot, &rng);
    }
}

static int verify_entity_bounds(const NgEntity *ent) {
    if (ent->eco_id < 0 || ent->eco_id >= NG_NUM_ECOSYSTEMS) return 0;
    if (ent->role_id < 0 || ent->role_id >= NG_NUM_ROLES) return 0;
    if (ent->base_liquidity <= 0) return 0;
    if (!isfinite(ent->credit_score) || ent->credit_score <= 0.0 || ent->credit_score > 1.0) return 0;
    if (!isfinite(ent->haircut_sensitivity) || ent->haircut_sensitivity <= 0.0) return 0;
    if (!isfinite(ent->limit_multiplier) || ent->limit_multiplier <= 0.0) return 0;
    if (!isfinite(ent->margin_buffer_ratio) || ent->margin_buffer_ratio <= 0.0) return 0;
    return 1;
}

static int verify_role_uniqueness(const NgRegistry *reg) {
    for (int r = 0; r < NG_NUM_ROLES; ++r) {
        if (reg->roles[r].assigned_count < NG_ENTITIES_PER_ROLE) return 0;
        for (int r2 = r + 1; r2 < NG_NUM_ROLES; ++r2) {
            if (strcmp(reg->roles[r].jobdesk, reg->roles[r2].jobdesk) == 0) return 0;
        }
    }
    return 1;
}

int ng_registry_verify(const NgRegistry *reg) {
    if (!ng_eco_rules_verify_unique(reg->ecosystems)) return 0;

    int eco_counts[NG_NUM_ECOSYSTEMS] = {0};
    for (int i = 0; i < NG_NUM_ENTITIES; ++i) {
        if (!verify_entity_bounds(&reg->entities[i])) return 0;
        eco_counts[reg->entities[i].eco_id]++;
    }
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        if (eco_counts[e] != NG_ENTITIES_PER_ECO) return 0;
    }
    if (!verify_role_uniqueness(reg)) return 0;
    return 1;
}
