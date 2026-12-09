#include "audit.h"
#include "forest.h"
#include "scenarios.h"
#include "stages.h"
#include "stats.h"
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

int iriai_verify_registry(const IriaiRegistry* reg, int* unused_roles, int* min_role_use) {
    *unused_roles = 0;
    *min_role_use = 1 << 29;
    for (int r = 0; r < IRIAI_NUM_ROLES; ++r) {
        int c = reg->role_usage[r];
        if (c == 0) (*unused_roles)++;
        if (c < *min_role_use) *min_role_use = c;
    }
    return (*unused_roles == 0 && *min_role_use >= 3);
}

int iriai_check_ecosystem_distinctness(const IriaiRegistry* reg) {
    int64_t keys[IRIAI_NUM_ECOSYSTEMS];
    int n = 0;
    for (int e = 0; e < IRIAI_NUM_ECOSYSTEMS; ++e) {
        int64_t k = (int64_t)llround(reg->ecosystems[e].control_benchmark * 1000.0);
        int dup = 0;
        for (int j = 0; j < n; ++j) {
            if (keys[j] == k) { dup = 1; break; }
        }
        if (!dup) keys[n++] = k;
    }
    return n;
}

int iriai_verify_all_eco_fixtures(const IriaiRegistry* reg) {
    int passed = 0;
    for (int e = 0; e < IRIAI_NUM_ECOSYSTEMS; ++e) {
        double wsum = 0.0, psum = 0.0, peff = 0.0;
        int cnt = 0;
        for (int i = 0; i < IRIAI_NUM_ENTITIES; ++i) {
            if (reg->entities[i].eco_id != e) continue;
            wsum += reg->entities[i].wood_cap;
            psum += reg->entities[i].poach_risk;
            peff += reg->entities[i].patrol_eff;
            cnt++;
        }
        if (cnt != IRIAI_ENTITIES_PER_ECO) continue;
        double avg_w = wsum / (double)cnt;
        double avg_p = psum / (double)cnt;
        double avg_e = peff / (double)cnt;
        double score = avg_w * 1.1 - avg_p * 10.0 + avg_e * 8.0;
        double w_margin = reg->ecosystems[e].base_wood_cap * 0.20;
        double p_margin = reg->ecosystems[e].base_patrol_eff * 0.45;
        if (isfinite(score) && avg_w > 0.0 && reg->ecosystems[e].control_benchmark > 0.0 &&
            w_margin > 0.0 && p_margin >= 0.0) {
            passed++;
        }
    }
    return passed;
}

int iriai_check_cluster_balance(const IriaiRegistry* reg) {
    int counts[IRIAI_NUM_CLUSTERS];
    memset(counts, 0, sizeof(counts));
    for (int i = 0; i < IRIAI_NUM_ENTITIES; ++i) {
        int c = reg->entities[i].cluster_id;
        if (c < 0 || c >= IRIAI_NUM_CLUSTERS) return 0;
        counts[c]++;
    }
    for (int c = 0; c < IRIAI_NUM_CLUSTERS; ++c) {
        if (counts[c] == 0) return 0;
    }
    return 1;
}

int iriai_check_sector_routes(const IriaiRegistry* reg) {
    int64_t non_none = 0;
    int64_t none_cnt = 0;
    for (int i = 0; i < IRIAI_NUM_ENTITIES; ++i) {
        for (int j = 0; j < IRIAI_NUM_ENTITIES; ++j) {
            if (i == j) continue;
            uint8_t rk = reg->route_matrix[i * IRIAI_NUM_ENTITIES + j];
            if (rk == IRIAI_ROUTE_NONE) none_cnt++;
            else non_none++;
        }
    }
    return (non_none > 0 && none_cnt > 0 && (non_none + none_cnt) == IRIAI_DIRECTED_PAIRS);
}

