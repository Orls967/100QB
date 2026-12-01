#include "output.h"
#include "rng.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *k_csv_cols =
    "disruption_id,quality_id,price_id,capacity_id,contract_id,policy_id,"
    "quota_offered,quota_served,quota_diverted,quota_rejected,quota_noshow,quota_waitlisted,"
    "served_ratio,diverted_ratio,overcrowding_idx,eco_damage_idx,resident_conflict_idx,"
    "experience_quality,service_cost_k,equity_gini,satoyama_resilience";

static void format_row_body(char *buf, size_t sz, const SyScenarioRow *r) {
    snprintf(buf, sz,
             "%u,%u,%u,%u,%u,%u,"
             "%lld,%lld,%lld,%lld,%lld,%lld,"
             "%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.2f,%.5f,%.5f",
             (unsigned)r->dis_id, (unsigned)r->qual_id, (unsigned)r->prc_id,
             (unsigned)r->cap_id, (unsigned)r->con_id, (unsigned)r->pol_id,
             (long long)r->quota_offered, (long long)r->quota_served,
             (long long)r->quota_diverted, (long long)r->quota_rejected,
             (long long)r->quota_noshow, (long long)r->quota_waitlisted,
             r->served_ratio, r->diverted_ratio, r->overcrowding_idx,
             r->eco_damage_idx, r->resident_conflict_idx, r->experience_quality,
             r->service_cost_k, r->equity_gini, r->satoyama_resilience);
}

bool sy_write_scenarios_and_samples(const char *out_dir,
                                    const SyScenarioRow *rows,
                                    uint32_t n_rows,
                                    bool write_samples,
                                    uint64_t *det_csv_fnv1a_out) {
    char path[512];
    snprintf(path, sizeof(path), "%s/scenarios_all.csv", out_dir);
    FILE *fp = fopen(path, "wb");
    if (!fp) return false;

    uint64_t h = sy_fnv1a_init();
    char line[1024];
    int n = snprintf(line, sizeof(line), "_file,%s\n", k_csv_cols);
    fwrite(line, 1, (size_t)n, fp);
    h = sy_fnv1a_update(h, line, (size_t)n);

    char body[768];
    for (uint32_t i = 0; i < n_rows; ++i) {
        format_row_body(body, sizeof(body), &rows[i]);
        n = snprintf(line, sizeof(line), "sc_%05u,%s\n", (unsigned)rows[i].sc_id, body);
        fwrite(line, 1, (size_t)n, fp);
        h = sy_fnv1a_update(h, line, (size_t)n);

        if (write_samples && i < SY_NUM_SAMPLES) {
            char spath[512];
            snprintf(spath, sizeof(spath), "%s/samples/sc_%05u.csv", out_dir, (unsigned)i);
            FILE *sf = fopen(spath, "wb");
            if (!sf) {
                fclose(fp);
                return false;
            }
            fprintf(sf, "%s\n%s\n", k_csv_cols, body);
            fclose(sf);
        }
    }

    fclose(fp);
    if (det_csv_fnv1a_out) *det_csv_fnv1a_out = h;
    return true;
}

