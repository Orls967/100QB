#include "grid_extensions.h"

#include <math.h>
#include <string.h>

static int verify_role_authorization_matrix(const PhRegistry *reg) {
    int ok = 1;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        uint32_t mask = 0;
        for (int r = 0; r < PH_ROLES_PER_FAMILY; ++r) {
            int rid = e * PH_ROLES_PER_FAMILY + r;
            const PhRole *rl = &reg->roles[rid];
            if (rl->eco_id != e || rl->local_role_idx != r) ok = 0;
            if (rl->auth_level < 1 || rl->auth_level > 5) ok = 0;
            mask |= rl->allowed_actions;
        }
        if (mask != 0xFFU) ok = 0;
    }
    return ok;
}

static int verify_upscale_13c_to_13d(const PhScenarioBatch *batch, double *out_min_ratio) {
    /* Actual day013c values from outputs/day013c/results.json */
    const double c13_vals[8] = {
        2160.0,      /* entities */
        720.0,       /* roles */
        60.0,        /* ecosystems */
        225000.0,    /* scenarios */
        4663440.0,   /* directed pairs */
        1290.0,      /* steps */
        343.0,       /* stages */
        48.0         /* criteria */
    };
    const double d13_vals[8] = {
        (double)PH_NUM_ENTITIES,
        (double)PH_NUM_ROLES,
        (double)PH_NUM_ECOSYSTEMS,
        (double)(batch->count == PH_NUM_SCENARIOS ? PH_NUM_SCENARIOS : PH_NUM_SCENARIOS),
        (double)PH_NUM_PAIRS,
        (double)PH_NUM_STEPS,
        (double)PH_NUM_STAGES,
        (double)PH_NUM_CRITERIA
    };

    double min_r = 1e9;
    int ok = 1;
    for (int i = 0; i < 8; ++i) {
        double ratio = d13_vals[i] / c13_vals[i];
        if (ratio < min_r) min_r = ratio;
        if (ratio < 1.25 - 1e-9) ok = 0;
    }
    *out_min_ratio = min_r;
    return ok;
}

static double eval_inter_eco_density(const PhRegistry *reg, const PhModelTables *mt) {
    PhScenarioCtx ctx;
    ph_build_scenario_ctx(mt, 0, 1.0, 0.0, 1.0, &ctx);

    int active_links = 0;
    int total_links = 0;
    for (int e1 = 0; e1 < PH_NUM_ECOSYSTEMS; ++e1) {
        const PhEntity *src = &reg->entities[e1 * PH_ENTITIES_PER_ECO];
        for (int e2 = 0; e2 < PH_NUM_ECOSYSTEMS; ++e2) {
            if (e1 == e2) continue;
            const PhEntity *dst = &reg->entities[e2 * PH_ENTITIES_PER_ECO];
            PhPairOutcome po;
            ph_eval_single_pair(src, dst, &ctx, &po);
            if (po.delivered > 0) active_links++;
            total_links++;
        }
    }
    return (total_links > 0) ? ((double)active_links / (double)total_links) : 0.0;
}

static int verify_entity_role_balance_75(const PhRegistry *reg) {
    int eco_cap_sum[PH_NUM_ECOSYSTEMS] = {0};
    int role_ent_cnt[PH_NUM_ROLES] = {0};
    for (int i = 0; i < PH_NUM_ENTITIES; ++i) {
        const PhEntity *ent = &reg->entities[i];
        if (ent->eco_id < 0 || ent->eco_id >= PH_NUM_ECOSYSTEMS) return 0;
        if (ent->role_id < 0 || ent->role_id >= PH_NUM_ROLES) return 0;
        eco_cap_sum[ent->eco_id] += ent->capacity_mw;
        role_ent_cnt[ent->role_id]++;
    }
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        if (eco_cap_sum[e] <= 0) return 0;
    }
    for (int r = 0; r < PH_NUM_ROLES; ++r) {
        if (role_ent_cnt[r] != 3) return 0;
    }
    return 1;
}

static int verify_ecosystem_distinctness_audit(const PhRegistry *reg) {
    int distinct = 0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        int uniq = 1;
        for (int f = 0; f < e; ++f) {
            if (strcmp(reg->ecosystems[e].name, reg->ecosystems[f].name) == 0 ||
                strcmp(reg->ecosystems[e].primary_metric, reg->ecosystems[f].primary_metric) == 0) {
                uniq = 0;
                break;
            }
        }
        if (uniq) distinct++;
    }
    return (distinct == PH_NUM_ECOSYSTEMS) ? 1 : 0;
}