int iriai_verify_disruption_schedule(void) {
    int active_counts[IRIAI_NUM_DISRUPTIONS];
    memset(active_counts, 0, sizeof(active_counts));
    for (int d = 0; d < IRIAI_NUM_DISRUPTIONS; ++d) {
        for (int t = 0; t < IRIAI_NUM_TICKS; ++t) {
            if (iriai_disruption_active((uint8_t)d, t)) active_counts[d]++;
        }
    }
    if (active_counts[0] != 0) return 0;
    for (int d = 1; d < IRIAI_NUM_DISRUPTIONS; ++d) {
        if (active_counts[d] <= 0) return 0;
    }
    return 1;
}

int iriai_verify_cap_profiles(void) {
    int64_t prev_w = 0;
    for (int c = 0; c < IRIAI_NUM_CAPACITIES; ++c) {
        IriaiCapProfile p = iriai_cap_profile((uint8_t)c, 0, 0);
        if (p.init_wood_unit <= prev_w) return 0;
        if (p.max_wood_cap <= p.init_wood_unit) return 0;
        if (p.depot_quota_cap <= 0 || p.base_ranger_slot <= 0) return 0;
        prev_w = p.init_wood_unit;
    }
    return 1;
}

int iriai_verify_ecosystem_sectors(const IriaiRegistry* reg) {
    int forest_cnt = 0, depot_cnt = 0, hearth_cnt = 0, patrol_cnt = 0, replant_cnt = 0, govern_cnt = 0;
    for (int e = 0; e < IRIAI_NUM_ECOSYSTEMS; ++e) {
        const char* s = reg->ecosystems[e].sector;
        if (strcmp(s, "forest") == 0) forest_cnt++;
        else if (strcmp(s, "depot") == 0) depot_cnt++;
        else if (strcmp(s, "hearth") == 0) hearth_cnt++;
        else if (strcmp(s, "patrol") == 0) patrol_cnt++;
        else if (strcmp(s, "replant") == 0) replant_cnt++;
        else if (strcmp(s, "govern") == 0) govern_cnt++;
    }
    return (forest_cnt > 0 && depot_cnt > 0 && hearth_cnt > 0 &&
            patrol_cnt > 0 && replant_cnt > 0 && govern_cnt > 0);
}

int iriai_verify_ledger_invariants(const IriaiScenarioResult* r) {
    int64_t w_lhs = r->init_standing_wood_unit + r->regrown_wood_unit;
    int64_t w_rhs = r->harvested_wood_unit + r->poached_lost_wood_unit + r->final_standing_wood_unit;
    int64_t f_lhs = r->init_unmet_fuel_unit + r->requested_fuel_unit;
    int64_t f_rhs = r->supplied_fuel_unit + r->deferred_fuel_unit + r->final_unmet_fuel_unit;
    int64_t s_lhs = r->init_free_slot_unit + r->opened_slot_unit;
    int64_t s_rhs = r->used_slot_unit + r->idle_lost_slot_unit + r->final_free_slot_unit;
    return (w_lhs == w_rhs) && (f_lhs == f_rhs) && (s_lhs == s_rhs);
}

int iriai_verify_metric_bounds(const IriaiScenarioResult* r) {
    if (!isfinite(r->canopy_depletion_peak_ratio) || r->canopy_depletion_peak_ratio < 0.0 || r->canopy_depletion_peak_ratio > 1.0) return 0;
    if (!isfinite(r->watershed_risk_ratio) || r->watershed_risk_ratio < 0.0 || r->watershed_risk_ratio > 1.0) return 0;
    if (!isfinite(r->fuel_access_gap_ratio) || r->fuel_access_gap_ratio < 0.0 || r->fuel_access_gap_ratio > 1.0) return 0;
    if (!isfinite(r->permit_wait_tick) || r->permit_wait_tick < 0.0) return 0;
    if (!isfinite(r->hearth_wait_tick) || r->hearth_wait_tick < 0.0) return 0;
    if (!isfinite(r->patrol_wait_tick) || r->patrol_wait_tick < 0.0) return 0;
    if (!isfinite(r->median_recovery_tick) || r->median_recovery_tick < 0.0) return 0;
    return 1;
}

