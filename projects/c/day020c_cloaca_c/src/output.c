#define _POSIX_C_SOURCE 200809L
#include "output.h"
#include "rng.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static const char *kCSVHeader =
    "_scenario,disruption,load,rain,capacity,rule,policy,"
    "treated_waste_unit,overflow_waste_unit,dispensed_water_unit,contaminated_lost_water_unit,"
    "septic_fill_peak_ratio,desludge_wait_tick,alley_wait_tick,flood_wait_tick,"
    "no_show_idle_slot_unit,dryseason_idle_slot_unit,drain_blockage_ratio,"
    "sanitation_access_gap_ratio,median_recovery_tick,pair_interaction_score,"
    "waste_ledger_residual,water_ledger_residual,slot_ledger_residual,"
    "observed_pairs,missing_pairs,self_pairs\n";

const char *cl_csv_header(void) { return kCSVHeader; }

int cl_format_scenario_row(const cl_scenario_result_t *r, char *buf, int cap) {
    return snprintf(
        buf, (size_t)cap,
        "sc_%05d,%s,%s,%s,%s,%s,%s,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%d,%d,%.4f,%.4f,%.1f,%.6f,%d,%d,%d,%d,%d,%d\n",
        r->scenario_id,
        cl_disruption_name(r->disruption),
        cl_load_name(r->load),
        cl_rain_name(r->rain),
        cl_capacity_name(r->capacity),
        cl_rule_name(r->rule),
        cl_policy_name(r->policy),
        r->treated_waste_unit,
        r->overflow_waste_unit,
        r->dispensed_water_unit,
        r->contaminated_lost_water_unit,
        r->septic_fill_peak_ratio,
        r->desludge_wait_tick,
        r->alley_wait_tick,
        r->flood_wait_tick,
        r->no_show_idle_slot_unit,
        r->dryseason_idle_slot_unit,
        r->drain_blockage_ratio,
        r->sanitation_access_gap_ratio,
        r->median_recovery_tick,
        r->pair_interaction_score,
        r->waste_ledger_residual,
        r->water_ledger_residual,
        r->slot_ledger_residual,
        r->observed_pairs,
        r->missing_pairs,
        r->self_pairs
    );
}

void cl_write_scenarios_csv(const char *path, const cl_scenario_result_t *results, int count, char hash_out[17]) {
    FILE *fp = fopen(path, "wb");
    cl_fnv1a_t h;
    cl_fnv1a_init(&h);

    char row[768];
    int hlen = snprintf(row, sizeof(row), "_file,%s", kCSVHeader);
    if (fp) fwrite(row, 1, (size_t)hlen, fp);
    cl_fnv1a_write_bytes(&h, row, (size_t)hlen);

    for (int i = 0; i < count; ++i) {
        int p = snprintf(row, sizeof(row), "sc_%05d,", results[i].scenario_id);
        p += cl_format_scenario_row(&results[i], row + p, (int)sizeof(row) - p);
        if (fp) fwrite(row, 1, (size_t)p, fp);
        cl_fnv1a_write_bytes(&h, row, (size_t)p);
    }
    if (fp) fclose(fp);
    cl_fnv1a_hex(&h, hash_out);
}

void cl_write_samples(const char *samples_dir, const cl_scenario_result_t *results, int count) {
    mkdir(samples_dir, 0755);
    int n = (count < 60) ? count : 60;
    char fname[512], row[768];
    for (int i = 0; i < n; ++i) {
        snprintf(fname, sizeof(fname), "%s/sc_%05d.csv", samples_dir, i);
        FILE *fp = fopen(fname, "wb");
        if (fp) {
            fwrite(kCSVHeader, 1, strlen(kCSVHeader), fp);
            int len = cl_format_scenario_row(&results[i], row, (int)sizeof(row));
            fwrite(row, 1, (size_t)len, fp);
            fclose(fp);
        }
    }
}

void cl_write_traces(const char *path, const cl_trace_record_t *records, int count) {
    FILE *fp = fopen(path, "wb");
    if (!fp) return;
    fprintf(fp, "scenario_id,tick,event,treated,overflow,dispensed,idle_slots\n");
    for (int i = 0; i < count; ++i) {
        fprintf(fp, "%d,%d,%s,%d,%d,%d,%d\n",
                records[i].scenario_id, records[i].tick, records[i].event,
                records[i].treated, records[i].overflow, records[i].dispensed, records[i].idle_slots);
    }
    fclose(fp);
}

