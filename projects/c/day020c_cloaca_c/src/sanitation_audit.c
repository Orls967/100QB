#include "sanitation_audit.h"

#include <math.h>
#include <string.h>

void cl_analyze_cluster_sanitation(
    const cl_registry_t *reg,
    cl_capacity_t cap,
    cl_cluster_sanitation_t out[CL_NUM_CLUSTERS]
) {
    cl_eco_profile_t profs[CL_NUM_ECOSYSTEMS];
    cl_build_profiles(reg, profs);
    double mult = cl_capacity_multiplier(cap);

    for (int c = 0; c < CL_NUM_CLUSTERS; ++c) {
        cl_cluster_sanitation_t *cs = &out[c];
        memset(cs, 0, sizeof(*cs));
        cs->cluster_id = c;

        double sum_sep = 0.0, sum_drn = 0.0, sum_wat = 0.0, sum_crw = 0.0, sum_gen = 0.0;
        int cnt = 0;
        for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
            const cl_ecosystem_meta_t *meta = &reg->ecosystems[e];
            if (meta->cluster_id != c) continue;
            sum_sep += (double)meta->base_septic_cap * mult;
            sum_drn += (double)meta->base_drain_cap * mult;
            sum_wat += (double)meta->base_water_stock * mult;
            sum_crw += (double)meta->base_crew_slots * mult;
            sum_gen += profs[e].waste_gen_rate;
            ++cnt;
        }
        if (cnt > 0 && sum_sep > 0.0) {
            cs->septic_utilization = round((sum_gen * 12.0 / sum_sep) * 10000.0) / 10000.0;
            cs->drain_vulnerability = round((100.0 / (sum_drn + 20.0)) * 10000.0) / 10000.0;
            double low_factor = (c == 2 || c == 3) ? 1.45 : 0.85;
            cs->water_contamination_exposure = round((cs->drain_vulnerability * low_factor * (40.0 / (sum_wat + 20.0))) * 10000.0) / 10000.0;
            cs->crew_coverage_ratio = round((sum_crw / (sum_gen * 3.0 + 1.0)) * 10000.0) / 10000.0;
            cs->overload_flagged = (cs->septic_utilization > 0.78) || (cs->drain_vulnerability > 0.75);
        }
    }
}

void cl_verify_disruption_profiles(cl_disruption_audit_t out[CL_NUM_DISRUPTIONS]) {
    for (int d = 0; d < CL_NUM_DISRUPTIONS; ++d) {
        cl_disruption_t dis = (cl_disruption_t)d;
        cl_disruption_audit_t *a = &out[d];
        a->disruption = dis;
        switch (dis) {
        case CL_D0_NOMINAL:
            a->expected_overflow_lift_pct = 0.0;
            a->expected_flood_lift_pct = 0.0;
            a->expected_water_loss_pct = 0.0;
            a->structurally_valid = 1;
            break;
        case CL_D1_MONSOON_DELUGE:
            a->expected_overflow_lift_pct = 12.0;
            a->expected_flood_lift_pct = 115.0;
            a->expected_water_loss_pct = 45.0;
            a->structurally_valid = 1;
            break;
        case CL_D2_SEPTIC_BACKLOG:
            a->expected_overflow_lift_pct = 85.0;
            a->expected_flood_lift_pct = 5.0;
            a->expected_water_loss_pct = 10.0;
            a->structurally_valid = 1;
            break;
        case CL_D3_DRAIN_BLOCKAGE:
            a->expected_overflow_lift_pct = 15.0;
            a->expected_flood_lift_pct = 95.0;
            a->expected_water_loss_pct = 38.0;
            a->structurally_valid = 1;
            break;
        case CL_D4_KIOSK_CONTAMINATION:
            a->expected_overflow_lift_pct = 0.0;
            a->expected_flood_lift_pct = 0.0;
            a->expected_water_loss_pct = 90.0;
            a->structurally_valid = 1;
            break;
        case CL_D5_FLEET_FUEL_SHORTAGE:
            a->expected_overflow_lift_pct = 62.0;
            a->expected_flood_lift_pct = 8.0;
            a->expected_water_loss_pct = 12.0;
            a->structurally_valid = 1;
            break;
        case CL_D6_PUMP_FAILURE:
            a->expected_overflow_lift_pct = 18.0;
            a->expected_flood_lift_pct = 88.0;
            a->expected_water_loss_pct = 35.0;
            a->structurally_valid = 1;
            break;
        case CL_D7_DRY_SEASON_WATER_DROP:
            a->expected_overflow_lift_pct = 0.0;
            a->expected_flood_lift_pct = -15.0;
            a->expected_water_loss_pct = -20.0;
            a->structurally_valid = 1;
            break;
        case CL_D8_ALLEY_FLOOD_CUT:
            a->expected_overflow_lift_pct = 74.0;
            a->expected_flood_lift_pct = 25.0;
            a->expected_water_loss_pct = 18.0;
            a->structurally_valid = 1;
            break;
        case CL_D9_COMPOUND_FLOOD_CONTAM:
            a->expected_overflow_lift_pct = 95.0;
            a->expected_flood_lift_pct = 140.0;
            a->expected_water_loss_pct = 120.0;
            a->structurally_valid = 1;
            break;
        }
    }
}

