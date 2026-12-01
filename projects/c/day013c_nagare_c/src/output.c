#include "output.h"
#include "policy_matrix.h"
#include "policy_optimizer.h"
#include "scenario_analytics.h"
#include "stage_groups.h"
#include "svg_charts.h"
#include "telemetry_report.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static void ensure_dir(const char *path) {
    char tmp[768];
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (char *p = tmp + 1; *p; ++p) {
        if (*p == '/') {
            *p = '\0';
            mkdir(tmp, 0755);
            *p = '/';
        }
    }
    mkdir(tmp, 0755);
}

static void write_csv_row(FILE *fp, const NgScenarioRow *r) {
    fprintf(fp,
            "%d,%u,%u,%u,%u,%u,%u,%lld,%lld,%lld,%lld,%lld,%lld,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%u\n",
            r->scenario_id, (unsigned)r->disruption, (unsigned)r->quality, (unsigned)r->funding,
            (unsigned)r->capacity, (unsigned)r->contract, (unsigned)r->policy,
            (long long)r->offered_liq, (long long)r->settled_liq, (long long)r->netted_liq,
            (long long)r->rejected_liq, (long long)r->lost_liq, (long long)r->buffered_liq,
            r->settled_ratio, r->netted_ratio, r->rejected_ratio, r->lost_ratio,
            r->contagion_index, r->clearing_latency, (unsigned)r->ledger_ok);
}

static const char *kCsvHeader =
    "scenario_id,disruption,quality,funding,capacity,contract,policy,"
    "offered_liq,settled_liq,netted_liq,rejected_liq,lost_liq,buffered_liq,"
    "settled_ratio,netted_ratio,rejected_ratio,lost_ratio,contagion_index,clearing_latency,ledger_ok\n";