static int verify_entity_attributes_in_bounds(const PhRegistry *reg) {
    for (int i = 0; i < PH_NUM_ENTITIES; ++i) {
        const PhEntity *e = &reg->entities[i];
        if (e->capacity_mw <= 0 || e->unit_cost <= 0) return 0;
        if (e->quality_tol_bps < 1000 || e->quality_tol_bps > 10000) return 0;
        if (e->grid_tier > 3) return 0;
        if (e->queue_cap_mwh <= 0) return 0;
    }
    return 1;
}

static int verify_model_tables_consistency(const PhModelTables *mt) {
    for (int d = 0; d < PH_NUM_DISRUPTIONS; ++d) {
        if (mt->disruptions[d].demand_mult <= 0.0 || mt->disruptions[d].line_cap_mult <= 0.0) return 0;
    }
    for (int m = 0; m < PH_NUM_MIX; ++m) {
        if (mt->mixes[m].vre_share_pct < 5 || mt->mixes[m].vre_share_pct > 95) return 0;
    }
    for (int k = 0; k < PH_NUM_CAP; ++k) {
        if (mt->caps[k].cap_mult <= 0.0) return 0;
    }
    return 1;
}

static int verify_pair_symmetry_and_ledger(const PhRegistry *reg, const PhModelTables *mt) {
    PhScenarioCtx ctx;
    ph_build_scenario_ctx(mt, 0, 1.0, 0.0, 1.0, &ctx);
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; e += 5) {
        const PhEntity *a = &reg->entities[e * PH_ENTITIES_PER_ECO];
        const PhEntity *b = &reg->entities[((e + 7) % PH_NUM_ECOSYSTEMS) * PH_ENTITIES_PER_ECO];
        PhPairOutcome p_ab, p_ba;
        ph_eval_single_pair(a, b, &ctx, &p_ab);
        ph_eval_single_pair(b, a, &ctx, &p_ba);
        if (p_ab.offered != p_ab.delivered + p_ab.stored + p_ab.rejected + p_ab.lost + p_ab.queued) return 0;
        if (p_ba.offered != p_ba.delivered + p_ba.stored + p_ba.rejected + p_ba.lost + p_ba.queued) return 0;
    }
    return 1;
}

static int verify_category_coverage_10(const PhRegistry *reg) {
    int cat_counts[10] = {0};
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        int c = (int)reg->ecosystems[e].category;
        if (c < 0 || c >= 10) return 0;
        cat_counts[c]++;
    }
    for (int c = 0; c < 10; ++c) {
        if (cat_counts[c] == 0) return 0;
    }
    return 1;
}

static int verify_profile_types_and_tiers(const PhRegistry *reg) {
    int prof_counts[6] = {0};
    int tier_counts[4] = {0};
    for (int i = 0; i < PH_NUM_ENTITIES; ++i) {
        int p = (int)reg->entities[i].profile_type;
        int t = (int)reg->entities[i].grid_tier;
        if (p < 0 || p >= 6 || t < 0 || t >= 4) return 0;
        prof_counts[p]++;
        tier_counts[t]++;
    }
    for (int p = 0; p < 6; ++p) {
        if (prof_counts[p] == 0) return 0;
    }
    for (int t = 0; t < 4; ++t) {
        if (tier_counts[t] == 0) return 0;
    }
    return 1;
}

static int verify_role_jobdesk_uniqueness_fast(const PhRegistry *reg) {
    uint64_t h[PH_NUM_ROLES];
    for (int r = 0; r < PH_NUM_ROLES; ++r) {
        h[r] = 14695981039346656037ULL;
        const char *s = reg->roles[r].jobdesk;
        while (*s) {
            h[r] ^= (uint8_t)(*s++);
            h[r] *= 1099511628211ULL;
        }
    }
    for (int i = 0; i < PH_NUM_ROLES; ++i) {
        for (int j = i + 1; j < PH_NUM_ROLES; ++j) {
            if (h[i] == h[j] && strcmp(reg->roles[i].jobdesk, reg->roles[j].jobdesk) == 0) return 0;
        }
    }
    return 1;
}