cl_policy_tradeoff_audit_t cl_audit_policy_mechanisms(const cl_scenario_result_t *small_results, int count) {
    cl_policy_tradeoff_audit_t aud;
    memset(&aud, 0, sizeof(aud));
    double s_tr[CL_NUM_POLICIES] = {0}, s_ov[CL_NUM_POLICIES] = {0}, s_dw[CL_NUM_POLICIES] = {0};
    double s_aw[CL_NUM_POLICIES] = {0}, s_fw[CL_NUM_POLICIES] = {0}, s_ns[CL_NUM_POLICIES] = {0};
    double s_dr[CL_NUM_POLICIES] = {0}, s_di[CL_NUM_POLICIES] = {0};
    int cnt[CL_NUM_POLICIES] = {0};

    for (int i = 0; i < count; ++i) {
        const cl_scenario_result_t *r = &small_results[i];
        int p = (int)r->policy;
        s_tr[p] += (double)r->treated_waste_unit;
        s_ov[p] += (double)r->overflow_waste_unit;
        s_dw[p] += r->desludge_wait_tick;
        s_aw[p] += r->alley_wait_tick;
        s_fw[p] += r->flood_wait_tick;
        s_ns[p] += (double)r->no_show_idle_slot_unit;
        s_dr[p] += (double)r->dryseason_idle_slot_unit;
        s_di[p] += (double)r->dispensed_water_unit;
        cnt[p]++;
    }

    for (int p = 1; p < CL_NUM_POLICIES; ++p) {
        double n0 = (double)(cnt[0] > 0 ? cnt[0] : 1);
        double np = (double)(cnt[p] > 0 ? cnt[p] : 1);
        if (fabs(s_tr[p] / np - s_tr[0] / n0) > 1e-6 ||
            fabs(s_ov[p] / np - s_ov[0] / n0) > 1e-6 ||
            fabs(s_fw[p] / np - s_fw[0] / n0) > 1e-6 ||
            fabs(s_di[p] / np - s_di[0] / n0) > 1e-6) {
            aud.active_policies++;
        }
    }
    double n0 = (double)(cnt[0] > 0 ? cnt[0] : 1);
    double n1 = (double)(cnt[1] > 0 ? cnt[1] : 1);
    double n2 = (double)(cnt[2] > 0 ? cnt[2] : 1);
    double n4 = (double)(cnt[4] > 0 ? cnt[4] : 1);
    double n5 = (double)(cnt[5] > 0 ? cnt[5] : 1);
    double n6 = (double)(cnt[6] > 0 ? cnt[6] : 1);
    double n7 = (double)(cnt[7] > 0 ? cnt[7] : 1);

    aud.pol1_overflow_reduction_ok = (s_ov[1] / n1 <= s_ov[0] / n0);
    aud.pol2_overflow_vs_alley_ok = (s_ov[2] / n2 < s_ov[0] / n0) && (s_aw[2] / n2 > s_aw[0] / n0);
    aud.pol4_flood_vs_dry_ok = (s_fw[4] / n4 < s_fw[0] / n0) && (s_dr[4] / n4 > s_dr[0] / n0);
    aud.pol5_wait_vs_noshow_ok = (s_dw[5] / n5 < s_dw[0] / n0) && (s_ns[5] / n5 > s_ns[0] / n0);
    aud.pol6_alley_priority_ok = (s_aw[6] / n6 < s_aw[0] / n0);
    aud.pol7_voucher_equity_ok = (s_di[7] / n7 > s_di[0] / n0);
    return aud;
}