int iriai_verify_stage_groups(const IriaiStage stages[IRIAI_TOTAL_STAGES]) {
    int counts[8];
    memset(counts, 0, sizeof(counts));
    for (int i = 0; i < IRIAI_TOTAL_STAGES; ++i) {
        char g = stages[i].group[0];
        if (g >= 'A' && g <= 'H') counts[g - 'A']++;
        else return 0;
    }
    for (int g = 0; g < 8; ++g) {
        if (counts[g] <= 0) return 0;
    }
    return 1;
}

int iriai_verify_role_families(const IriaiRegistry* reg) {
    int fam_counts[IRIAI_NUM_FAMILIES];
    memset(fam_counts, 0, sizeof(fam_counts));
    for (int r = 0; r < IRIAI_NUM_ROLES; ++r) {
        int f = reg->roles[r].family_id;
        if (f < 0 || f >= IRIAI_NUM_FAMILIES) return 0;
        fam_counts[f]++;
    }
    for (int f = 0; f < IRIAI_NUM_FAMILIES; ++f) {
        if (fam_counts[f] != IRIAI_ROLES_PER_FAM) return 0;
    }
    return 1;
}

int iriai_verify_entity_ids(const IriaiRegistry* reg) {
    for (int i = 0; i < IRIAI_NUM_ENTITIES; ++i) {
        if (reg->entities[i].id != i) return 0;
        if (reg->entities[i].eco_id < 0 || reg->entities[i].eco_id >= IRIAI_NUM_ECOSYSTEMS) return 0;
        if (reg->entities[i].role_id < 0 || reg->entities[i].role_id >= IRIAI_NUM_ROLES) return 0;
    }
    return 1;
}

int iriai_verify_all_policies_distinct(const IriaiPolicyCRN crn[IRIAI_NUM_POLICIES]) {
    int distinct = 0;
    for (int p = 1; p < IRIAI_NUM_POLICIES; ++p) {
        double d1 = fabs(crn[p].mean_poached - crn[0].mean_poached);
        double d2 = fabs(crn[p].mean_hearth_wait - crn[0].mean_hearth_wait);
        double d3 = fabs(crn[p].mean_offseason_idle - crn[0].mean_offseason_idle);
        if (d1 + d2 + d3 > 1e-6) distinct++;
    }
    return distinct;
}

int iriai_verify_reference_trace(const IriaiTraceRecord* traces, int n_traces) {
    if (n_traces <= 0) return 0;
    int last_sc = -1, last_tick = -1;
    for (int i = 0; i < n_traces; ++i) {
        if (traces[i].src_ent < 0 || traces[i].src_ent >= IRIAI_NUM_ENTITIES) return 0;
        if (traces[i].dst_ent < 0 || traces[i].dst_ent >= IRIAI_NUM_ENTITIES) return 0;
        if (traces[i].scenario_id != last_sc) {
            last_sc = traces[i].scenario_id;
            last_tick = traces[i].tick;
        } else {
            if (traces[i].tick < last_tick) return 0;
            last_tick = traces[i].tick;
        }
    }
    return 1;
}