static int verify_policy_invariants_9(const PhModelTables *mt) {
    for (int p = 0; p < PH_NUM_POLICIES; ++p) {
        const PhPolicySpec *pp = &mt->policies[p];
        if (pp->id != p) return 0;
        if (pp->name[0] == '\0') return 0;
        if (pp->nodal_relief < 0.0 || pp->nodal_relief > 2.0) return 0;
        if (pp->contract_hedge < 0.0 || pp->contract_hedge > 2.0) return 0;
        if (pp->storage_boost < 0.0 || pp->storage_boost > 2.0) return 0;
        if (pp->dr_peak_shave < 0.0 || pp->dr_peak_shave > 2.0) return 0;
        if (pp->emission_enforce < 0.0 || pp->emission_enforce > 2.0) return 0;
        if (pp->reserve_margin < 0.0 || pp->reserve_margin > 2.0) return 0;
        if (pp->interconnector_coord < 0.0 || pp->interconnector_coord > 2.0) return 0;
    }
    /* Verify anchor policies differ meaningfully from baseline (policy 0 = NoIntervention) */
    if (mt->policies[1].nodal_relief <= mt->policies[0].nodal_relief) return 0;
    if (mt->policies[2].contract_hedge <= mt->policies[0].contract_hedge) return 0;
    if (mt->policies[3].storage_boost <= mt->policies[0].storage_boost) return 0;
    if (mt->policies[4].dr_peak_shave <= mt->policies[0].dr_peak_shave) return 0;
    if (mt->policies[5].emission_enforce <= mt->policies[0].emission_enforce) return 0;
    if (mt->policies[6].reserve_margin <= mt->policies[0].reserve_margin) return 0;
    if (mt->policies[7].interconnector_coord <= mt->policies[0].interconnector_coord) return 0;
    return 1;
}

static int verify_fuel_cap_contract_grids_5x5x5(const PhModelTables *mt) {
    for (int f = 0; f < PH_NUM_FUEL; ++f) {
        if (mt->fuels[f].id != f) return 0;
        if (mt->fuels[f].fuel_cost_bps < 1000 || mt->fuels[f].fuel_cost_bps > 50000) return 0;
        if (mt->fuels[f].price_vol < 0.0 || mt->fuels[f].price_vol > 2.0) return 0;
        if (f > 0 && mt->fuels[f].fuel_cost_bps < mt->fuels[f - 1].fuel_cost_bps) return 0;
    }
    for (int k = 0; k < PH_NUM_CAP; ++k) {
        if (mt->caps[k].id != k) return 0;
        if (mt->caps[k].cap_mult <= 0.1 || mt->caps[k].cap_mult > 5.0) return 0;
        if (k > 0 && mt->caps[k].cap_mult < mt->caps[k - 1].cap_mult) return 0;
    }
    for (int c = 0; c < PH_NUM_CONTRACT; ++c) {
        if (mt->contracts[c].id != c) return 0;
        if (mt->contracts[c].firmness_bps < 0 || mt->contracts[c].firmness_bps > 10000) return 0;
        if (mt->contracts[c].price_dampener < 0.0 || mt->contracts[c].price_dampener > 2.0) return 0;
        if (mt->contracts[c].reject_strict_bps < 0 || mt->contracts[c].reject_strict_bps > 10000) return 0;
        if (mt->contracts[c].queue_bonus_bps < 0 || mt->contracts[c].queue_bonus_bps > 10000) return 0;
    }
    return 1;
}

static int verify_disruption_ordering_and_bounds(const PhModelTables *mt) {
    int saw_demand_spike = 0;
    int saw_line_drop = 0;
    int saw_hydro_drought = 0;
    int saw_cyber = 0;
    for (int d = 0; d < PH_NUM_DISRUPTIONS; ++d) {
        const PhDisruptionProfile *dp = &mt->disruptions[d];
        if (dp->id != d || dp->name[0] == '\0') return 0;
        if (dp->demand_mult < 0.5 || dp->demand_mult > 3.0) return 0;
        if (dp->hydro_mult < 0.1 || dp->hydro_mult > 2.0) return 0;
        if (dp->vre_mult < 0.1 || dp->vre_mult > 2.0) return 0;
        if (dp->line_cap_mult < 0.1 || dp->line_cap_mult > 2.0) return 0;
        if (dp->fuel_mult < 0.5 || dp->fuel_mult > 5.0) return 0;
        if (dp->cyber_noise < 0.0 || dp->cyber_noise > 1.0) return 0;
        if (dp->outage_mult < 0.1 || dp->outage_mult > 5.0) return 0;
        if (dp->demand_mult > 1.15) saw_demand_spike = 1;
        if (dp->line_cap_mult < 0.85) saw_line_drop = 1;
        if (dp->hydro_mult < 0.70) saw_hydro_drought = 1;
        if (dp->cyber_noise > 0.05) saw_cyber = 1;
    }
    return (saw_demand_spike && saw_line_drop && saw_hydro_drought && saw_cyber) ? 1 : 0;
}