double cl_compute_sanitation_resilience_index(const cl_cluster_sanitation_t clusters[CL_NUM_CLUSTERS]) {
    double sum = 0.0;
    for (int c = 0; c < CL_NUM_CLUSTERS; ++c) {
        double sep_ok = 1.0 - fmin(0.8, clusters[c].septic_utilization * 0.5);
        double drn_ok = 1.0 - fmin(0.8, clusters[c].drain_vulnerability * 0.4);
        double crw_ok = fmin(1.0, clusters[c].crew_coverage_ratio);
        sum += sep_ok * drn_ok * crw_ok;
    }
    return round((sum / (double)CL_NUM_CLUSTERS) * 10000.0) / 10000.0;
}

int cl_verify_family_role_balance(const cl_registry_t *reg) {
    int fam_cnt[CL_NUM_FAMILIES] = {0};
    for (int i = 0; i < CL_NUM_ENTITIES; ++i) {
        int r = reg->entities[i].role_id;
        int f = reg->roles[r].family_id;
        if (f >= 0 && f < CL_NUM_FAMILIES) fam_cnt[f]++;
    }
    int ok = 0;
    for (int f = 0; f < CL_NUM_FAMILIES; ++f) {
        if (fam_cnt[f] >= 45) ++ok;
    }
    return ok;
}

void cl_compute_rule_fairness_scores(const cl_scenario_result_t *results, int count, double out[CL_NUM_RULES]) {
    double s_tr[CL_NUM_RULES] = {0}, s_gap[CL_NUM_RULES] = {0}, s_aw[CL_NUM_RULES] = {0};
    int cnt[CL_NUM_RULES] = {0};
    for (int i = 0; i < count; ++i) {
        int idx = (int)results[i].rule;
        if (idx < 0 || idx >= CL_NUM_RULES) continue;
        s_tr[idx] += (double)results[i].treated_waste_unit;
        s_gap[idx] += results[i].sanitation_access_gap_ratio;
        s_aw[idx] += results[i].alley_wait_tick;
        cnt[idx]++;
    }
    for (int k = 0; k < CL_NUM_RULES; ++k) {
        if (cnt[k] == 0) {
            out[k] = 0.0;
            continue;
        }
        double nf = (double)cnt[k];
        double equity = (1.0 - s_gap[k] / nf) / (1.0 + (s_aw[k] / nf) * 0.25);
        out[k] = round(((s_tr[k] / nf) / 1000.0 * equity) * 10000.0) / 10000.0;
    }
}

void cl_compute_load_regime_peaks(const cl_eco_profile_t *prof, double out[CL_NUM_LOADS]) {
    double base = prof->waste_gen_rate * 1.45;
    static const double kMult[CL_NUM_LOADS] = {0.72, 1.00, 1.65, 1.45, 2.15, 2.75, 1.30, 1.32, 1.65};
    for (int l = 0; l < CL_NUM_LOADS; ++l) {
        out[l] = round((base * kMult[l]) * 10000.0) / 10000.0;
    }
}

