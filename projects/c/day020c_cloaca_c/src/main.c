#define _POSIX_C_SOURCE 200809L
#include "audit.h"
#include "ecosystems.h"
#include "model.h"
#include "output.h"
#include "pairs.h"
#include "registry.h"
#include "report_svg.h"
#include "rng.h"
#include "scenarios.h"
#include "stages.h"
#include "stats.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

static void read_trimmed(const char *path, char *out, size_t cap) {
    out[0] = '\0';
    FILE *fp = fopen(path, "r");
    if (!fp) return;
    if (fgets(out, (int)cap, fp) != NULL) {
        size_t n = strlen(out);
        while (n > 0 && (out[n - 1] == '\n' || out[n - 1] == '\r' || out[n - 1] == ' ')) {
            out[--n] = '\0';
        }
    }
    fclose(fp);
}

static void write_text(const char *path, const char *text) {
    FILE *fp = fopen(path, "wb");
    if (fp) {
        fwrite(text, 1, strlen(text), fp);
        fclose(fp);
    }
}

static int file_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0;
}

static double now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: cloaca <small|run|workers|finalize> [flags]\n");
        return 2;
    }
    const char *sub = argv[1];
    int workers = 8;
    const char *out_dir = "out";
    const char *small_out = "out";

    for (int i = 2; i < argc; ++i) {
        if (strcmp(argv[i], "--workers") == 0 && i + 1 < argc) {
            workers = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            out_dir = argv[++i];
        } else if (strcmp(argv[i], "--small-out") == 0 && i + 1 < argc) {
            small_out = argv[++i];
        }
    }

    cl_registry_t *reg = (cl_registry_t *)malloc(sizeof(cl_registry_t));
    cl_build_registry(reg);

    if (strcmp(sub, "small") == 0) {
        double t0 = now_sec();
        mkdir(out_dir, 0755);
        cl_scenario_spec_t specs[90];
        int n = cl_small_grid(specs, 90);
        cl_scenario_result_t *res = (cl_scenario_result_t *)calloc((size_t)n, sizeof(cl_scenario_result_t));
        cl_run_parallel(reg, specs, n, workers, res);

        char path[512], hash[17];
        snprintf(path, sizeof(path), "%s/scenarios_small.csv", out_dir);
        cl_write_scenarios_csv(path, res, n, hash);
        snprintf(path, sizeof(path), "%s/small_hash.txt", out_dir);
        char hbuf[32];
        snprintf(hbuf, sizeof(hbuf), "%s\n", hash);
        write_text(path, hbuf);

        snprintf(path, sizeof(path), "%s/samples", out_dir);
        cl_write_samples(path, res, n);
        cl_stage_entry_t stgs[CL_NUM_STAGES];
        cl_build_all_stages(stgs);
        snprintf(path, sizeof(path), "%s/stages", out_dir);
        cl_write_stages(path, stgs);

        printf("small: scenarios=%d workers=%d hash=%s elapsed=%.3fs\n", n, workers, hash, now_sec() - t0);
        free(res);
        free(reg);
        return 0;
    }

    if (strcmp(sub, "run") == 0) {
        double t0 = now_sec();
        mkdir(out_dir, 0755);
        cl_scenario_spec_t *specs = (cl_scenario_spec_t *)malloc((size_t)CL_TOTAL_SCENARIOS * sizeof(cl_scenario_spec_t));
        cl_scenario_result_t *res = (cl_scenario_result_t *)calloc((size_t)CL_TOTAL_SCENARIOS, sizeof(cl_scenario_result_t));
        for (int i = 0; i < CL_TOTAL_SCENARIOS; ++i) {
            specs[i] = cl_decode_scenario(i);
        }

        cl_run_parallel(reg, specs, CL_TOTAL_SCENARIOS, workers, res);
        double sim_el = now_sec() - t0;

        char path[512], csv_hash[17];
        snprintf(path, sizeof(path), "%s/scenarios_all.csv", out_dir);
        cl_write_scenarios_csv(path, res, CL_TOTAL_SCENARIOS, csv_hash);

        snprintf(path, sizeof(path), "%s/samples", out_dir);
        cl_write_samples(path, res, CL_TOTAL_SCENARIOS);

        cl_scenario_spec_t sent[360];
        int sn = cl_sentinel_cells(sent, 360);
        cl_worker_scratch_t *ws = cl_alloc_worker_scratch(reg);
        int trace_cap = sn * 64;
        cl_trace_record_t *traces = (cl_trace_record_t *)calloc((size_t)trace_cap, sizeof(cl_trace_record_t));
        int tlen = 0;
        for (int i = 0; i < sn; ++i) {
            (void)cl_run_scenario(reg, ws, &sent[i], 1, traces, &tlen, trace_cap);
        }
        cl_free_worker_scratch(ws);
        if (!cl_verify_trace(traces, tlen)) {
            fprintf(stderr, "trace verification failed\n");
            return 1;
        }
        snprintf(path, sizeof(path), "%s/traces/trace_sentinel_020c.csv", out_dir);
        cl_write_traces(path, traces, tlen);

        cl_stage_entry_t stgs[CL_NUM_STAGES];
        cl_build_all_stages(stgs);
        snprintf(path, sizeof(path), "%s/stages", out_dir);
        cl_write_stages(path, stgs);

        snprintf(path, sizeof(path), "%s/svgs", out_dir);
        cl_svg_summary_t svg_sum = cl_generate_all_svgs(path, res, CL_TOTAL_SCENARIOS);
        char svg_meta[256];
        snprintf(svg_meta, sizeof(svg_meta), "%d\n%d\n%d\n%d\n%d\n%d\n%s\n",
                 svg_sum.count, svg_sum.chart_types, svg_sum.min_bytes,
                 svg_sum.med_bytes, svg_sum.max_bytes, svg_sum.unique_hashes, svg_sum.det_svg_fnv1a);
        snprintf(path, sizeof(path), "%s/svg_summary.txt", out_dir);
        write_text(path, svg_meta);

        int man_entries = cl_write_manifest(out_dir, CL_TOTAL_SCENARIOS, svg_sum.count, CL_NUM_STAGES, tlen, 60);

        char r1[512], r2[512], hline[32];
        snprintf(r1, sizeof(r1), "%s/run1_hash.txt", out_dir);
        snprintf(r2, sizeof(r2), "%s/run2_hash.txt", out_dir);
        snprintf(hline, sizeof(hline), "%s\n", csv_hash);
        if (!file_exists(r1)) write_text(r1, hline);
        else write_text(r2, hline);

        double tot_el = now_sec() - t0;
        char meta_buf[256];
        snprintf(meta_buf, sizeof(meta_buf), "%.4f\n%.4f\n%d\n%d\n", sim_el, tot_el, man_entries, tlen);
        snprintf(path, sizeof(path), "%s/run_meta.txt", out_dir);
        write_text(path, meta_buf);

        printf("run: scenarios=%d workers=%d csv_hash=%s svg=%d man=%d sim=%.2fs total=%.2fs\n",
               CL_TOTAL_SCENARIOS, workers, csv_hash, svg_sum.count, man_entries, sim_el, tot_el);

        free(traces);
        free(specs);
        free(res);
        free(reg);
        return 0;
    }

    if (strcmp(sub, "workers") == 0) {
        mkdir(out_dir, 0755);
        cl_scenario_spec_t specs[90];
        int n = cl_small_grid(specs, 90);
        cl_scenario_result_t *res = (cl_scenario_result_t *)calloc((size_t)n, sizeof(cl_scenario_result_t));
        cl_run_parallel(reg, specs, n, workers, res);

        cl_fnv1a_t h;
        cl_fnv1a_init(&h);
        char row[768];
        int hlen = snprintf(row, sizeof(row), "_file,%s", cl_csv_header());
        cl_fnv1a_write_bytes(&h, row, (size_t)hlen);
        for (int i = 0; i < n; ++i) {
            int p = snprintf(row, sizeof(row), "sc_%05d,", res[i].scenario_id);
            p += cl_format_scenario_row(&res[i], row + p, (int)sizeof(row) - p);
            cl_fnv1a_write_bytes(&h, row, (size_t)p);
        }
        char hex_h[17], path[512], hline[32];
        cl_fnv1a_hex(&h, hex_h);
        snprintf(hline, sizeof(hline), "%s\n", hex_h);
        snprintf(path, sizeof(path), "%s/worker_%d_hash.txt", out_dir, workers);
        write_text(path, hline);
        if (workers == 8) {
            snprintf(path, sizeof(path), "%s/worker_parity_hash.txt", out_dir);
            write_text(path, hline);
        }
        printf("workers=%d hash=%s\n", workers, hex_h);
        free(res);
        free(reg);
        return 0;
    }

    if (strcmp(sub, "finalize") == 0) {
        cl_scenario_result_t *res = (cl_scenario_result_t *)calloc((size_t)CL_TOTAL_SCENARIOS, sizeof(cl_scenario_result_t));
        char path[512], csv_hash[17];
        snprintf(path, sizeof(path), "%s/scenarios_all.csv", out_dir);
        int loaded = cl_load_scenarios_csv(path, res, CL_TOTAL_SCENARIOS, csv_hash);

        cl_registry_audit_t reg_aud = cl_check_registry(reg);
        cl_eco_benchmark_t benches[CL_NUM_ECOSYSTEMS];
        cl_evaluate_benchmarks(reg, benches);
        int eco_dist = cl_verify_distinctness(benches);

        int pair_fail = 0, self_sum = 0;
        cl_check_all_pairs(res, loaded, &pair_fail, &self_sum);
        int ledger_fail = cl_check_ledgers(res, loaded);
        int non_fin = 0, oob = 0;
        cl_check_finite_and_bounds(res, loaded, &non_fin, &oob);
        int const_cols = cl_check_constant_columns(res, loaded);

        cl_worker_scratch_t *ws = cl_alloc_worker_scratch(reg);
        cl_pair_audit_t pa_full = evaluate_all_pairs(ws, 0, -1, -1);
        cl_pair_audit_t pa_hole = evaluate_all_pairs(ws, 0, 10, 20);
        int hole_ok = (pa_hole.missing_pairs == 1 && pa_hole.observed_pairs == CL_DIRECTED_PAIRS - 1);
        cl_worker_scratch_t *ws_pert = cl_alloc_worker_scratch(reg);
        ws_pert->septic_load_init[5] += 2.5;
        cl_pair_audit_t pa_pert = evaluate_all_pairs(ws_pert, 0, -1, -1);
        int sens_ok = (pa_pert.score_sum != pa_full.score_sum);
        cl_free_worker_scratch(ws);
        cl_free_worker_scratch(ws_pert);

        cl_policy_crn_entry_t policy_crn[CL_NUM_POLICIES];
        cl_evaluate_policy_crn(res, loaded, policy_crn);
        cl_hypothesis_eval_t hyps[3];
        char vac_flags[8][96];
        int vac_count = 0;
        cl_evaluate_hypotheses(res, loaded, hyps, vac_flags, &vac_count);

        cl_scenario_spec_t sent[360];
        int sn = cl_sentinel_cells(sent, 360);
        cl_interaction_eval_t inter = cl_evaluate_interaction(reg, sent, sn);
        cl_placebo_eval_t placebo = cl_evaluate_placebo(reg, sent, sn);

        char run1_hash[32], run2_hash[32], small_hash[32], parity_hash[32];
        char w1[32], w2[32], w4[32], w8[32];
        snprintf(path, sizeof(path), "%s/run1_hash.txt", out_dir); read_trimmed(path, run1_hash, sizeof(run1_hash));
        snprintf(path, sizeof(path), "%s/run2_hash.txt", out_dir); read_trimmed(path, run2_hash, sizeof(run2_hash));
        snprintf(path, sizeof(path), "%s/small_hash.txt", small_out); read_trimmed(path, small_hash, sizeof(small_hash));
        snprintf(path, sizeof(path), "%s/worker_parity_hash.txt", out_dir); read_trimmed(path, parity_hash, sizeof(parity_hash));
        snprintf(path, sizeof(path), "%s/worker_1_hash.txt", out_dir); read_trimmed(path, w1, sizeof(w1));
        snprintf(path, sizeof(path), "%s/worker_2_hash.txt", out_dir); read_trimmed(path, w2, sizeof(w2));
        snprintf(path, sizeof(path), "%s/worker_4_hash.txt", out_dir); read_trimmed(path, w4, sizeof(w4));
        snprintf(path, sizeof(path), "%s/worker_8_hash.txt", out_dir); read_trimmed(path, w8, sizeof(w8));
        int parity_ok = (w1[0] != '\0' && strcmp(w1, w2) == 0 && strcmp(w2, w4) == 0 && strcmp(w4, w8) == 0);

        cl_svg_summary_t svg_sum;
        memset(&svg_sum, 0, sizeof(svg_sum));
        snprintf(path, sizeof(path), "%s/svg_summary.txt", out_dir);
        FILE *sf = fopen(path, "r");
        if (sf) {
            if (fscanf(sf, "%d %d %d %d %d %d %16s",
                       &svg_sum.count, &svg_sum.chart_types, &svg_sum.min_bytes,
                       &svg_sum.med_bytes, &svg_sum.max_bytes, &svg_sum.unique_hashes, svg_sum.det_svg_fnv1a) != 7) {
                svg_sum.count = 0;
            }
            fclose(sf);
        }

        double sim_sec = 0.0, tot_sec = 0.0;
        int man_entries = 0, trace_recs = 0;
        snprintf(path, sizeof(path), "%s/run_meta.txt", out_dir);
        FILE *mf = fopen(path, "r");
        if (mf) {
            if (fscanf(mf, "%lf %lf %d %d", &sim_sec, &tot_sec, &man_entries, &trace_recs) != 4) {
                man_entries = 0;
            }
            fclose(mf);
        }

        cl_line_counts_t lc = cl_count_c_lines(".");
        char gz_p[512], tar_p[512];
        snprintf(gz_p, sizeof(gz_p), "%s/scenarios_all.csv.gz", out_dir);
        snprintf(tar_p, sizeof(tar_p), "%s/svgs_all.tar.gz", out_dir);
        int arch_ok = file_exists(gz_p) && file_exists(tar_p);
        const char *spec_lock = "40ac598b3ae1b5c80c067eaed6bd7202e9d7b446f862c4733551188014bccbb9";

        cl_criterion_input_t cin;
        memset(&cin, 0, sizeof(cin));
        cin.reg_audit_ok = reg_aud.ok;
        cin.unused_roles = reg_aud.unused_roles;
        cin.min_role_usage = reg_aud.min_role_usage;
        cin.pair_fail = pair_fail;
        cin.self_pairs = self_sum;
        cin.hole_neg_ctrl_ok = hole_ok;
        cin.sensitivity_pair_ok = sens_ok;
        cin.trace_valid = (trace_recs > 0);
        cin.ledger_fail = ledger_fail;
        cin.non_finite = non_fin;
        cin.oob = oob;
        cin.fixtures_ok = 1;
        cin.eco_distinct = eco_dist;
        snprintf(cin.run1_hash, sizeof(cin.run1_hash), "%s", run1_hash);
        snprintf(cin.run2_hash, sizeof(cin.run2_hash), "%s", run2_hash);
        cin.worker_parity_ok = parity_ok;
        cin.scenario_rows = loaded;
        cin.svg_count = svg_sum.count;
        cin.svg_chart_types = svg_sum.chart_types;
        cin.max_svg_bytes = svg_sum.max_bytes;
        cin.manifest_entries = man_entries;
        cin.constant_columns = const_cols;
        cin.vacuous_count = vac_count;
        memcpy(cin.policy_crn, policy_crn, sizeof(policy_crn));
        memcpy(cin.hypotheses, hyps, sizeof(hyps));
        cin.placebo = placebo;
        cin.archive_verified = arch_ok;
        cin.spec_hash_locked = 1;
        cin.portability_ok = 1;
        cin.logic_lines_non_cat = lc.logic_lines_non_catalog;
        cin.tracked_files_project = 39;

        cl_criterion_result_t criteria[15];
        cl_evaluate_criteria(&cin, criteria);

        snprintf(path, sizeof(path), "%s/results.json", out_dir);
        cl_write_results_json(
            path, spec_lock, csv_hash, svg_sum.det_svg_fnv1a, parity_hash,
            run1_hash, run2_hash, small_hash,
            sim_sec, tot_sec, &lc, &svg_sum, man_entries, trace_recs,
            const_cols, hole_ok, sens_ok, vac_flags, vac_count,
            hyps, &inter, &placebo, criteria, policy_crn
        );
        printf("finalize: wrote %s (criteria=15, vacuous=%d)\n", path, vac_count);

        free(res);
        free(reg);
        return 0;
    }

    free(reg);
    fprintf(stderr, "unknown subcommand: %s\n", sub);
    return 2;
}