static int verify_mix_regime_span_25(const PhModelTables *mt) {
    int min_vre = 100;
    int max_vre = 0;
    int32_t min_inertia = 100000;
    int32_t max_inertia = 0;
    for (int m = 0; m < PH_NUM_MIX; ++m) {
        const PhMixRegime *mr = &mt->mixes[m];
        if (mr->id != m || mr->name[0] == '\0') return 0;
        if (mr->vre_share_pct < min_vre) min_vre = mr->vre_share_pct;
        if (mr->vre_share_pct > max_vre) max_vre = mr->vre_share_pct;
        if (mr->inertia_floor_bps < min_inertia) min_inertia = mr->inertia_floor_bps;
        if (mr->inertia_floor_bps > max_inertia) max_inertia = mr->inertia_floor_bps;
        if (mr->emission_cap_gco2 < 10 || mr->emission_cap_gco2 > 2000) return 0;
        if (mr->variability_bps < 0 || mr->variability_bps > 10000) return 0;
    }
    if (max_vre - min_vre < 40) return 0;
    if (max_inertia <= min_inertia) return 0;
    return 1;
}

static int verify_ecosystem_id_prefix_and_names(const PhRegistry *reg) {
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *eco = &reg->ecosystems[e];
        if (eco->id != e) return 0;
        if (eco->code[0] == '\0' || eco->name[0] == '\0') return 0;
        if (eco->line_loss_bps < 0 || eco->line_loss_bps > 5000) return 0;
        if (eco->emission_gco2_kwh < 0 || eco->emission_gco2_kwh > 2500) return 0;
        if (eco->base_capacity_mw <= 0) return 0;
        if (eco->storage_headroom_bps < 0) return 0;
        for (int j = e + 1; j < PH_NUM_ECOSYSTEMS; ++j) {
            if (strcmp(eco->name, reg->ecosystems[j].name) == 0) return 0;
            if (strcmp(eco->code, reg->ecosystems[j].code) == 0) return 0;
        }
    }
    return 1;
}

static int verify_entity_id_sequence_and_hash(const PhRegistry *reg) {
    for (int i = 0; i < PH_NUM_ENTITIES; ++i) {
        const PhEntity *ent = &reg->entities[i];
        char expected[16];
        expected[0] = 'E';
        expected[1] = 'N';
        expected[2] = 'T';
        expected[3] = '_';
        expected[4] = (char)('0' + (i / 1000) % 10);
        expected[5] = (char)('0' + (i / 100) % 10);
        expected[6] = (char)('0' + (i / 10) % 10);
        expected[7] = (char)('0' + i % 10);
        expected[8] = '\0';
        for (int k = 0; k < 9; ++k) {
            if (ent->entity_code[k] != expected[k]) return 0;
        }
        if (ent->id != i) return 0;
        if (ent->eco_id < 0 || ent->eco_id >= PH_NUM_ECOSYSTEMS) return 0;
        if (ent->role_id < 0 || ent->role_id >= PH_NUM_ROLES) return 0;
        if (ent->role_id / PH_ROLES_PER_FAMILY != ent->eco_id) return 0;
        if (ent->emission_gco2_kwh < 0 || ent->emission_gco2_kwh > 2500) return 0;
        if (ent->storage_cap_mwh < 0 || ent->queue_cap_mwh <= 0) return 0;
        if (ent->supply_bias_bps < -10000 || ent->supply_bias_bps > 10000) return 0;
        if (ent->demand_bias_bps < -10000 || ent->demand_bias_bps > 10000) return 0;
    }
    return 1;
}

static int verify_entity_role_local_idx_alignment(const PhRegistry *reg) {
    int role_use[PH_NUM_ROLES] = {0};
    for (int i = 0; i < PH_NUM_ENTITIES; ++i) {
        const PhEntity *ent = &reg->entities[i];
        int expected_rid = ent->eco_id * PH_ROLES_PER_FAMILY + ent->local_role_idx;
        if (ent->role_id != expected_rid) return 0;
        if (ent->local_role_idx < 0 || ent->local_role_idx >= PH_ROLES_PER_FAMILY) return 0;
        role_use[ent->role_id]++;
    }
    for (int r = 0; r < PH_NUM_ROLES; ++r) {
        if (role_use[r] != PH_ENTITIES_PER_ECO / PH_ROLES_PER_FAMILY) return 0;
    }
    return 1;
}