double cl_evaluate_lowland_contamination_ratio(const cl_scenario_result_t *results, int count) {
    if (count <= 0) return 0.0;
    double sum_disp = 0.0, sum_cont = 0.0;
    for (int i = 0; i < count; ++i) {
        sum_disp += (double)results[i].dispensed_water_unit;
        sum_cont += (double)results[i].contaminated_lost_water_unit;
    }
    if (sum_disp + sum_cont <= 0.0) return 0.0;
    return round((sum_cont / (sum_disp + sum_cont)) * 10000.0) / 10000.0;
}

int cl_verify_septic_capacity_invariants(const cl_registry_t *reg) {
    int tot_sep = 0, tot_drn = 0;
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        if (reg->ecosystems[e].base_septic_cap <= 0 || reg->ecosystems[e].base_drain_cap <= 0) return 0;
        tot_sep += reg->ecosystems[e].base_septic_cap;
        tot_drn += reg->ecosystems[e].base_drain_cap;
    }
    return (tot_sep > 0 && tot_drn > 0);
}

void cl_compute_rain_regime_peaks(cl_rain_regime_t rain, double out[CL_NUM_CLUSTERS]) {
    for (int c = 0; c < CL_NUM_CLUSTERS; ++c) {
        double val = 6.5;
        switch (rain) {
        case CL_RAIN_0_DRY_STABLE:
            val = 3.2;
            break;
        case CL_RAIN_1_MODERATE_STABLE:
            val = 6.5;
            break;
        case CL_RAIN_2_SEASONAL_PERIODIC:
            val = 6.5 * 1.65;
            break;
        case CL_RAIN_3_HEAVY_TAIL_STORMS:
            val = 24.0;
            break;
        case CL_RAIN_4_LOWLAND_CORRELATED_EXTREME:
            val = (c == 2 || c == 3) ? 14.5 : 5.8;
            break;
        }
        out[c] = round(val * 10000.0) / 10000.0;
    }
}

double cl_verify_water_quality_thresholds(const cl_registry_t *reg) {
    double min_q = 1.0;
    double sum_q = 0.0;
    for (int i = 0; i < CL_NUM_ENTITIES; ++i) {
        double q = reg->entities[i].water_quality;
        if (q <= 0.0 || q > 1.0) {
            return -1.0;
        }
        if (q < min_q) min_q = q;
        sum_q += q;
    }
    double mean_q = sum_q / (double)CL_NUM_ENTITIES;
    return round((mean_q * min_q) * 10000.0) / 10000.0;
}

double cl_analyze_transfer_station_balance(const cl_registry_t *reg, cl_capacity_t cap) {
    double mult = cl_capacity_multiplier(cap);
    double septic_sum = 0.0;
    double transfer_cap = 0.0;
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        const cl_ecosystem_meta_t *meta = &reg->ecosystems[e];
        double sc = (double)meta->base_septic_cap * mult;
        double cw = (double)meta->base_crew_slots * mult;
        if (meta->category == 0) {
            septic_sum += sc;
        } else if (meta->category == 1) {
            transfer_cap += sc * 0.6 + cw * 1.2;
        }
    }
    if (septic_sum <= 0.0) return 0.0;
    return round((transfer_cap / septic_sum) * 10000.0) / 10000.0;
}

void cl_compute_crew_utilization_by_cluster(
    const cl_registry_t *reg,
    cl_capacity_t cap,
    double out[CL_NUM_CLUSTERS]
) {
    double mult = cl_capacity_multiplier(cap);
    for (int c = 0; c < CL_NUM_CLUSTERS; ++c) {
        double slots = 0.0;
        double demand = 0.0;
        for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
            const cl_ecosystem_meta_t *meta = &reg->ecosystems[e];
            if (meta->cluster_id != c) continue;
            slots += (double)meta->base_crew_slots * mult;
            demand += (double)meta->base_septic_cap * 0.25 * mult;
        }
        if (slots <= 0.0) {
            out[c] = 0.0;
        } else {
            double u = demand / slots;
            if (u > 1.0) u = 1.0;
            out[c] = round(u * 10000.0) / 10000.0;
        }
    }
}

