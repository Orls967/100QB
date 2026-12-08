#define _POSIX_C_SOURCE 200809L
#include "audit.h"

#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

cl_registry_audit_t cl_check_registry(const cl_registry_t *reg) {
    cl_registry_audit_t a;
    memset(&a, 0, sizeof(a));
    a.entities = CL_NUM_ENTITIES;
    a.roles = CL_NUM_ROLES;
    a.ecosystems = CL_NUM_ECOSYSTEMS;
    a.entities_per_eco = CL_ENTITIES_PER_ECO;
    a.min_role_usage = CL_NUM_ENTITIES;

    for (int r = 0; r < CL_NUM_ROLES; ++r) {
        int c = reg->role_counts[r];
        if (c == 0) a.unused_roles++;
        if (c < a.min_role_usage) a.min_role_usage = c;
    }
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        if (reg->eco_counts[e] != CL_ENTITIES_PER_ECO) a.invalid_entities++;
    }
    for (int i = 0; i < CL_NUM_ENTITIES; ++i) {
        const cl_entity_t *ent = &reg->entities[i];
        if (ent->role_id < 0 || ent->role_id >= CL_NUM_ROLES ||
            ent->ecosystem_id < 0 || ent->ecosystem_id >= CL_NUM_ECOSYSTEMS) {
            a.invalid_entities++;
        }
    }
    a.ok = (a.unused_roles == 0 && a.min_role_usage >= 3 && a.invalid_entities == 0);
    return a;
}

int cl_check_ledgers(const cl_scenario_result_t *results, int count) {
    int fail = 0;
    for (int i = 0; i < count; ++i) {
        if (results[i].waste_ledger_residual != 0 ||
            results[i].water_ledger_residual != 0 ||
            results[i].slot_ledger_residual != 0) {
            ++fail;
        }
    }
    return fail;
}

void cl_check_all_pairs(const cl_scenario_result_t *results, int count, int *pair_fail, int *self_sum) {
    int pf = 0, ss = 0;
    for (int i = 0; i < count; ++i) {
        if (results[i].observed_pairs != CL_DIRECTED_PAIRS ||
            results[i].missing_pairs != 0 ||
            results[i].self_pairs != 0) {
            ++pf;
        }
        ss += results[i].self_pairs;
    }
    *pair_fail = pf;
    *self_sum = ss;
}

void cl_check_finite_and_bounds(const cl_scenario_result_t *results, int count, int *non_finite, int *oob) {
    int nf = 0, ob = 0;
    for (int i = 0; i < count; ++i) {
        const cl_scenario_result_t *r = &results[i];
        double vals[8] = {
            r->septic_fill_peak_ratio, r->desludge_wait_tick, r->alley_wait_tick,
            r->flood_wait_tick, r->drain_blockage_ratio, r->sanitation_access_gap_ratio,
            r->median_recovery_tick, r->pair_interaction_score
        };
        for (int k = 0; k < 8; ++k) {
            if (!isfinite(vals[k])) ++nf;
        }
        if (r->treated_waste_unit < 0 || r->overflow_waste_unit < 0 ||
            r->dispensed_water_unit < 0 || r->contaminated_lost_water_unit < 0 ||
            r->septic_fill_peak_ratio < 0.0 || r->drain_blockage_ratio < 0.0 ||
            r->sanitation_access_gap_ratio < 0.0 || r->sanitation_access_gap_ratio > 1.0001 ||
            r->median_recovery_tick < 0.0) {
            ++ob;
        }
    }
    *non_finite = nf;
    *oob = ob;
}

int cl_check_constant_columns(const cl_scenario_result_t *results, int count) {
    if (count < 2) return 0;
    const cl_scenario_result_t *f0 = &results[0];
    int v[14] = {0};
    for (int i = 1; i < count; ++i) {
        const cl_scenario_result_t *r = &results[i];
        if (r->treated_waste_unit != f0->treated_waste_unit) v[0] = 1;
        if (r->overflow_waste_unit != f0->overflow_waste_unit) v[1] = 1;
        if (r->dispensed_water_unit != f0->dispensed_water_unit) v[2] = 1;
        if (r->contaminated_lost_water_unit != f0->contaminated_lost_water_unit) v[3] = 1;
        if (r->septic_fill_peak_ratio != f0->septic_fill_peak_ratio) v[4] = 1;
        if (r->desludge_wait_tick != f0->desludge_wait_tick) v[5] = 1;
        if (r->alley_wait_tick != f0->alley_wait_tick) v[6] = 1;
        if (r->flood_wait_tick != f0->flood_wait_tick) v[7] = 1;
        if (r->no_show_idle_slot_unit != f0->no_show_idle_slot_unit) v[8] = 1;
        if (r->dryseason_idle_slot_unit != f0->dryseason_idle_slot_unit) v[9] = 1;
        if (r->drain_blockage_ratio != f0->drain_blockage_ratio) v[10] = 1;
        if (r->sanitation_access_gap_ratio != f0->sanitation_access_gap_ratio) v[11] = 1;
        if (r->median_recovery_tick != f0->median_recovery_tick) v[12] = 1;
        if (r->pair_interaction_score != f0->pair_interaction_score) v[13] = 1;
    }
    int c = 0;
    for (int k = 0; k < 14; ++k) {
        if (!v[k]) ++c;
    }
    return c;
}