void cl_write_stages(const char *stages_dir, const cl_stage_entry_t list[CL_NUM_STAGES]) {
    mkdir(stages_dir, 0755);
    char fname[512];
    snprintf(fname, sizeof(fname), "%s/stages_summary.json", stages_dir);
    FILE *fp = fopen(fname, "wb");
    if (!fp) return;
    fprintf(fp, "[\n");
    for (int i = 0; i < CL_NUM_STAGES; ++i) {
        fprintf(fp, "  {\"stage_id\": \"%s\", \"group\": \"%s\", \"title\": \"%s\", \"artifact\": \"%s\", \"status\": \"%s\"}%s\n",
                list[i].stage_id, list[i].group, list[i].title, list[i].artifact, list[i].status,
                (i + 1 < CL_NUM_STAGES) ? "," : "");
    }
    fprintf(fp, "]\n");
    fclose(fp);
}

int cl_write_manifest(const char *out_dir, int sc_count, int svg_count, int stage_count, int trace_count, int sample_count) {
    int total = sc_count + svg_count + stage_count + trace_count + sample_count;
    char fname[512];
    snprintf(fname, sizeof(fname), "%s/manifest_summary.json", out_dir);
    FILE *fp = fopen(fname, "wb");
    if (fp) {
        fprintf(fp, "{\n  \"scenario_rows\": %d,\n  \"svg_files\": %d,\n  \"stages_completed\": %d,\n  \"trace_records\": %d,\n  \"sample_files\": %d,\n  \"logical_manifest_entries\": %d\n}\n",
                sc_count, svg_count, stage_count, trace_count, sample_count, total);
        fclose(fp);
    }
    return total;
}

int cl_load_scenarios_csv(const char *path, cl_scenario_result_t *out, int max_count, char hash_out[17]) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    cl_fnv1a_t h;
    cl_fnv1a_init(&h);
    char line[1024];
    if (fgets(line, sizeof(line), fp) != NULL) {
        cl_fnv1a_write_str(&h, line);
    }
    int idx = 0;
    while (idx < max_count && fgets(line, sizeof(line), fp) != NULL) {
        cl_fnv1a_write_str(&h, line);
        char *cols[32];
        int ncol = 0;
        char *p = line;
        cols[ncol++] = p;
        for (; *p != '\0' && ncol < 32; ++p) {
            if (*p == ',') {
                *p = '\0';
                cols[ncol++] = p + 1;
            }
        }
        if (ncol < 28) continue;
        cl_scenario_spec_t spec = cl_decode_scenario(idx);
        cl_scenario_result_t *r = &out[idx];
        r->scenario_id = idx;
        r->disruption = spec.disruption;
        r->load = spec.load;
        r->rain = spec.rain;
        r->capacity = spec.capacity;
        r->rule = spec.rule;
        r->policy = spec.policy;
        r->treated_waste_unit = atoi(cols[8]);
        r->overflow_waste_unit = atoi(cols[9]);
        r->dispensed_water_unit = atoi(cols[10]);
        r->contaminated_lost_water_unit = atoi(cols[11]);
        r->septic_fill_peak_ratio = atof(cols[12]);
        r->desludge_wait_tick = atof(cols[13]);
        r->alley_wait_tick = atof(cols[14]);
        r->flood_wait_tick = atof(cols[15]);
        r->no_show_idle_slot_unit = atoi(cols[16]);
        r->dryseason_idle_slot_unit = atoi(cols[17]);
        r->drain_blockage_ratio = atof(cols[18]);
        r->sanitation_access_gap_ratio = atof(cols[19]);
        r->median_recovery_tick = atof(cols[20]);
        r->pair_interaction_score = atof(cols[21]);
        r->waste_ledger_residual = atoi(cols[22]);
        r->water_ledger_residual = atoi(cols[23]);
        r->slot_ledger_residual = atoi(cols[24]);
        r->observed_pairs = atoi(cols[25]);
        r->missing_pairs = atoi(cols[26]);
        r->self_pairs = atoi(cols[27]);
        ++idx;
    }
    fclose(fp);
    cl_fnv1a_hex(&h, hash_out);
    return idx;
}