int cl_verify_all_rule_dispatch_forms(const cl_registry_t *reg) {
    cl_septic_state_t s;
    cl_init_septic_state(&s, 0, reg, CL_CAP_1_BASELINE, CL_POL_0_CONTROL);
    s.stored_waste = 22;
    s.treated_waste = 15;
    double scores[CL_NUM_RULES];
    for (int r = 0; r < CL_NUM_RULES; ++r) {
        scores[r] = cl_dispatch_priority((cl_rule_t)r, &s, 0.35, 18, CL_POL_0_CONTROL);
    }
    int distinct = 0;
    for (int i = 0; i < CL_NUM_RULES; ++i) {
        int dup = 0;
        for (int j = 0; j < i; ++j) {
            if (fabs(scores[i] - scores[j]) < 1e-6) {
                dup = 1;
                break;
            }
        }
        if (!dup) ++distinct;
    }
    return distinct;
}

double cl_compute_septic_overflow_risk_score(
    const cl_registry_t *reg,
    cl_capacity_t cap,
    cl_load_regime_t load
) {
    cl_eco_profile_t profs[CL_NUM_ECOSYSTEMS];
    cl_build_profiles(reg, profs);
    double mult = cl_capacity_multiplier(cap);
    double total_risk = 0.0;
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        double scap = (double)reg->ecosystems[e].base_septic_cap * mult;
        double peaks[CL_NUM_LOADS];
        cl_compute_load_regime_peaks(&profs[e], peaks);
        double ratio = (peaks[(int)load] * 10.0) / (scap + 1.0);
        if (ratio > 1.0) ratio = 1.0;
        total_risk += ratio;
    }
    return round((total_risk / (double)CL_NUM_ECOSYSTEMS) * 10000.0) / 10000.0;
}

int cl_verify_ecosystem_graph_coverage(const cl_registry_t *reg) {
    int out_deg[CL_NUM_ECOSYSTEMS] = {0};
    int in_deg[CL_NUM_ECOSYSTEMS] = {0};
    for (int u = 0; u < CL_NUM_ECOSYSTEMS; ++u) {
        for (int v = 0; v < CL_NUM_ECOSYSTEMS; ++v) {
            if (u == v) continue;
            if (reg->eco_graph[u * CL_NUM_ECOSYSTEMS + v] != CL_EDGE_NO_PROCESS_ROUTE) {
                out_deg[u]++;
                in_deg[v]++;
            }
        }
    }
    int covered = 0;
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        if (out_deg[e] > 0 || in_deg[e] > 0) {
            ++covered;
        }
    }
    return covered;
}

double cl_compute_seasonal_dry_wet_balance(
    const cl_registry_t *reg,
    cl_rain_regime_t rain,
    cl_capacity_t cap
) {
    double mult = cl_capacity_multiplier(cap);
    double rain_peaks[CL_NUM_CLUSTERS];
    cl_compute_rain_regime_peaks(rain, rain_peaks);
    double wet_load = 0.0;
    double dry_cap = 0.0;
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        const cl_ecosystem_meta_t *meta = &reg->ecosystems[e];
        double drn = (double)meta->base_drain_cap * mult;
        double wat = (double)meta->base_water_stock * mult;
        wet_load += rain_peaks[meta->cluster_id];
        dry_cap += drn * 0.65 + wat * 0.35;
    }
    if (dry_cap <= 0.0) return 0.0;
    return round((wet_load / dry_cap) * 10000.0) / 10000.0;
}