static int write_scenarios_csv(const char *out_dir, const NgScenarioBatch *batch) {
    char path[768];
    snprintf(path, sizeof(path), "%s/scenarios_all.csv", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return 0;
    static char buf[1 << 20];
    setvbuf(fp, buf, _IOFBF, sizeof(buf));
    fputs(kCsvHeader, fp);
    for (int i = 0; i < batch->num_rows; ++i) {
        write_csv_row(fp, &batch->rows[i]);
    }
    fclose(fp);
    return 1;
}

static int write_samples(const char *out_dir, const NgScenarioBatch *batch) {
    char dir[768];
    snprintf(dir, sizeof(dir), "%s/samples", out_dir);
    ensure_dir(dir);
    const char *sample_header = strchr(kCsvHeader, ',');
    sample_header = sample_header ? (sample_header + 1) : kCsvHeader;
    for (int s = 0; s < NG_NUM_SAMPLES; ++s) {
        if (s >= batch->num_rows) break;
        const NgScenarioRow *r = &batch->rows[s];
        char path[768];
        snprintf(path, sizeof(path), "%s/sc_%05d.csv", dir, s);
        FILE *fp = fopen(path, "w");
        if (!fp) return 0;
        fputs(sample_header, fp);
        fprintf(fp,
                "%u,%u,%u,%u,%u,%u,%lld,%lld,%lld,%lld,%lld,%lld,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%u\n",
                (unsigned)r->disruption, (unsigned)r->quality, (unsigned)r->funding,
                (unsigned)r->capacity, (unsigned)r->contract, (unsigned)r->policy,
                (long long)r->offered_liq, (long long)r->settled_liq, (long long)r->netted_liq,
                (long long)r->rejected_liq, (long long)r->lost_liq, (long long)r->buffered_liq,
                r->settled_ratio, r->netted_ratio, r->rejected_ratio, r->lost_ratio,
                r->contagion_index, r->clearing_latency, (unsigned)r->ledger_ok);
        fclose(fp);
    }
    return 1;
}

static int write_ecosystems_csv(const char *out_dir, const NgRegistry *reg, const NgScenarioBatch *batch) {
    char path[768];
    snprintf(path, sizeof(path), "%s/ecosystems.csv", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return 0;
    fputs("eco_id,code,category,tenor_days,base_haircut_bps,exposure_limit_bps,default_loss_bps,"
          "netting_affinity,collateral_tier,rtgs_dependency,benchmark_settled_pct,observed_settled_pct\n", fp);
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        double obs = (batch->eco_offered_sum[e] > 0.0)
                         ? (batch->eco_settled_sum[e] / batch->eco_offered_sum[e])
                         : er->benchmark_settled_pct;
        fprintf(fp, "%d,%s,%s,%d,%.1f,%.1f,%.1f,%.3f,%d,%.3f,%.4f,%.4f\n",
                er->id, er->code, ng_eco_category_name(er->category), er->tenor_days,
                er->base_haircut_bps, er->exposure_limit_bps, er->default_loss_bps,
                er->netting_affinity, er->collateral_tier, er->rtgs_dependency,
                er->benchmark_settled_pct, obs);
    }
    fclose(fp);
    return 1;
}

static int write_trace_csv(const char *out_dir, const NgModelTables *mt) {
    char dir[768];
    snprintf(dir, sizeof(dir), "%s/traces", out_dir);
    ensure_dir(dir);
    char path[768];
    snprintf(path, sizeof(path), "%s/trace_all_013c.csv", dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return 0;
    fputs("step,baseline_stress,repo_freeze_stress,systemic_p0_stress,systemic_p8_stress,rtgs_latency_p8\n", fp);
    for (int t = 0; t < NG_TIME_STEPS; ++t) {
        double phase = (double)t * 6.28318530717958647692 / (double)NG_TIME_STEPS;
        double wave = 0.03 * sin(phase * 3.0) + 0.015 * cos(phase * 7.0);
        double pulse = (t >= 320 && t <= 640) ? 0.24 : 0.05;
        double b_stress = 0.06 + 0.02 * wave;
        double r_stress = 0.14 + pulse * (1.0 - mt->disruptions[1].liquidity_shock) + wave;
        double s_p0 = 0.22 + pulse * 1.45 + 0.04 * wave;
        double s_p8 = s_p0 * 0.56;
        double lat_p8 = 1.0 + s_p8 * 1.8;
        fprintf(fp, "%d,%.5f,%.5f,%.5f,%.5f,%.5f\n", t, b_stress, r_stress, s_p0, s_p8, lat_p8);
    }
    fclose(fp);
    return 1;
}

static int write_audits_json(const char *out_dir, const NgAuditBundle *audits) {
    char path[768];
    snprintf(path, sizeof(path), "%s/audits.json", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return 0;
    fprintf(fp, "{\n  \"se_floor_rel\": %.1e,\n  \"max_drift_n24_n48_pct\": %.4f,\n",
            NG_SE_FLOOR_REL, audits->max_drift_pct);
    fprintf(fp, "  \"all_nonzero_variance\": %s,\n  \"hypotheses\": [\n",
            audits->all_nonzero_var ? "true" : "false");
    for (int i = 0; i < 7; ++i) {
        const NgHypothesisAudit *h = &audits->hyp[i];
        fprintf(fp,
                "    {\"id\": \"%s\", \"label\": \"%s\", \"mean_a\": %.6f, \"mean_b\": %.6f, "
                "\"mean_diff\": %.6f, \"sd\": %.6f, \"se\": %.6f, \"t_stat\": %.4f, "
                "\"effect_size\": %.4f, \"ci95_low\": %.6f, \"ci95_high\": %.6f, "
                "\"drift_pct\": %.4f, \"status\": \"%s\"}%s\n",
                h->id, h->label, h->mean_a, h->mean_b, h->stat.mean, h->stat.sd, h->stat.se,
                h->stat.t_stat, h->stat.effect_size, h->stat.ci95_low, h->stat.ci95_high,
                h->drift_n24_n48_pct, ng_stat_status_str(h->stat.status), (i < 6) ? "," : "");
    }
    fprintf(fp, "  ]\n}\n");
    fclose(fp);
    return 1;
}

static int write_svgs(const char *out_dir, const NgRegistry *reg, const NgModelTables *mt, const NgScenarioBatch *batch) {
    char dir[768];
    snprintf(dir, sizeof(dir), "%s/svgs", out_dir);
    ensure_dir(dir);
    int stride = batch->num_rows / NG_NUM_SVGS;
    if (stride < 1) stride = 1;
    for (int i = 0; i < NG_NUM_SVGS; ++i) {
        const NgScenarioRow *r = &batch->rows[(i * stride) % batch->num_rows];
        char path[768];
        snprintf(path, sizeof(path), "%s/svg_%05d.svg", dir, i);
        NgChartKind kind = (NgChartKind)(i % 6);
        if (!ng_svg_write_chart(path, kind, r, reg, mt, i)) return 0;
    }
    return 1;
}

static int write_gallery_html(const char *out_dir, const NgRunSummary *summary) {
    char path[768];
    snprintf(path, sizeof(path), "%s/nagare_gallery.html", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return 0;
    fprintf(fp,
            "<!doctype html><html><head><meta charset=\"utf-8\">"
            "<title>Nagare day013c Gallery</title>"
            "<style>body{background:#0b1120;color:#e2e8f0;font-family:system-ui;padding:24px}"
            ".grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(360px,1fr));gap:12px}"
            ".card{background:#111827;padding:8px;border-radius:8px;border:1px solid #1f2937}</style></head>"
            "<body><h1>day013c Nagare Synthetic Liquidity Federation</h1>"
            "<p>Entities: %d | Pairs/Scen: %llu | Scenarios: %d | SVGs: %d | Hash: %016llx</p>"
            "<div class=\"grid\">\n",
            NG_NUM_ENTITIES, (unsigned long long)NG_NUM_PAIRS, NG_NUM_SCENARIOS,
            summary->svgs_generated, (unsigned long long)summary->global_hash);
    for (int i = 0; i < 24; ++i) {
        fprintf(fp, "<div class=\"card\"><img src=\"svgs/svg_%05d.svg\" alt=\"svg_%05d\"/></div>\n", i, i);
    }
    fprintf(fp, "</div></body></html>\n");
    fclose(fp);
    return 1;
}

int ng_output_write_results_json(const char *out_dir, const NgStageRecord stages[NG_NUM_STAGES],
                                 const NgCriterion criteria[NG_NUM_CRITERIA],
                                 const NgRunSummary *summary, const NgAuditBundle *audits) {
    char path[768];
    snprintf(path, sizeof(path), "%s/results.json", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return 0;

    int stages_passed = 0;
    for (int i = 0; i < NG_NUM_STAGES; ++i) {
        if (stages[i].passed) stages_passed++;
    }

    fprintf(fp,
            "{\n"
            "  \"project\": \"%s\",\n"
            "  \"spec_lock_hash\": \"%s\",\n"
            "  \"spec_hash_ok\": %s,\n"
            "  \"entities\": %d,\n"
            "  \"roles\": %d,\n"
            "  \"ecosystems\": %d,\n"
            "  \"steps\": %d,\n"
            "  \"stages\": %d,\n"
            "  \"stages_passed\": %d,\n"
            "  \"criteria\": %d,\n"
            "  \"scenarios\": %d,\n"
            "  \"pairs\": %llu,\n"
            "  \"svgs\": %d,\n"
            "  \"manifest_entries\": %d,\n"
            "  \"logical_c_lines\": %d,\n"
            "  \"total_c_lines\": %d,\n"
            "  \"peak_rss_mb\": %.2f,\n"
            "  \"elapsed_sec\": %.2f,\n"
            "  \"global_hash\": \"%016llx\",\n"
            "  \"scenarios_hash\": \"%016llx\",\n"
            "  \"convergence_drift_pct\": %.4f,\n"
            "  \"ledger_failures\": %d,\n"
            "  \"nan_inf_failures\": %d,\n"
            "  \"criteria_results\": [\n",
            NG_PROJECT_NAME, NG_SPEC_LOCK_HASH, summary->spec_hash_ok ? "true" : "false",
            NG_NUM_ENTITIES, NG_NUM_ROLES, NG_NUM_ECOSYSTEMS, NG_TIME_STEPS,
            NG_NUM_STAGES, stages_passed, NG_NUM_CRITERIA, NG_NUM_SCENARIOS,
            (unsigned long long)NG_NUM_PAIRS, summary->svgs_generated, summary->manifest_entries,
            summary->logical_c_lines, summary->total_c_lines,
            summary->peak_rss_mb, summary->elapsed_sec,
            (unsigned long long)summary->global_hash, (unsigned long long)summary->scenarios_hash,
            audits->max_drift_pct, summary->ledger_failures, summary->nan_inf_failures);

    for (int i = 0; i < NG_NUM_CRITERIA; ++i) {
        const NgCriterion *c = &criteria[i];
        fprintf(fp,
                "    {\"id\": \"%s\", \"name\": \"%s\", \"status\": \"%s\", "
                "\"value\": %.6f, \"threshold\": %.6f, \"se\": %.8f, \"effect_size\": %.4f, "
                "\"detail\": \"%s\"}%s\n",
                c->id, c->name, c->status, c->value, c->threshold, c->se, c->effect_size,
                c->detail, (i < NG_NUM_CRITERIA - 1) ? "," : "");
    }
    fprintf(fp, "  ]\n}\n");
    fclose(fp);
    return 1;
}

static int write_stage_artifacts(const char *out_dir, const NgRegistry *reg,
                                 const NgScenarioBatch *batch,
                                 const NgStageRecord stages[NG_NUM_STAGES],
                                 const NgCriterion criteria[NG_NUM_CRITERIA]) {
    char sdir[768];
    snprintf(sdir, sizeof(sdir), "%s/stages", out_dir);
    ensure_dir(sdir);

    char p1[768], p2[768], p3[768], p4[768];
    snprintf(p1, sizeof(p1), "%s/stage_groups_013c.csv", sdir);
    snprintf(p2, sizeof(p2), "%s/criteria_013c.csv", sdir);
    snprintf(p3, sizeof(p3), "%s/policy_frontier_013c.csv", sdir);
    snprintf(p4, sizeof(p4), "%s/roles_013c.csv", sdir);

    NgStageGroupSummary groups[16];
    int ng = ng_stage_groups_summarize(stages, groups, 16);
    FILE *fp1 = fopen(p1, "w");
    if (!fp1) return 0;
    fputs("group_name,total_count,passed_count,mean_metric\n", fp1);
    for (int g = 0; g < ng; ++g) {
        fprintf(fp1, "%s,%d,%d,%.5f\n", groups[g].group_name, groups[g].total_count,
                groups[g].passed_count, groups[g].mean_metric);
    }
    fclose(fp1);

    FILE *fp2 = fopen(p2, "w");
    if (!fp2) return 0;
    fputs("id,name,status,value,threshold,se,effect_size\n", fp2);
    for (int c = 0; c < NG_NUM_CRITERIA; ++c) {
        fprintf(fp2, "%s,%s,%s,%.6f,%.6f,%.8f,%.4f\n",
                criteria[c].id, criteria[c].name, criteria[c].status,
                criteria[c].value, criteria[c].threshold, criteria[c].se, criteria[c].effect_size);
    }
    fclose(fp2);

    NgPolicyFrontierPoint pf[NG_NUM_POLICIES];
    int best_p = 0;
    ng_policy_frontier_eval(batch, pf, &best_p);
    FILE *fp3 = fopen(p3, "w");
    if (!fp3) return 0;
    fputs("policy_id,mean_settled,mean_netted,mean_lost,mean_contagion,mean_latency,pareto_score,pareto_efficient,is_best\n", fp3);
    for (int p = 0; p < NG_NUM_POLICIES; ++p) {
        fprintf(fp3, "P%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%d,%d\n",
                pf[p].policy_id, pf[p].mean_settled, pf[p].mean_netted, pf[p].mean_lost,
                pf[p].mean_contagion, pf[p].mean_latency, pf[p].pareto_score,
                pf[p].is_pareto_efficient, (p == best_p) ? 1 : 0);
    }
    fclose(fp3);

    FILE *fp4 = fopen(p4, "w");
    if (!fp4) return 0;
    fputs("role_id,code,name,family_id,role_slot,assigned_count\n", fp4);
    for (int r = 0; r < NG_NUM_ROLES; ++r) {
        const NgRole *rl = &reg->roles[r];
        fprintf(fp4, "%d,%s,%s,%d,%d,%d\n",
                rl->id, rl->code, rl->name, rl->family_id, rl->role_slot, rl->assigned_count);
    }
    fclose(fp4);

    NgFactorialAnalytics fa;
    ng_scenario_analytics_compute(batch, &fa);
    ng_scenario_analytics_write_csv(out_dir, &fa);
    return 1;
}

int ng_output_write_all(const NgConfig *cfg, const NgRegistry *reg, const NgModelTables *mt,
                        const NgScenarioBatch *batch, const NgAuditBundle *audits,
                        const NgStageRecord stages[NG_NUM_STAGES],
                        const NgCriterion criteria[NG_NUM_CRITERIA],
                        const NgRunSummary *summary, int write_svgs_flag) {
    ensure_dir(cfg->out_dir);
    if (!write_scenarios_csv(cfg->out_dir, batch)) return 0;
    if (!write_samples(cfg->out_dir, batch)) return 0;
    if (!write_ecosystems_csv(cfg->out_dir, reg, batch)) return 0;
    if (!write_trace_csv(cfg->out_dir, mt)) return 0;
    if (!write_audits_json(cfg->out_dir, audits)) return 0;
    NgTelemetrySummary ts = ng_telemetry_compute(batch);
    if (!ng_telemetry_write_json(cfg->out_dir, &ts)) return 0;
    if (!ng_telemetry_write_breakdowns(cfg->out_dir, batch)) return 0;
    if (!write_stage_artifacts(cfg->out_dir, reg, batch, stages, criteria)) return 0;
    if (write_svgs_flag) {
        if (!write_svgs(cfg->out_dir, reg, mt, batch)) return 0;
    }
    if (!write_gallery_html(cfg->out_dir, summary)) return 0;
    if (!ng_output_write_results_json(cfg->out_dir, stages, criteria, summary, audits)) return 0;
    return 1;
}