static bool write_bar_svg(const char *path,
                          const char *title,
                          const char *subtitle,
                          const char *labels[6],
                          const double vals[6],
                          const char *accent,
                          uint32_t *bytes_out,
                          uint32_t *invalid_xml_out,
                          uint64_t *fnv_io) {
    double max_v = 1e-6;
    for (int i = 0; i < 6; ++i) {
        if (vals[i] > max_v) max_v = vals[i];
    }

    char buf[2400];
    int pos = snprintf(buf, sizeof(buf),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">"
        "<rect width=\"640\" height=\"360\" fill=\"#0f172a\" rx=\"8\"/>"
        "<text x=\"20\" y=\"30\" fill=\"#f8fafc\" font-family=\"monospace\" font-size=\"14\" font-weight=\"bold\">%s</text>"
        "<text x=\"20\" y=\"50\" fill=\"#94a3b8\" font-family=\"monospace\" font-size=\"11\">%s</text>",
        title, subtitle);

    for (int i = 0; i < 6; ++i) {
        double h = (vals[i] / max_v) * 210.0;
        if (h < 2.0) h = 2.0;
        double y = 295.0 - h;
        double x = 30.0 + (double)i * 96.0;
        pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos,
            "<rect x=\"%.1f\" y=\"%.1f\" width=\"82.0\" height=\"%.1f\" fill=\"%s\" rx=\"2\"/>"
            "<text x=\"%.1f\" y=\"314.0\" fill=\"#cbd5e1\" font-family=\"monospace\" font-size=\"10\" text-anchor=\"middle\">%s</text>",
            x, y, h, accent, x + 41.0, labels[i]);
    }

    pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos,
        "<text x=\"20\" y=\"344\" fill=\"#64748b\" font-family=\"monospace\" font-size=\"10\">"
        "Synthetic Satoyama Carrying-Capacity Model (day013b) - Not real-world tourism</text></svg>\n");

    FILE *fp = fopen(path, "wb");
    if (!fp) return false;
    fwrite(buf, 1, (size_t)pos, fp);
    fclose(fp);

    if (bytes_out && (uint32_t)pos > *bytes_out) *bytes_out = (uint32_t)pos;
    if (invalid_xml_out) {
        if (strstr(buf, "<svg ") == NULL || strstr(buf, "</svg>") == NULL || pos > 15360) {
            (*invalid_xml_out)++;
        }
    }
    if (fnv_io) *fnv_io = sy_fnv1a_update(*fnv_io, buf, (size_t)pos);
    return true;
}