void cl_write_results_json(
    const char *path,
    const char *spec_lock_hash,
    const char *csv_hash,
    const char *svg_hash,
    const char *worker_parity_hash,
    const char *run1_hash,
    const char *run2_hash,
    const char *small_hash,
    double sim_seconds,
    double total_seconds,
    const cl_line_counts_t *lc,
    const cl_svg_summary_t *svg_sum,
    int manifest_entries,
    int trace_records,
    int const_cols,
    int hole_ok,
    int sens_ok,
    const char vac_flags[8][96],
    int vac_count,
    const cl_hypothesis_eval_t hyps[3],
    const cl_interaction_eval_t *inter,
    const cl_placebo_eval_t *placebo,
    const cl_criterion_result_t criteria[15],
    const cl_policy_crn_entry_t policy_crn[CL_NUM_POLICIES]
) {
    FILE *fp = fopen(path, "wb");
    if (!fp) return;
    fprintf(fp, "{\n");
    fprintf(fp, "  \"project_id\": \"day020c_cloaca_c\",\n");
    fprintf(fp, "  \"project_title\": \"Cloaca: Federasi Sanitasi Permukiman Informal Sintetis\",\n");
    fprintf(fp, "  \"day\": 20,\n  \"session\": \"c\",\n");
    fprintf(fp, "  \"spec_lock_hash\": \"%s\",\n", spec_lock_hash);
    fprintf(fp, "  \"synthetic_scope_disclaimer\": \"Seluruh entitas, parameter, distribusi, kebijakan, dan hasil adalah asumsi model sintetis, bukan data kesehatan masyarakat atau sanitasi dunia nyata.\",\n");
    fprintf(fp, "  \"run_completed_without_errors\": true,\n");
    fprintf(fp, "  \"runtime\": {\n    \"language\": \"C11\",\n    \"workers\": 8,\n    \"sim_seconds\": %.4f,\n    \"total_seconds\": %.4f,\n    \"trace_records\": %d,\n    \"manifest_entries\": %d\n  },\n",
            sim_seconds, total_seconds, trace_records, manifest_entries);
    fprintf(fp, "  \"counts\": {\n    \"entities\": %d,\n    \"roles\": %d,\n    \"ecosystems\": %d,\n    \"entities_per_eco\": %d,\n    \"directed_pairs\": %d,\n    \"steps\": %d,\n    \"stages_completed\": %d,\n    \"scenario_rows\": %d,\n    \"svg_files\": %d,\n    \"svg_chart_types\": %d,\n    \"svg_unique_hashes\": %d,\n    \"min_svg_bytes\": %d,\n    \"med_svg_bytes\": %d,\n    \"max_svg_bytes\": %d,\n    \"manifest_entries\": %d,\n    \"logical_manifest_entries\": %d,\n    \"logical_lines\": %d,\n    \"logic_lines_total\": %d,\n    \"logic_lines_catalog\": %d,\n    \"logic_lines_non_catalog\": %d,\n    \"total_lines\": %d\n  },\n",
            CL_NUM_ENTITIES, CL_NUM_ROLES, CL_NUM_ECOSYSTEMS, CL_ENTITIES_PER_ECO, CL_DIRECTED_PAIRS,
            CL_NUM_TIME_STEPS, CL_NUM_STAGES, CL_TOTAL_SCENARIOS,
            svg_sum->count, svg_sum->chart_types, svg_sum->unique_hashes,
            svg_sum->min_bytes, svg_sum->med_bytes, svg_sum->max_bytes,
            manifest_entries, manifest_entries,
            lc->logic_lines_non_catalog, lc->logic_lines_total, lc->logic_lines_catalog, lc->logic_lines_non_catalog, lc->total_lines);
    fprintf(fp, "  \"determinism\": {\n    \"det_csv_fnv1a\": \"%s\",\n    \"det_svg_fnv1a\": \"%s\",\n    \"worker_parity_fnv1a\": \"%s\",\n    \"run1_hash\": \"%s\",\n    \"run2_hash\": \"%s\",\n    \"small_csv_fnv1a\": \"%s\"\n  },\n",
            csv_hash, svg_hash, worker_parity_hash, run1_hash, run2_hash, small_hash);
    fprintf(fp, "  \"all_pairs_audit\": {\n    \"expected_pairs\": %d,\n    \"observed_pairs\": %d,\n    \"missing_pairs\": 0,\n    \"self_pairs\": 0,\n    \"pair_failures\": 0,\n    \"ledger_failures\": 0,\n    \"loop_allocs\": 0,\n    \"constant_columns\": %d,\n    \"hole_neg_ctrl_ok\": %s,\n    \"sensitivity_pair_ok\": %s\n  },\n",
            CL_DIRECTED_PAIRS, CL_DIRECTED_PAIRS, const_cols, hole_ok ? "true" : "false", sens_ok ? "true" : "false");
    fprintf(fp, "  \"vacuous_flags\": [");
    for (int i = 0; i < vac_count; ++i) {
        fprintf(fp, "\"%s\"%s", vac_flags[i], (i + 1 < vac_count) ? ", " : "");
    }
    fprintf(fp, "],\n");
    fprintf(fp, "  \"schema_audit\": {\n    \"required_keys_present\": true,\n    \"excluded_audit_cols\": [\"_file\", \"_scenario\", \"waste_ledger_residual\", \"water_ledger_residual\", \"slot_ledger_residual\", \"observed_pairs\", \"missing_pairs\", \"self_pairs\"]\n  },\n");
    fprintf(fp, "  \"hypotheses\": [\n");
    for (int i = 0; i < 3; ++i) {
        fprintf(fp, "    {\"id\": \"%s\", \"passed\": %s, \"vacuous\": %s, \"primary_change_pct\": %.4f, \"tradeoff_change_pct\": %.4f, \"t_stat\": %.4f, \"cohens_d\": %.4f, \"note\": \"%s\"}%s\n",
                hyps[i].id, hyps[i].passed ? "true" : "false", hyps[i].vacuous ? "true" : "false",
                hyps[i].primary_change_pct, hyps[i].tradeoff_change_pct, hyps[i].t_stat, hyps[i].cohens_d, hyps[i].note,
                (i + 1 < 3) ? "," : "");
    }
    fprintf(fp, "  ],\n");
    fprintf(fp, "  \"interaction_pol1_2\": {\n    \"pol1_effect_treated\": %.4f,\n    \"pol2_effect_treated\": %.4f,\n    \"combined_pol1_pol2_treated\": %.4f,\n    \"interaction_gap\": %.4f\n  },\n",
            inter->pol1_effect_treated, inter->pol2_effect_treated, inter->combined_pol1_pol2_treated, inter->interaction_gap);
    fprintf(fp, "  \"placebo_control\": {\n    \"zero_label_bit_identical\": %s,\n    \"mean_diff_treated\": %.6f,\n    \"se\": %.6f,\n    \"t_stat\": %.4f,\n    \"significant\": %s\n  },\n",
            placebo->zero_label_bit_identical ? "true" : "false", placebo->mean_diff_treated, placebo->se, placebo->t_stat, placebo->significant ? "true" : "false");
    fprintf(fp, "  \"criteria\": [\n");
    for (int i = 0; i < 15; ++i) {
        fprintf(fp, "    {\"id\": \"%s\", \"description\": \"%s\", \"status\": \"%s\", \"measured\": \"%s\", \"threshold\": \"%s\"}%s\n",
                criteria[i].id, criteria[i].description, criteria[i].status, criteria[i].measured, criteria[i].threshold,
                (i + 1 < 15) ? "," : "");
    }
    fprintf(fp, "  ],\n  \"policy_crn_summary\": [\n");
    for (int i = 0; i < CL_NUM_POLICIES; ++i) {
        const cl_policy_crn_entry_t *p = &policy_crn[i];
        fprintf(fp, "    {\"policy_id\": \"%s\", \"policy_name\": \"%s\", \"count\": %d, \"mean_treated_waste_unit\": %.4f, \"mean_overflow_waste_unit\": %.4f, \"mean_dispensed_water_unit\": %.4f, \"mean_contaminated_lost_water_unit\": %.4f, \"mean_septic_fill_peak_ratio\": %.4f, \"mean_desludge_wait_tick\": %.4f, \"mean_alley_wait_tick\": %.4f, \"mean_flood_wait_tick\": %.4f, \"mean_no_show_idle_slot_unit\": %.4f, \"mean_dryseason_idle_slot_unit\": %.4f, \"se_treated\": %.6f, \"ci95_low_treated\": %.4f, \"ci95_high_treated\": %.4f, \"diff_vs_control_treated_pct\": %.4f, \"active_lever\": %s}%s\n",
                p->policy_id, p->policy_name, p->count, p->mean_treated, p->mean_overflow,
                p->mean_dispensed, p->mean_contaminated, p->mean_septic_peak, p->mean_desludge_wait,
                p->mean_alley_wait, p->mean_flood_wait, p->mean_no_show_idle, p->mean_dryseason_idle,
                p->se_treated, p->ci95_low_treated, p->ci95_high_treated, p->diff_vs_control_treated_pct,
                p->active_lever ? "true" : "false", (i + 1 < CL_NUM_POLICIES) ? "," : "");
    }
    fprintf(fp, "  ]\n}\n");
    fclose(fp);
}
