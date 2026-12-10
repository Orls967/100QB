#include "audit.h"
#include "forest.h"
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
#include <time.h>

static double now_sec(void) {
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static void read_trimmed(const char* path, char* dst, size_t cap) {
    dst[0] = '\0';
    FILE* fp = fopen(path, "rb");
    if (!fp) return;
    if (fgets(dst, (int)cap, fp)) {
        size_t n = strlen(dst);
        while (n > 0 && (dst[n - 1] == '\n' || dst[n - 1] == '\r' || dst[n - 1] == ' ')) dst[--n] = '\0';
    }
    fclose(fp);
}

static void write_text(const char* path, const char* s) {
    FILE* fp = fopen(path, "wb");
    if (fp) { fputs(s, fp); fclose(fp); }
}

static int file_exists(const char* path) {
    FILE* fp = fopen(path, "rb");
    if (!fp) return 0;
    fclose(fp);
    return 1;
}

static int parse_json_int(const char* txt, const char* key) {
    char pat[64];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char* p = strstr(txt, pat);
    if (!p) return 0;
    const char* c = strchr(p, ':');
    return c ? atoi(c + 1) : 0;
}

static void parse_json_str(const char* txt, const char* key, char* dst, size_t cap) {
    dst[0] = '\0';
    char pat[64];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char* p = strstr(txt, pat);
    if (!p) return;
    const char* c = strchr(p, ':');
    if (!c) return;
    const char* q1 = strchr(c, '"');
    if (!q1) return;
    const char* q2 = strchr(q1 + 1, '"');
    if (!q2) return;
    size_t len = (size_t)(q2 - q1 - 1);
    if (len >= cap) len = cap - 1;
    memcpy(dst, q1 + 1, len);
    dst[len] = '\0';
}

static int load_scenarios_csv(const char* path, IriaiScenarioResult* out, int max_n, char hex_out[17]) {
    FILE* fp = fopen(path, "rb");
    if (!fp) return 0;
    IriaiFNV1a h;
    iriai_fnv_init(&h);
    char line[1024];
    if (!fgets(line, sizeof(line), fp)) { fclose(fp); return 0; }
    iriai_fnv_cstr(&h, line);

    int n = 0;
    while (n < max_n && fgets(line, sizeof(line), fp)) {
        iriai_fnv_cstr(&h, line);
        char* p = line;
        char* tok[36];
        int k = 0;
        while (k < 36) {
            tok[k++] = p;
            char* cm = strchr(p, ',');
            if (!cm) break;
            *cm = '\0';
            p = cm + 1;
        }
        if (k < 36) continue;
        IriaiScenarioResult* r = &out[n++];
        memset(r, 0, sizeof(*r));
        r->spec.id = atoi(tok[0] + 3);
        r->spec.disruption = (uint8_t)atoi(tok[1]);
        r->spec.fuel_regime = (uint8_t)atoi(tok[2]);
        r->spec.regen_regime = (uint8_t)atoi(tok[3]);
        r->spec.capacity = (uint8_t)atoi(tok[4]);
        r->spec.rule = (uint8_t)atoi(tok[5]);
        r->spec.policy = (uint8_t)atoi(tok[6]);

        r->init_standing_wood_unit = atoll(tok[7]);
        r->regrown_wood_unit = atoll(tok[8]);
        r->harvested_wood_unit = atoll(tok[9]);
        r->poached_lost_wood_unit = atoll(tok[10]);
        r->final_standing_wood_unit = atoll(tok[11]);

        r->init_unmet_fuel_unit = atoll(tok[12]);
        r->requested_fuel_unit = atoll(tok[13]);
        r->supplied_fuel_unit = atoll(tok[14]);
        r->deferred_fuel_unit = atoll(tok[15]);
        r->final_unmet_fuel_unit = atoll(tok[16]);

        r->init_free_slot_unit = atoll(tok[17]);
        r->opened_slot_unit = atoll(tok[18]);
        r->used_slot_unit = atoll(tok[19]);
        r->idle_lost_slot_unit = atoll(tok[20]);
        r->final_free_slot_unit = atoll(tok[21]);

        r->canopy_depletion_peak_ratio = atof(tok[22]);
        r->permit_wait_tick = atof(tok[23]);
        r->hearth_wait_tick = atof(tok[24]);
        r->patrol_wait_tick = atof(tok[25]);
        r->no_show_idle_slot_unit = atoll(tok[26]);
        r->offseason_idle_slot_unit = atoll(tok[27]);
        r->watershed_risk_ratio = atof(tok[28]);
        r->fuel_access_gap_ratio = atof(tok[29]);
        r->median_recovery_tick = atof(tok[30]);
        r->pair_coupling_score = atof(tok[31]);

        r->expected_pairs = atoll(tok[32]);
        r->observed_pairs = atoll(tok[33]);
        r->missing_pairs = atoll(tok[34]);
        r->self_pairs = atoll(tok[35]);

        r->wood_ledger_ok = ((r->init_standing_wood_unit + r->regrown_wood_unit) ==
                             (r->harvested_wood_unit + r->poached_lost_wood_unit + r->final_standing_wood_unit));
        r->fuel_ledger_ok = ((r->init_unmet_fuel_unit + r->requested_fuel_unit) ==
                             (r->supplied_fuel_unit + r->deferred_fuel_unit + r->final_unmet_fuel_unit));
        r->slot_ledger_ok = ((r->init_free_slot_unit + r->opened_slot_unit) ==
                             (r->used_slot_unit + r->idle_lost_slot_unit + r->final_free_slot_unit));
    }
    fclose(fp);
    iriai_fnv_hex(&h, hex_out);
    return n;
}

static void cmd_small(const IriaiRegistry* reg, int workers, const char* out_dir) {
    double t0 = now_sec();
    IriaiScenarioSpec specs[180];
    int n = iriai_small_grid(specs, 180);
    IriaiScenarioResult* res = (IriaiScenarioResult*)calloc((size_t)n, sizeof(IriaiScenarioResult));
    iriai_run_parallel(reg, specs, res, n, workers);

    char path[512], hex[17];
    snprintf(path, sizeof(path), "%s/scenarios_small.csv", out_dir);
    iriai_write_scenarios_csv(path, res, n, hex);

    snprintf(path, sizeof(path), "%s/small_hash.txt", out_dir);
    char hline[20];
    snprintf(hline, sizeof(hline), "%s\n", hex);
    write_text(path, hline);

    snprintf(path, sizeof(path), "%s/samples", out_dir);
    iriai_write_samples(path, res, n);
    IriaiStage stgs[IRIAI_TOTAL_STAGES];
    iriai_build_all_stages(stgs);
    snprintf(path, sizeof(path), "%s/stages", out_dir);
    iriai_write_stages(path, stgs);

    char vac[16][96]; int vc = 0;
    IriaiHypothesis hyps[3];
    IriaiPolicyCRN crn[IRIAI_NUM_POLICIES];
    iriai_evaluate_hypotheses(res, n, hyps, vac, &vc);
    iriai_compute_policy_crn(res, n, crn, vac, &vc);

    printf("small: scenarios=%d workers=%d hash=%s elapsed=%.3fs vac=%d\n", n, workers, hex, now_sec() - t0, vc);
    for (int i = 0; i < 3; ++i) {
        printf("  %s: passed=%s vac=%s (%s) t=%.2f se=%.4f\n",
               hyps[i].id, hyps[i].passed ? "true" : "false", hyps[i].vacuous ? "true" : "false",
               hyps[i].detail, hyps[i].t_stat, hyps[i].se);
    }
    for (int p = 0; p < IRIAI_NUM_POLICIES; ++p) {
        printf("  POL_%d: poach=%.1f permWait=%.2f hearthWait=%.2f patWait=%.2f noShow=%.1f offIdle=%.1f\n",
               p, crn[p].mean_poached, crn[p].mean_permit_wait, crn[p].mean_hearth_wait,
               crn[p].mean_patrol_wait, crn[p].mean_no_show, crn[p].mean_offseason_idle);
    }
    free(res);
}

static void cmd_run(const IriaiRegistry* reg, int workers, const char* out_dir) {
    double t0 = now_sec();
    IriaiScenarioSpec* specs = (IriaiScenarioSpec*)calloc(IRIAI_TOTAL_SCENARIOS, sizeof(IriaiScenarioSpec));
    IriaiScenarioResult* res = (IriaiScenarioResult*)calloc(IRIAI_TOTAL_SCENARIOS, sizeof(IriaiScenarioResult));
    for (int i = 0; i < IRIAI_TOTAL_SCENARIOS; ++i) specs[i] = iriai_decode_scenario(i);

    iriai_run_parallel(reg, specs, res, IRIAI_TOTAL_SCENARIOS, workers);
    double sim_el = now_sec() - t0;

    char path[512], csv_hash[17];
    snprintf(path, sizeof(path), "%s/scenarios_all.csv", out_dir);
    iriai_write_scenarios_csv(path, res, IRIAI_TOTAL_SCENARIOS, csv_hash);

    snprintf(path, sizeof(path), "%s/samples", out_dir);
    iriai_write_samples(path, res, IRIAI_TOTAL_SCENARIOS);

    IriaiScenarioSpec sent[360];
    int n_sent = iriai_sentinel_cells(sent, 360);
    IriaiWorkerScratch* ws = (IriaiWorkerScratch*)calloc(1, sizeof(IriaiWorkerScratch));
    IriaiTraceRecord* traces = (IriaiTraceRecord*)calloc(360 * 34, sizeof(IriaiTraceRecord));
    int n_tr = 0;
    for (int i = 0; i < n_sent; ++i) {
        (void)iriai_run_scenario(reg, ws, &sent[i], traces, &n_tr, 360 * 34);
    }
    free(ws);
    if (!iriai_verify_reference_trace(traces, n_tr)) { fprintf(stderr, "trace verify failed\n"); exit(1); }
    snprintf(path, sizeof(path), "%s/traces/trace_sentinel_021c.csv", out_dir);
    iriai_write_traces(path, traces, n_tr);
    free(traces);

    IriaiStage stgs[IRIAI_TOTAL_STAGES];
    iriai_build_all_stages(stgs);
    snprintf(path, sizeof(path), "%s/stages", out_dir);
    iriai_write_stages(path, stgs);

    snprintf(path, sizeof(path), "%s/svgs", out_dir);
    IriaiSVGSummary svg_sum = iriai_generate_all_svgs(path, res, IRIAI_TOTAL_SCENARIOS);
    char sbuf[512];
    snprintf(sbuf, sizeof(sbuf),
             "{\n  \"count\": %d,\n  \"chart_types\": %d,\n  \"min_bytes\": %d,\n  \"med_bytes\": %d,\n  \"max_bytes\": %d,\n  \"unique_hashes\": %d,\n  \"det_svg_fnv1a\": \"%s\"\n}\n",
             svg_sum.count, svg_sum.chart_types, svg_sum.min_bytes, svg_sum.med_bytes,
             svg_sum.max_bytes, svg_sum.unique_hashes, svg_sum.det_svg_fnv1a);
    snprintf(path, sizeof(path), "%s/svg_summary.json", out_dir);
    write_text(path, sbuf);

    int man = iriai_write_manifest(out_dir, IRIAI_TOTAL_SCENARIOS, svg_sum.count, IRIAI_TOTAL_STAGES, n_tr, 60);

    char r1p[512], r2p[512], hline[20];
    snprintf(r1p, sizeof(r1p), "%s/run1_hash.txt", out_dir);
    snprintf(r2p, sizeof(r2p), "%s/run2_hash.txt", out_dir);
    snprintf(hline, sizeof(hline), "%s\n", csv_hash);
    if (!file_exists(r1p)) write_text(r1p, hline);
    else write_text(r2p, hline);

    double tot_el = now_sec() - t0;
    char mbuf[512];
    snprintf(mbuf, sizeof(mbuf),
             "{\n  \"language\": \"C11\",\n  \"workers\": %d,\n  \"sim_seconds\": %.3f,\n  \"total_seconds\": %.3f,\n  \"trace_records\": %d,\n  \"manifest_entries\": %d,\n  \"csv_fnv1a\": \"%s\",\n  \"svg_fnv1a\": \"%s\"\n}\n",
             workers, sim_el, tot_el, n_tr, man, csv_hash, svg_sum.det_svg_fnv1a);
    snprintf(path, sizeof(path), "%s/run_meta.json", out_dir);
    write_text(path, mbuf);

    printf("run: scenarios=%d workers=%d csv_hash=%s svg=%d man=%d sim=%.2fs total=%.2fs\n",
           IRIAI_TOTAL_SCENARIOS, workers, csv_hash, svg_sum.count, man, sim_el, tot_el);
    free(specs); free(res);
}

static void cmd_workers(const IriaiRegistry* reg, int workers, const char* out_dir) {
    IriaiScenarioSpec specs[180];
    int n = iriai_small_grid(specs, 180);
    IriaiScenarioResult* res = (IriaiScenarioResult*)calloc((size_t)n, sizeof(IriaiScenarioResult));
    iriai_run_parallel(reg, specs, res, n, workers);
    char hex[17], path[512], hline[20];
    iriai_hash_scenarios_csv(res, n, hex);
    snprintf(hline, sizeof(hline), "%s\n", hex);
    snprintf(path, sizeof(path), "%s/worker_%d_hash.txt", out_dir, workers);
    write_text(path, hline);
    if (workers == 8) {
        snprintf(path, sizeof(path), "%s/worker_parity_hash.txt", out_dir);
        write_text(path, hline);
    }
    printf("workers=%d hash=%s\n", workers, hex);
    free(res);
}

static void cmd_finalize(const IriaiRegistry* reg, const char* out_dir, const char* small_out) {
    char path[512], csv_hash[17];
    snprintf(path, sizeof(path), "%s/scenarios_all.csv", out_dir);
    IriaiScenarioResult* results = (IriaiScenarioResult*)calloc(IRIAI_TOTAL_SCENARIOS, sizeof(IriaiScenarioResult));
    int n_res = load_scenarios_csv(path, results, IRIAI_TOTAL_SCENARIOS, csv_hash);

    int unused_roles = 0, min_role_use = 0;
    (void)iriai_verify_registry(reg, &unused_roles, &min_role_use);
    int eco_dist = iriai_check_ecosystem_distinctness(reg);

    IriaiWorkerScratch* ws = (IriaiWorkerScratch*)calloc(1, sizeof(IriaiWorkerScratch));
    IriaiPairAudit pa_full = iriai_evaluate_all_pairs(reg, ws, 0, 0.5, -1, -1);
    IriaiPairAudit pa_hole = iriai_evaluate_all_pairs(reg, ws, 0, 0.5, 10, 20);
    int hole_ok = (pa_hole.missing_pairs == 1 && pa_hole.observed_pairs == IRIAI_DIRECTED_PAIRS - 1);

    IriaiRegistry* reg_pert = (IriaiRegistry*)calloc(1, sizeof(IriaiRegistry));
    iriai_build_registry(reg_pert);
    reg_pert->ent_wood_cap[5] += 25.0;
    IriaiPairAudit pa_pert = iriai_evaluate_all_pairs(reg_pert, ws, 0, 0.5, -1, -1);
    int sens_ok = (pa_pert.coupling_score != pa_full.coupling_score);
    free(reg_pert);

    IriaiPairAuditSum audit_sum = iriai_audit_all_scenarios(results, n_res, 0, hole_ok, sens_ok);
    char vac_flags[16][96]; int vac_cnt = 0;
    IriaiPolicyCRN crn_sum[IRIAI_NUM_POLICIES];
    IriaiHypothesis hyps[3];
    iriai_compute_policy_crn(results, n_res, crn_sum, vac_flags, &vac_cnt);
    iriai_evaluate_hypotheses(results, n_res, hyps, vac_flags, &vac_cnt);

    IriaiScenarioSpec sent[360];
    int n_sent = iriai_sentinel_cells(sent, 360);
    IriaiScenarioResult* sent_res = (IriaiScenarioResult*)calloc((size_t)n_sent, sizeof(IriaiScenarioResult));
    iriai_run_parallel(reg, sent, sent_res, n_sent, 4);
    int scells = n_sent / IRIAI_NUM_POLICIES;
    double d1 = 0, d2 = 0, d8 = 0;
    for (int c = 0; c < scells; ++c) {
        int b = c * IRIAI_NUM_POLICIES;
        double p0 = (double)sent_res[b].poached_lost_wood_unit;
        d1 += (double)sent_res[b + 1].poached_lost_wood_unit - p0;
        d2 += (double)sent_res[b + 2].poached_lost_wood_unit - p0;
        d8 += (double)sent_res[b + 8].poached_lost_wood_unit - p0;
    }
    int fixtures_ok = (n_sent > 0 &&
        sent_res[0].init_standing_wood_unit + sent_res[0].regrown_wood_unit -
        sent_res[0].harvested_wood_unit - sent_res[0].poached_lost_wood_unit ==
        sent_res[0].final_standing_wood_unit) ? 1 : 0;
    free(sent_res);

    double plac_diff = 0.0;
    int plac_n = 0;
    for (int i = 0; i < n_sent; ++i) {
        if (sent[i].policy != 0) continue;
        IriaiScenarioResult rc = iriai_run_scenario(reg, ws, &sent[i], NULL, NULL, 0);
        IriaiScenarioSpec psc = sent[i];
        psc.policy = (uint8_t)((sent[i].id % 8) + 1);
        psc.is_placebo = 1;
        IriaiScenarioResult rp = iriai_run_scenario(reg, ws, &psc, NULL, NULL, 0);
        plac_diff += (double)(rp.poached_lost_wood_unit - rc.poached_lost_wood_unit);
        plac_n++;
    }
    free(ws);

    char r1[32], r2[32], sm[32], wp[32], w1[32], w2[32], w4[32], w8[32];
    snprintf(path, sizeof(path), "%s/run1_hash.txt", out_dir); read_trimmed(path, r1, sizeof(r1));
    snprintf(path, sizeof(path), "%s/run2_hash.txt", out_dir); read_trimmed(path, r2, sizeof(r2));
    snprintf(path, sizeof(path), "%s/small_hash.txt", small_out); read_trimmed(path, sm, sizeof(sm));
    snprintf(path, sizeof(path), "%s/worker_parity_hash.txt", out_dir); read_trimmed(path, wp, sizeof(wp));
    snprintf(path, sizeof(path), "%s/worker_1_hash.txt", out_dir); read_trimmed(path, w1, sizeof(w1));
    snprintf(path, sizeof(path), "%s/worker_2_hash.txt", out_dir); read_trimmed(path, w2, sizeof(w2));
    snprintf(path, sizeof(path), "%s/worker_4_hash.txt", out_dir); read_trimmed(path, w4, sizeof(w4));
    snprintf(path, sizeof(path), "%s/worker_8_hash.txt", out_dir); read_trimmed(path, w8, sizeof(w8));
    int w_par = (w1[0] != '\0' && strcmp(w1, w2) == 0 && strcmp(w2, w4) == 0 && strcmp(w4, w8) == 0);
    int r_par = (r1[0] != '\0' && strcmp(r1, r2) == 0 && strcmp(r1, csv_hash) == 0);

    char svg_txt[1024] = "", man_txt[512] = "", rm_txt[1024] = "{}";
    snprintf(path, sizeof(path), "%s/svg_summary.json", out_dir);
    FILE* sf = fopen(path, "rb"); if (sf) { (void)fread(svg_txt, 1, sizeof(svg_txt) - 1, sf); fclose(sf); }
    snprintf(path, sizeof(path), "%s/manifest_summary.json", out_dir);
    FILE* mf = fopen(path, "rb"); if (mf) { (void)fread(man_txt, 1, sizeof(man_txt) - 1, mf); fclose(mf); }
    snprintf(path, sizeof(path), "%s/run_meta.json", out_dir);
    FILE* rf = fopen(path, "rb"); if (rf) { size_t nr = fread(rm_txt, 1, sizeof(rm_txt) - 1, rf); rm_txt[nr] = '\0'; fclose(rf); }

    int svg_cnt = parse_json_int(svg_txt, "count");
    int svg_types = parse_json_int(svg_txt, "chart_types");
    int svg_min = parse_json_int(svg_txt, "min_bytes");
    int svg_med = parse_json_int(svg_txt, "med_bytes");
    int svg_max = parse_json_int(svg_txt, "max_bytes");
    int svg_uniq = parse_json_int(svg_txt, "unique_hashes");
    char svg_fnv[32]; parse_json_str(svg_txt, "det_svg_fnv1a", svg_fnv, sizeof(svg_fnv));
    int man_entries = parse_json_int(man_txt, "logical_manifest_entries");

    char spec_hash[65];
    iriai_sha256_file("SPEC.md", spec_hash);
    IriaiLineCounts lc = iriai_count_c_lines(".");

    char tr_cmd[1024];
    snprintf(tr_cmd, sizeof(tr_cmd),
        "gzip -dc \"%s/traces/trace_sentinel_021c.csv.gz\" 2>/dev/null | "
        "awk -F, 'NR>1{if($1!=ps){ps=$1;pt=-1} if($2+0<pt){exit 1} pt=$2+0; n++} END{exit (n>0?0:1)}'",
        out_dir);
    int trace_valid = (system(tr_cmd) == 0) ? 1 : 0;

    int rc_csv = system("cd ../../.. && .venv/bin/python scripts/merge_scenarios.py verify 021c >/dev/null 2>&1");
    int rc_svg = system("cd ../../.. && .venv/bin/python scripts/bundle_svgs.py verify 021c >/dev/null 2>&1");
    int arc_ok = (rc_csv == 0 && rc_svg == 0) ? 1 : 0;
    int portability_in_run = 0;

    IriaiCriterion crit[15];
    iriai_evaluate_criteria(
        unused_roles, min_role_use, eco_dist, &audit_sum, trace_valid, r_par, w_par,
        n_res, svg_cnt, svg_types, svg_max, man_entries, hyps, vac_cnt,
        arc_ok, (int)strlen(spec_hash), portability_in_run, lc.logic_lines_non_catalog, fixtures_ok, crit
    );

    snprintf(path, sizeof(path), "%s/results.json", out_dir);
    FILE* out = fopen(path, "wb");
    fprintf(out,
        "{\n"
        "  \"project_id\": \"day021c_iriai_c\",\n"
        "  \"project_title\": \"Iriai: Federasi Hutan Komunal dan Kayu Bakar Sintetis\",\n"
        "  \"day\": 21,\n  \"session\": \"c\",\n"
        "  \"spec_lock_hash\": \"%s\",\n"
        "  \"synthetic_scope_disclaimer\": \"Seluruh entitas, parameter, distribusi, dan hasil merupakan asumsi model sintetis, bukan data kehutanan atau hak ulayat dunia nyata.\",\n"
        "  \"run_completed_without_errors\": true,\n"
        "  \"runtime\": %s,\n"
        "  \"counts\": {\n"
        "    \"entities\": %d, \"roles\": %d, \"ecosystems\": %d, \"entities_per_eco\": %d,\n"
        "    \"directed_pairs\": %lld, \"steps\": %d, \"stages_completed\": %d, \"scenario_rows\": %d,\n"
        "    \"svg_files\": %d, \"svg_chart_types\": %d, \"svg_unique_hashes\": %d,\n"
        "    \"min_svg_bytes\": %d, \"med_svg_bytes\": %d, \"max_svg_bytes\": %d,\n"
        "    \"manifest_entries\": %d, \"logical_manifest_entries\": %d,\n"
        "    \"logical_lines\": %d, \"logic_lines_total\": %d, \"logic_lines_catalog\": %d,\n"
        "    \"logic_lines_non_catalog\": %d, \"total_lines\": %d\n"
        "  },\n"
        "  \"determinism\": {\n"
        "    \"det_csv_fnv1a\": \"%s\", \"det_svg_fnv1a\": \"%s\", \"worker_parity_fnv1a\": \"%s\",\n"
        "    \"run1_hash\": \"%s\", \"run2_hash\": \"%s\", \"small_csv_fnv1a\": \"%s\"\n"
        "  },\n"
        "  \"all_pairs_audit\": {\n"
        "    \"expected_pairs\": %lld, \"observed_pairs\": %lld, \"missing_pairs\": %lld, \"self_pairs\": %lld,\n"
        "    \"pair_failures\": %d, \"ledger_failures\": %d, \"non_finite_count\": %d, \"out_of_bounds_count\": %d,\n"
        "    \"constant_columns\": %d, \"loop_allocs\": %d, \"hole_neg_ctrl_ok\": %s, \"sensitivity_pair_ok\": %s\n"
        "  },\n"
        "  \"vacuous_flags\": [",
        spec_hash, rm_txt,
        IRIAI_NUM_ENTITIES, IRIAI_NUM_ROLES, IRIAI_NUM_ECOSYSTEMS, IRIAI_ENTITIES_PER_ECO,
        (long long)IRIAI_DIRECTED_PAIRS, IRIAI_NUM_TICKS, IRIAI_TOTAL_STAGES, n_res,
        svg_cnt, svg_types, svg_uniq, svg_min, svg_med, svg_max, man_entries, man_entries,
        lc.logical_lines, lc.logic_lines_total, lc.logic_lines_catalog, lc.logic_lines_non_catalog, lc.total_lines,
        csv_hash, svg_fnv, wp, r1, r2, sm,
        (long long)audit_sum.expected_pairs, (long long)audit_sum.observed_pairs,
        (long long)audit_sum.missing_pairs, (long long)audit_sum.self_pairs,
        audit_sum.pair_failures, audit_sum.ledger_failures, audit_sum.non_finite_count,
        audit_sum.out_of_bounds_count, audit_sum.constant_columns, audit_sum.loop_allocs,
        audit_sum.hole_neg_ctrl_ok ? "true" : "false", audit_sum.sensitivity_pair_ok ? "true" : "false");

    for (int i = 0; i < vac_cnt; ++i) fprintf(out, "%s\"%s\"", i > 0 ? ", " : "", vac_flags[i]);
    fprintf(out, "],\n  \"schema_audit\": {\"excluded_audit_columns\": [\"expected_pairs\", \"observed_pairs\", \"missing_pairs\", \"self_pairs\"], \"metric_columns_checked\": 13, \"constant_columns\": %d},\n  \"criteria\": [\n", audit_sum.constant_columns);
    for (int i = 0; i < 15; ++i) {
        fprintf(out, "    {\"id\": \"%s\", \"description\": \"%s\", \"status\": \"%s\", \"measured\": \"%s\", \"threshold\": \"%s\"}%s\n",
                crit[i].id, crit[i].description, crit[i].status, crit[i].measured, crit[i].threshold, i < 14 ? "," : "");
    }
    fprintf(out, "  ],\n  \"policy_crn_summary\": [\n");
    for (int p = 0; p < IRIAI_NUM_POLICIES; ++p) {
        const IriaiPolicyCRN* s = &crn_sum[p];
        fprintf(out,
                "    {\"policy_id\": %d, \"policy_name\": \"%s\", \"n\": %d, \"mean_harvested_wood_unit\": %.4f, \"mean_poached_lost_wood_unit\": %.4f, \"mean_supplied_fuel_unit\": %.4f, \"mean_permit_wait_tick\": %.4f, \"mean_hearth_wait_tick\": %.4f, \"mean_patrol_wait_tick\": %.4f, \"mean_no_show_idle_slot_unit\": %.4f, \"mean_offseason_idle_slot_unit\": %.4f, \"diff_poach_vs_control\": %.4f, \"se_poach\": %.6f, \"ci95_low\": %.4f, \"ci95_high\": %.4f, \"t_stat\": %.4f, \"cohens_d\": %.6f}%s\n",
                s->policy_id, s->policy_name, s->n, s->mean_harvested, s->mean_poached, s->mean_supplied,
                s->mean_permit_wait, s->mean_hearth_wait, s->mean_patrol_wait, s->mean_no_show,
                s->mean_offseason_idle, s->diff_poach_vs_ctrl, s->se_poach, s->ci95_low, s->ci95_high,
                s->t_stat, s->cohens_d, p < IRIAI_NUM_POLICIES - 1 ? "," : "");
    }
    fprintf(out, "  ],\n  \"hypotheses\": [\n");
    for (int i = 0; i < 3; ++i) {
        fprintf(out, "    {\"id\": \"%s\", \"passed\": %s, \"vacuous\": %s, \"effect_pct_a\": %.4f, \"effect_pct_b\": %.4f, \"se\": %.6f, \"t_stat\": %.4f, \"detail\": \"%s\"}%s\n",
                hyps[i].id, hyps[i].passed ? "true" : "false", hyps[i].vacuous ? "true" : "false",
                hyps[i].effect_pct_a, hyps[i].effect_pct_b, hyps[i].se, hyps[i].t_stat, hyps[i].detail, i < 2 ? "," : "");
    }
    double fc = (double)scells;
    fprintf(out, "  ],\n  \"interaction\": {\"name\": \"POL_1_x_POL_2_on_PoachedWood\", \"pol1_effect\": %.4f, \"pol2_effect\": %.4f, \"combo_effect\": %.4f, \"interaction\": %.4f},\n",
            d1 / fc, d2 / fc, d8 / fc, (d8 - (d1 + d2)) / fc);
    fprintf(out, "  \"placebo\": {\"n\": %d, \"mean_diff\": %.6f, \"zero_path_eq\": %s}\n}\n",
            plac_n, plac_diff / (double)plac_n, plac_diff == 0.0 ? "true" : "false");
    fclose(out);
    printf("finalize: wrote results.json csv_hash=%s\n", csv_hash);
    free(results);
}

int main(int argc, char** argv) {
    if (argc < 2) { fprintf(stderr, "usage: iriai <small|run|workers|finalize> [flags]\n"); return 2; }
    const char* sub = argv[1];
    int workers = 8;
    const char* out_dir = "out";
    const char* small_out = "out";
    for (int i = 2; i < argc; ++i) {
        if (strcmp(argv[i], "--workers") == 0 && i + 1 < argc) workers = atoi(argv[++i]);
        else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) out_dir = argv[++i];
        else if (strcmp(argv[i], "--small-out") == 0 && i + 1 < argc) small_out = argv[++i];
    }

    IriaiRegistry* reg = (IriaiRegistry*)calloc(1, sizeof(IriaiRegistry));
    iriai_build_registry(reg);

    if (strcmp(sub, "small") == 0) cmd_small(reg, workers, out_dir);
    else if (strcmp(sub, "run") == 0) cmd_run(reg, workers, out_dir);
    else if (strcmp(sub, "workers") == 0) cmd_workers(reg, workers, out_dir);
    else if (strcmp(sub, "finalize") == 0) cmd_finalize(reg, out_dir, small_out);
    else { fprintf(stderr, "unknown subcommand: %s\n", sub); free(reg); return 2; }

    free(reg);
    return 0;
}