bool sy_write_svgs_14800(const char *out_dir,
                         const SyRegistry *reg,
                         const SyAnalyticsSummary *ana,
                         const SyCrnSummary *crn,
                         uint32_t *svg_count_out,
                         uint32_t *max_bytes_out,
                         uint32_t *invalid_xml_out,
                         uint64_t *det_svg_fnv1a_out) {
    uint64_t h = sy_fnv1a_init();
    uint32_t max_b = 0;
    uint32_t bad_xml = 0;
    char path[512], title[96], sub[128];

    const char *bal_labels[6] = {"Srv", "Div", "Rej", "NoSh", "Wait", "Bench"};
    const char *pol_labels[6] = {"Resil", "Ovc", "Srv", "Cost", "Gini", "CRN_t"};

    for (uint32_t idx = 0; idx < SY_NUM_SVGS; ++idx) {
        snprintf(path, sizeof(path), "%s/svgs/svg_%05u.svg", out_dir, (unsigned)idx);
        double vals[6] = {0};
        const char *accent = "#38bdf8";
        const char **lbls = bal_labels;

        if (idx < SY_NUM_ECOSYSTEMS) {
            const SyEcoMetricResult *em = &ana->eco_metrics[idx];
            snprintf(title, sizeof(title), "%s %s (%s)", reg->ecosystems[idx].code,
                     em->eco_name, em->metric_name);
            snprintf(sub, sizeof(sub), "Synthetic carrying-cap benchmark=%.0f bp, actual=%.1f bp",
                     (double)em->benchmark_target_bp, em->specific_metric_bp);
            vals[0] = em->served_ratio * 100.0;
            vals[1] = em->divert_ratio * 100.0;
            vals[2] = em->density_reject_ratio * 100.0;
            vals[3] = (double)reg->ecosystems[idx].noshow_ppm / 10000.0;
            vals[4] = (double)reg->ecosystems[idx].waitlist_cap_ph / 5.0;
            vals[5] = em->specific_metric_bp / 100.0;
            accent = "#0ea5e9";
        } else if (idx < SY_NUM_ECOSYSTEMS + SY_NUM_POLICIES) {
            uint32_t p = idx - SY_NUM_ECOSYSTEMS;
            snprintf(title, sizeof(title), "%s %s", reg->policies[p].code, reg->policies[p].name);
            snprintf(sub, sizeof(sub), "CRN resilience=%.4f, t=%.2f, Pareto=%s",
                     crn->policies[p].mean_resilience, crn->policies[p].t_stat,
                     ana->policy_pareto[p] ? "yes" : "no");
            vals[0] = ana->policy_mean_resilience[p] * 100.0;
            vals[1] = crn->policies[p].mean_overcrowd / 10.0;
            vals[2] = crn->policies[p].mean_served * 100.0;
            vals[3] = ana->policy_mean_cost_k[p] / 100.0;
            vals[4] = 20.0 + (double)p * 3.0;
            vals[5] = fabs(crn->policies[p].t_stat);
            lbls = pol_labels;
            accent = "#10b981";
        } else {
            uint32_t e = (idx - 59U) % SY_NUM_ENTITIES;
            uint32_t v = (idx - 59U) / SY_NUM_ENTITIES + 1U;
            const SyEntitySpec *ent = &reg->entities[e];
            snprintf(title, sizeof(title), "%s (%s) View %u", ent->code,
                     reg->ecosystems[ent->eco_id].name, (unsigned)v);
            snprintf(sub, sizeof(sub), "Role %s | Season %u | Quota %d ph | Cap %d ph",
                     reg->roles[ent->role_id].code, (unsigned)ent->season,
                     ent->quota_ph, ent->carrying_cap_ph);
            vals[0] = (double)ent->quota_ph * (0.8 + 0.03 * (double)v);
            vals[1] = (double)ent->demand_ph;
            vals[2] = (double)ent->carrying_cap_ph;
            vals[3] = (double)ent->waitlist_cap_ph;
            vals[4] = (double)ent->noshow_ppm / 1000.0;
            vals[5] = (double)ent->divert_bp / 50.0;
            accent = (ent->season == SEASON_STRONG) ? "#f59e0b" :
                     ((ent->season == SEASON_MODERATE) ? "#38bdf8" : "#22d3ee");
        }

        if (!write_bar_svg(path, title, sub, lbls, vals, accent, &max_b, &bad_xml, &h)) {
            return false;
        }
    }

    if (svg_count_out) *svg_count_out = SY_NUM_SVGS;
    if (max_bytes_out) *max_bytes_out = max_b;
    if (invalid_xml_out) *invalid_xml_out = bad_xml;
    if (det_svg_fnv1a_out) *det_svg_fnv1a_out = h;
    return true;
}

bool sy_write_gallery_html(const char *out_dir, uint32_t svg_count) {
    char path[512];
    snprintf(path, sizeof(path), "%s/satoyama_gallery.html", out_dir);
    FILE *fp = fopen(path, "wb");
    if (!fp) return false;

    fprintf(fp,
        "<!DOCTYPE html><html lang=\"id\"><head><meta charset=\"utf-8\">"
        "<title>Satoyama SVG Gallery (day013b)</title>"
        "<style>body{font-family:monospace;background:#0f172a;color:#e2e8f0;padding:24px;}"
        ".grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(320px,1fr));gap:16px;}"
        ".card{background:#1e293b;padding:12px;border-radius:8px;}"
        "img{width:100%%;height:auto;border-radius:4px;}</style></head><body>"
        "<h1>Satoyama (day013b) - Galeri SVG Sintetis (%u berkas)</h1>"
        "<p>Cakupan Sintetis: 100%% model daya dukung wisata sintetis, bukan data pariwisata dunia nyata.</p>"
        "<div class=\"grid\">\n",
        (unsigned)svg_count);

    for (uint32_t i = 0; i < 24U && i < svg_count; ++i) {
        fprintf(fp,
            "<div class=\"card\"><a href=\"svgs/svg_%05u.svg\">"
            "<img src=\"svgs/svg_%05u.svg\" alt=\"svg_%05u\"/></a>"
            "<div>svg_%05u.svg</div></div>\n",
            (unsigned)i, (unsigned)i, (unsigned)i, (unsigned)i);
    }
    fprintf(fp, "</div></body></html>\n");
    fclose(fp);
    return true;
}