int cl_verify_trace(const cl_trace_record_t *records, int count) {
    if (count <= 0) return 0;
    int prev_sc = -1;
    int prev_tick = -1;
    for (int i = 0; i < count; ++i) {
        if (records[i].scenario_id != prev_sc) {
            prev_sc = records[i].scenario_id;
            prev_tick = -1;
        }
        if (records[i].tick < prev_tick || records[i].tick < 0 || records[i].tick >= CL_NUM_TIME_STEPS) {
            return 0;
        }
        if (records[i].event == NULL || records[i].event[0] == '\0') {
            return 0;
        }
        prev_tick = records[i].tick;
    }
    return 1;
}

static void count_file_lines(const char *path, cl_line_counts_t *lc) {
    FILE *fp = fopen(path, "r");
    if (!fp) return;
    char buf[1024];
    int in_block = 0;
    int in_cat = 0;
    while (fgets(buf, sizeof(buf), fp) != NULL) {
        lc->total_lines++;
        char *p = buf;
        while (*p == ' ' || *p == '\t') ++p;
        size_t len = strlen(p);
        while (len > 0 && (p[len - 1] == '\n' || p[len - 1] == '\r' || p[len - 1] == ' ' || p[len - 1] == '\t')) {
            p[--len] = '\0';
        }
        if (in_block) {
            char *end = strstr(p, "*/");
            if (end) {
                p = end + 2;
                in_block = 0;
                while (*p == ' ' || *p == '\t') ++p;
            } else {
                continue;
            }
        }
        if (p[0] == '/' && p[1] == '*') {
            char *end = strstr(p + 2, "*/");
            if (!end) {
                in_block = 1;
                continue;
            }
            p = end + 2;
            while (*p == ' ' || *p == '\t') ++p;
        }
        if (p[0] == '/' && p[1] == '/') continue;
        if (p[0] == '\0' || strcmp(p, "{") == 0 || strcmp(p, "}") == 0 ||
            strcmp(p, "};") == 0 || strcmp(p, ");") == 0) {
            continue;
        }
        lc->logic_lines_total++;
        if (strstr(p, "static const char *k") != NULL ||
            strstr(p, "static const int kEcoClusters") != NULL ||
            strstr(p, "static const uint8_t kEcoCategories") != NULL) {
            in_cat = 1;
            lc->logic_lines_catalog++;
            continue;
        }
        if (in_cat) {
            lc->logic_lines_catalog++;
            if (strcmp(p, "};") == 0 || strstr(p, "};") != NULL) {
                in_cat = 0;
            }
            continue;
        }
        lc->logic_lines_non_catalog++;
    }
    fclose(fp);
}

cl_line_counts_t cl_count_c_lines(const char *project_root) {
    cl_line_counts_t lc;
    memset(&lc, 0, sizeof(lc));
    const char *dirs[2] = {"src", "include"};
    char dpath[512], fpath[512];
    for (int d = 0; d < 2; ++d) {
        snprintf(dpath, sizeof(dpath), "%s/%s", project_root, dirs[d]);
        DIR *dir = opendir(dpath);
        if (!dir) continue;
        struct dirent *ent;
        while ((ent = readdir(dir)) != NULL) {
            size_t nlen = strlen(ent->d_name);
            if (nlen < 3) continue;
            if ((strcmp(ent->d_name + nlen - 2, ".c") == 0) ||
                (strcmp(ent->d_name + nlen - 2, ".h") == 0)) {
                snprintf(fpath, sizeof(fpath), "%s/%s", dpath, ent->d_name);
                count_file_lines(fpath, &lc);
            }
        }
        closedir(dir);
    }
    return lc;
}