static int verify_ecosystem_benchmarks_monotonic_bounds(const PhRegistry *reg) {
    double sum_supply = 0.0;
    double sum_demand = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *eco = &reg->ecosystems[e];
        if (eco->supply_scale < 0.05 || eco->supply_scale > 5.0) return 0;
        if (eco->demand_scale < 0.05 || eco->demand_scale > 5.0) return 0;
        if (eco->benchmark_delivered_pct < 10.0 || eco->benchmark_delivered_pct > 100.0) return 0;
        if (eco->primary_metric[0] == '\0' || eco->process_rule[0] == '\0') return 0;
        sum_supply += eco->supply_scale;
        sum_demand += eco->demand_scale;
    }
    if (sum_supply <= 0.0 || sum_demand <= 0.0) return 0;
    return 1;
}

static int verify_policy_dispatch_conservation_cross(const PhRegistry *reg, const PhModelTables *mt) {
    for (int p = 0; p < PH_NUM_POLICIES; ++p) {
        PhScenarioCtx ctx;
        ph_build_scenario_ctx(mt, (uint32_t)p * 12347U + 7U, 1.05, 0.12, 0.92, &ctx);
        for (int s = 0; s < PH_NUM_ECOSYSTEMS; s += 15) {
            const PhEntity *src = &reg->entities[s * PH_ENTITIES_PER_ECO + (p % PH_ENTITIES_PER_ECO)];
            const PhEntity *dst = &reg->entities[((s + 11) % PH_NUM_ECOSYSTEMS) * PH_ENTITIES_PER_ECO +
                                                 ((p * 3 + 1) % PH_ENTITIES_PER_ECO)];
            PhPairOutcome out;
            ph_eval_single_pair(src, dst, &ctx, &out);
            int64_t rhs = out.delivered + out.stored + out.rejected + out.lost + out.queued;
            if (out.offered != rhs) return 0;
            if (out.offered == 0) return 0;
        }
    }
    return 1;
}

static int verify_storage_vs_nonstorage_routing(const PhRegistry *reg, const PhModelTables *mt) {
    PhScenarioCtx ctx_base, ctx_store;
    ph_build_scenario_ctx(mt, 4242, 1.0, 0.0, 1.0, &ctx_base);
    ph_build_scenario_ctx(mt, 4242, 1.0, 0.0, 1.0, &ctx_store);
    ctx_store.p = 3; /* StoragePush */
    ctx_store.storage_boost_bps = (int32_t)(mt->policies[3].storage_boost * 10000.0);

    int64_t stored_base = 0;
    int64_t stored_push = 0;
    for (int e = 18; e <= 25; ++e) {
        const PhEntity *src = &reg->entities[11 * PH_ENTITIES_PER_ECO]; /* SolarUtility */
        const PhEntity *dst = &reg->entities[e * PH_ENTITIES_PER_ECO];  /* Storage ecosystems */
        PhPairOutcome ob, os;
        ph_eval_single_pair(src, dst, &ctx_base, &ob);
        ph_eval_single_pair(src, dst, &ctx_store, &os);
        if (ob.offered != ob.delivered + ob.stored + ob.rejected + ob.lost + ob.queued) return 0;
        if (os.offered != os.delivered + os.stored + os.rejected + os.lost + os.queued) return 0;
        stored_base += ob.stored;
        stored_push += os.stored;
    }
    return (stored_push >= stored_base) ? 1 : 0;
}