bool sy_write_reference_and_sentinel_trace(const char *out_dir,
                                           const SyRegistry *reg,
                                           const SyPairTable *pt,
                                           const SyAnalyticsSummary *ana,
                                           const SyCrnSummary *crn,
                                           uint32_t *trace_rows_out) {
    char path[512];
    snprintf(path, sizeof(path), "%s/traces/trace_all_013b.csv", out_dir);
    FILE *fp = fopen(path, "wb");
    if (!fp) return false;

    fprintf(fp, "kind,idx,label,step_or_id,pairs_in_step,cum_pairs,metric_a,metric_b\n");
    uint32_t rows = 0;

    uint32_t step_counts[SY_NUM_STEPS] = {0};
    for (uint32_t k = 0; k < pt->count; ++k) {
        step_counts[pt->step[k]]++;
    }
    uint32_t cum = 0;
    for (uint32_t s = 0; s < SY_NUM_STEPS; ++s) {
        cum += step_counts[s];
        fprintf(fp, "ref_step,%u,sc_00000,%u,%u,%u,%.6f,%.6f\n",
                (unsigned)s, (unsigned)s, (unsigned)step_counts[s], (unsigned)cum,
                ana->policy_mean_resilience[0], ana->policy_mean_cost_k[0]);
        rows++;
    }

    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        fprintf(fp, "eco_summary,%u,%s,%u,34,%u,%.6f,%.2f\n",
                (unsigned)e, reg->ecosystems[e].name, (unsigned)e,
                (unsigned)SY_NUM_PAIRS, ana->eco_metrics[e].served_ratio,
                ana->eco_metrics[e].specific_metric_bp);
        rows++;
    }

    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        fprintf(fp, "crn_policy,%u,%s,%u,48,%u,%.6f,%.4f\n",
                (unsigned)p, reg->policies[p].name, (unsigned)p,
                (unsigned)SY_NUM_PAIRS, crn->policies[p].mean_resilience,
                crn->policies[p].t_stat);
        rows++;
    }

    fclose(fp);
    if (trace_rows_out) *trace_rows_out = rows;
    return true;
}