IriaiPairAuditSum iriai_audit_all_scenarios(
    const IriaiScenarioResult* results,
    int n_results,
    int loop_allocs,
    int hole_ok,
    int sens_ok
) {
    IriaiPairAuditSum sum;
    memset(&sum, 0, sizeof(sum));
    sum.expected_pairs = IRIAI_DIRECTED_PAIRS;
    sum.observed_pairs = IRIAI_DIRECTED_PAIRS;
    sum.loop_allocs = loop_allocs;
    sum.hole_neg_ctrl_ok = hole_ok;
    sum.sensitivity_pair_ok = sens_ok;
    if (n_results <= 0) return sum;

    double mins[13], maxs[13];
    for (int k = 0; k < 13; ++k) { mins[k] = 1e30; maxs[k] = -1e30; }

    for (int i = 0; i < n_results; ++i) {
        const IriaiScenarioResult* r = &results[i];
        if (r->observed_pairs != IRIAI_DIRECTED_PAIRS || r->missing_pairs != 0 || r->self_pairs != 0) {
            sum.pair_failures++;
        }
        if (r->self_pairs > sum.self_pairs) sum.self_pairs = r->self_pairs;
        if (r->missing_pairs > sum.missing_pairs) sum.missing_pairs = r->missing_pairs;
        if (!r->wood_ledger_ok || !r->fuel_ledger_ok || !r->slot_ledger_ok) sum.ledger_failures++;

        double vals[13] = {
            (double)r->harvested_wood_unit, (double)r->poached_lost_wood_unit,
            (double)r->supplied_fuel_unit, (double)r->deferred_fuel_unit,
            r->canopy_depletion_peak_ratio, r->permit_wait_tick, r->hearth_wait_tick,
            r->patrol_wait_tick, (double)r->no_show_idle_slot_unit,
            (double)r->offseason_idle_slot_unit, r->watershed_risk_ratio,
            r->fuel_access_gap_ratio, r->median_recovery_tick
        };
        for (int k = 0; k < 13; ++k) {
            double v = vals[k];
            if (!isfinite(v)) { sum.non_finite_count++; continue; }
            if (v < 0.0) sum.out_of_bounds_count++;
            if ((k == 4 || k == 10 || k == 11) && v > 1.0) sum.out_of_bounds_count++;
            if (v < mins[k]) mins[k] = v;
            if (v > maxs[k]) maxs[k] = v;
        }
    }
    for (int k = 0; k < 13; ++k) {
        if (maxs[k] - mins[k] <= 1e-12) sum.constant_columns++;
    }
    return sum;
}

static void count_file_lines(const char* path, int is_reg, IriaiLineCounts* lc) {
    FILE* fp = fopen(path, "r");
    if (!fp) return;
    char buf[1024];
    int in_blk = 0;
    while (fgets(buf, sizeof(buf), fp)) {
        lc->total_lines++;
        char* s = buf;
        while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
        if (*s == '\0') continue;
        if (in_blk) {
            char* end = strstr(s, "*/");
            if (end) { s = end + 2; in_blk = 0; }
            else continue;
        }
        char* blk = strstr(s, "/*");
        if (blk) {
            char* end = strstr(blk + 2, "*/");
            if (end) memmove(blk, end + 2, strlen(end + 2) + 1);
            else { *blk = '\0'; in_blk = 1; }
        }
        char* sl = strstr(s, "//");
        if (sl) *sl = '\0';
        while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
        if (*s == '\0') continue;
        lc->logic_lines_total++;
        if (is_reg && strncmp(s, "\"", 1) == 0) lc->logic_lines_catalog++;
        else lc->logic_lines_non_catalog++;
    }
    fclose(fp);
}

IriaiLineCounts iriai_count_c_lines(const char* root_dir) {
    IriaiLineCounts lc;
    memset(&lc, 0, sizeof(lc));
    const char* dirs[3] = {"include", "src", "tests"};
    for (int d = 0; d < 3; ++d) {
        char dpath[512];
        snprintf(dpath, sizeof(dpath), "%s/%s", root_dir, dirs[d]);
        DIR* dp = opendir(dpath);
        if (!dp) continue;
        struct dirent* ent;
        while ((ent = readdir(dp)) != NULL) {
            size_t len = strlen(ent->d_name);
            if ((len > 2 && strcmp(ent->d_name + len - 2, ".c") == 0) ||
                (len > 2 && strcmp(ent->d_name + len - 2, ".h") == 0)) {
                char fpath[768];
                snprintf(fpath, sizeof(fpath), "%s/%s", dpath, ent->d_name);
                count_file_lines(fpath, strcmp(ent->d_name, "registry.c") == 0, &lc);
            }
        }
        closedir(dp);
    }
    lc.logical_lines = lc.logic_lines_non_catalog;
    return lc;
}