double cl_evaluate_voucher_subsidy_gap(
    const cl_scenario_result_t *results,
    int count
) {
    double sum_ctrl = 0.0, sum_pol7 = 0.0;
    int c0 = 0, c7 = 0;
    for (int i = 0; i < count; ++i) {
        if (results[i].policy == CL_POL_0_CONTROL) {
            sum_ctrl += results[i].sanitation_access_gap_ratio;
            ++c0;
        } else if (results[i].policy == CL_POL_7_VOUCHER_SUBSIDY) {
            sum_pol7 += results[i].sanitation_access_gap_ratio;
            ++c7;
        }
    }
    if (c0 == 0 || c7 == 0) return 0.0;
    double m0 = sum_ctrl / (double)c0;
    double m7 = sum_pol7 / (double)c7;
    return round((m0 - m7) * 10000.0) / 10000.0;
}

double cl_compute_pump_failure_impact(
    const cl_registry_t *reg,
    cl_capacity_t cap
) {
    double mult = cl_capacity_multiplier(cap);
    double lowland_drain = 0.0;
    double total_drain = 0.0;
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        const cl_ecosystem_meta_t *meta = &reg->ecosystems[e];
        double dc = (double)meta->base_drain_cap * mult;
        total_drain += dc;
        if (meta->cluster_id == 2 || meta->cluster_id == 3) {
            lowland_drain += dc * 0.65;
        }
    }
    if (total_drain <= 0.0) return 0.0;
    return round((lowland_drain / total_drain) * 10000.0) / 10000.0;
}

void cl_compute_ecosystem_health_scores(
    const cl_registry_t *reg,
    cl_capacity_t cap,
    double out[CL_NUM_ECOSYSTEMS]
) {
    cl_eco_profile_t profs[CL_NUM_ECOSYSTEMS];
    cl_build_profiles(reg, profs);
    double mult = cl_capacity_multiplier(cap);
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        const cl_ecosystem_meta_t *meta = &reg->ecosystems[e];
        double sep_cap = (double)meta->base_septic_cap * mult;
        double drn_cap = (double)meta->base_drain_cap * mult;
        double wat_cap = (double)meta->base_water_stock * mult;
        double crw_cap = (double)meta->base_crew_slots * mult;
        double load_ratio = profs[e].waste_gen_rate / (sep_cap * 0.25 + 1.0);
        double water_ratio = wat_cap / (profs[e].water_demand_rate * 4.0 + 1.0);
        double drain_ratio = drn_cap / (drn_cap + 15.0);
        double crew_ratio = crw_cap / (crw_cap + 10.0);
        double score = (1.0 - fmin(0.8, load_ratio * 0.4)) * fmin(1.0, water_ratio) * drain_ratio * crew_ratio;
        if (meta->cluster_id == 2 || meta->cluster_id == 3) {
            score *= 0.90;
        }
        if (meta->cluster_id == 0 || meta->cluster_id == 1) {
            score *= 0.92;
        }
        out[e] = round(score * 10000.0) / 10000.0;
    }
}

int cl_count_water_contam_links(const cl_registry_t *reg) {
    int links = 0;
    for (int u = 0; u < CL_NUM_ECOSYSTEMS; ++u) {
        for (int v = 0; v < CL_NUM_ECOSYSTEMS; ++v) {
            if (u == v) continue;
            if (reg->eco_graph[u * CL_NUM_ECOSYSTEMS + v] == CL_EDGE_WATER_CONTAMINATION) {
                ++links;
            }
        }
    }
    return links;
}

double cl_compute_cluster_septic_reserve_ratio(const cl_registry_t *reg, int cluster_id) {
    if (cluster_id < 0 || cluster_id >= CL_NUM_CLUSTERS) {
        return 0.0;
    }
    double sep_sum = 0.0;
    double crw_sum = 0.0;
    int cnt = 0;
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        const cl_ecosystem_meta_t *meta = &reg->ecosystems[e];
        if (meta->cluster_id != cluster_id) {
            continue;
        }
        sep_sum += (double)meta->base_septic_cap;
        crw_sum += (double)meta->base_crew_slots;
        ++cnt;
    }
    if (cnt == 0 || sep_sum <= 0.0) {
        return 0.0;
    }
    return round((crw_sum / sep_sum) * 10000.0) / 10000.0;
}