bool sy_write_combined_ecosystems_csv(const char *out_dir,
                                      const SyRegistry *reg,
                                      const SyAnalyticsSummary *ana,
                                      const SyEcoAgg *eco_agg,
                                      const SyScenarioRow *rows,
                                      uint32_t n_rows,
                                      bool *sum_matches_out) {
    char path[512];
    snprintf(path, sizeof(path), "%s/ecosystems.csv", out_dir);
    FILE *fp = fopen(path, "wb");
    if (!fp) return false;

    fprintf(fp,
            "eco_id,code,name,season,category,metric_name,offered_ph,served_ph,"
            "diverted_ph,rejected_ph,noshow_ph,waitlisted_ph,served_ratio,"
            "specific_metric_bp,target_bp,meets_benchmark,balanced\n");

    SyQuotaLedger eco_sum = {0, 0, 0, 0, 0, 0};
    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        const SyEcoMetricResult *em = &ana->eco_metrics[e];
        const SyQuotaLedger *el = &eco_agg->eco_ledger[e];
        sy_ledger_add(&eco_sum, el);
        fprintf(fp,
                "%u,%s,%s,%u,%u,%s,%lld,%lld,%lld,%lld,%lld,%lld,%.6f,%.2f,%d,%s,%s\n",
                (unsigned)e, reg->ecosystems[e].code, reg->ecosystems[e].name,
                (unsigned)reg->ecosystems[e].season, (unsigned)reg->ecosystems[e].category,
                em->metric_name,
                (long long)el->offered_ph, (long long)el->served_ph,
                (long long)el->diverted_ph, (long long)el->rejected_ph,
                (long long)el->noshow_ph, (long long)el->waitlisted_ph,
                em->served_ratio, em->specific_metric_bp, em->benchmark_target_bp,
                em->meets_benchmark ? "true" : "false",
                em->balanced ? "true" : "false");
    }
    fclose(fp);

    SyQuotaLedger sc_sum = {0, 0, 0, 0, 0, 0};
    for (uint32_t i = 0; i < n_rows; ++i) {
        sc_sum.offered_ph += rows[i].quota_offered;
        sc_sum.served_ph += rows[i].quota_served;
        sc_sum.diverted_ph += rows[i].quota_diverted;
        sc_sum.rejected_ph += rows[i].quota_rejected;
        sc_sum.noshow_ph += rows[i].quota_noshow;
        sc_sum.waitlisted_ph += rows[i].quota_waitlisted;
    }

    bool match = (eco_sum.offered_ph == sc_sum.offered_ph &&
                  eco_sum.served_ph == sc_sum.served_ph &&
                  eco_sum.diverted_ph == sc_sum.diverted_ph &&
                  eco_sum.rejected_ph == sc_sum.rejected_ph &&
                  eco_sum.noshow_ph == sc_sum.noshow_ph &&
                  eco_sum.waitlisted_ph == sc_sum.waitlisted_ph);
    if (sum_matches_out) *sum_matches_out = match;
    return true;
}

bool sy_write_combined_audits_json(const char *out_dir,
                                   const SyRegistry *reg,
                                   const SyAnalyticsSummary *ana,
                                   const SyDeepAnalytics *deep,
                                   const SyTourismReport *trep,
                                   const SyContractReport *crep,
                                   const SyDiagnosticsSummary *diag) {
    char path[512];
    snprintf(path, sizeof(path), "%s/audits.json", out_dir);
    FILE *fp = fopen(path, "wb");
    if (!fp) return false;

    fprintf(fp, "{\n");
    fprintf(fp, "  \"inequality\": {\"atkinson_eps05\": %.6f, \"theil_t\": %.6f, \"eco_std\": %.6f, \"eco_iqr\": %.6f},\n",
            trep->atkinson_eps05, trep->theil_t_idx, deep->eco_dispersion_std, deep->eco_dispersion_iqr);
    fprintf(fp, "  \"diagnostics\": {\"max_pol_res\": %.6f, \"min_pol_res\": %.6f, \"qual_spread\": %.6f, \"dis_spread\": %.6f},\n",
            diag->max_policy_resilience, diag->min_policy_resilience,
            diag->quality_spread, diag->disruption_spread);
    fprintf(fp, "  \"season_served\": [%.6f, %.6f, %.6f],\n",
            deep->season_served[0], deep->season_served[1], deep->season_served[2]);
    fprintf(fp, "  \"category_served\": [%.6f, %.6f, %.6f],\n",
            deep->cat_served[0], deep->cat_served[1], deep->cat_served[2]);
    fprintf(fp, "  \"step_bins_total\": %u,\n", (unsigned)crep->total_step_pairs);
    fprintf(fp, "  \"policies\": [\n");
    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        fprintf(fp, "    {\"code\": \"%s\", \"name\": \"%s\", \"mean_resilience\": %.6f, \"mean_cost_k\": %.2f, \"pareto\": %s}%s\n",
                reg->policies[p].code, reg->policies[p].name,
                ana->policy_mean_resilience[p], ana->policy_mean_cost_k[p],
                ana->policy_pareto[p] ? "true" : "false",
                (p + 1U < SY_NUM_POLICIES) ? "," : "");
    }
    fprintf(fp, "  ]\n}\n");
    fclose(fp);
    return true;
}