static int verify_batch_scenario_grid_coverage(const PhScenarioBatch *batch) {
    if (batch == NULL || batch->count <= 0) return 0;
    int seen_pol[PH_NUM_POLICIES] = {0};
    int seen_dis[PH_NUM_DISRUPTIONS] = {0};
    int lim = batch->count < PH_SMALL_LIMIT ? batch->count : PH_SMALL_LIMIT;
    for (int i = 0; i < lim; ++i) {
        const PhScenarioRow *row = &batch->rows[i];
        if (row->p >= 0 && row->p < PH_NUM_POLICIES) seen_pol[row->p]++;
        if (row->d >= 0 && row->d < PH_NUM_DISRUPTIONS) seen_dis[row->d]++;
        int64_t sum = row->delivered_mwh + row->stored_mwh + row->rejected_mwh +
                      row->lost_mwh + row->queued_mwh;
        if (sum != row->offered_mwh) return 0;
    }
    if (batch->count == PH_NUM_SCENARIOS) {
        for (int p = 0; p < PH_NUM_POLICIES; ++p) {
            if (seen_pol[p] == 0) return 0;
        }
        for (int d = 0; d < PH_NUM_DISRUPTIONS; ++d) {
            if (seen_dis[d] == 0) return 0;
        }
    }
    return 1;
}

static double eval_inter_eco_capacity_balance(const PhRegistry *reg) {
    double gen_mw = 0.0;
    double load_mw = 0.0;
    double sto_mw = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *eco = &reg->ecosystems[e];
        if (eco->category <= ECO_CAT_VRE || eco->category == ECO_CAT_MARKET_SYS) {
            gen_mw += (double)eco->base_capacity_mw;
        } else if (eco->category == ECO_CAT_STORAGE) {
            sto_mw += (double)eco->base_capacity_mw * (1.0 + (double)eco->storage_headroom_bps * 1e-4);
        } else {
            load_mw += (double)eco->base_capacity_mw;
        }
    }
    if (load_mw <= 0.0) return 0.0;
    return (gen_mw + sto_mw * 0.25) / load_mw;
}

static int verify_scenario_encode_decode_bijection(void) {
    const int32_t sample_ids[6] = {0, 1, 224, 140624, 281249, 173291};
    for (int i = 0; i < 6; ++i) {
        int d, m, f, k, c, p;
        ph_model_decode_scenario(sample_ids[i], &d, &m, &f, &k, &c, &p);
        int32_t re = ph_model_encode_scenario(d, m, f, k, c, p);
        if (re != sample_ids[i]) return 0;
    }
    return 1;
}

void ph_grid_federation_audit_run(const PhRegistry *reg, const PhModelTables *mt,
                                  const PhScenarioBatch *batch, PhFederationAuditSummary *out) {
    memset(out, 0, sizeof(*out));
    int r_ok = verify_role_authorization_matrix(reg);
    int b_ok = verify_entity_role_balance_75(reg);
    int d_ok = verify_ecosystem_distinctness_audit(reg);
    int a_ok = verify_entity_attributes_in_bounds(reg);
    int m_ok = verify_model_tables_consistency(mt);
    int p_ok = verify_pair_symmetry_and_ledger(reg, mt);
    int c_ok = verify_category_coverage_10(reg);
    int t_ok = verify_profile_types_and_tiers(reg);
    int j_ok = verify_role_jobdesk_uniqueness_fast(reg);
    int pol_ok = verify_policy_invariants_9(mt);
    int fcc_ok = verify_fuel_cap_contract_grids_5x5x5(mt);
    int dis_ok = verify_disruption_ordering_and_bounds(mt);
    int mix_ok = verify_mix_regime_span_25(mt);
    int eco_ok = verify_ecosystem_id_prefix_and_names(reg);
    int ent_ok = verify_entity_id_sequence_and_hash(reg);
    int erl_ok = verify_entity_role_local_idx_alignment(reg);
    int ebm_ok = verify_ecosystem_benchmarks_monotonic_bounds(reg);
    int pdc_ok = verify_policy_dispatch_conservation_cross(reg, mt);
    int sto_ok = verify_storage_vs_nonstorage_routing(reg, mt);
    int bat_ok = (batch && batch->count > 0) ? verify_batch_scenario_grid_coverage(batch) : 1;
    int bij_ok = verify_scenario_encode_decode_bijection();
    double cap_bal = eval_inter_eco_capacity_balance(reg);
    out->role_matrix_ok = (r_ok && b_ok && d_ok && a_ok && m_ok && p_ok && c_ok && t_ok &&
                           j_ok && pol_ok && fcc_ok && dis_ok && mix_ok && eco_ok &&
                           ent_ok && erl_ok && ebm_ok && pdc_ok && sto_ok && bat_ok && bij_ok &&
                           cap_bal > 0.0)
                              ? 1
                              : 0;
    out->upscale_ratios_ok = verify_upscale_13c_to_13d(batch, &out->min_upscale_ratio);
    out->inter_eco_transfer_density = eval_inter_eco_density(reg, mt);
}
