#include "output.h"
#include "rng.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *k_csv_cols =
    "disruption_id,quality_id,tariff_id,capacity_id,contract_id,policy_id,"
    "vol_offered_kl,vol_utilized_kl,vol_recycled_kl,vol_rejected_kl,"
    "vol_lost_kl,vol_stored_kl,utilization_ratio,recycle_ratio,rejection_ratio,"
    "loss_ratio,storage_ratio,quality_compliance_ratio,salt_intrusion_idx,"
    "crop_failure_idx,upstream_downstream_conflict_idx,conveyance_cost_k,"
    "equity_gini,basin_resilience_score";

static void format_row_body(char *buf, size_t sz, const DjScenarioRow *r) {
    snprintf(buf, sz,
             "%u,%u,%u,%u,%u,%u,"
             "%lld,%lld,%lld,%lld,%lld,%lld,"
             "%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,"
             "%.6f,%.6f,%.6f,%.3f,%.6f,%.6f",
             (unsigned)r->dis_id, (unsigned)r->qual_id, (unsigned)r->tar_id,
             (unsigned)r->cap_id, (unsigned)r->con_id, (unsigned)r->pol_id,
             (long long)r->vol_offered_kl, (long long)r->vol_utilized_kl,
             (long long)r->vol_recycled_kl, (long long)r->vol_rejected_kl,
             (long long)r->vol_lost_kl, (long long)r->vol_stored_kl,
             r->utilization_ratio, r->recycle_ratio, r->rejection_ratio,
             r->loss_ratio, r->storage_ratio, r->quality_compliance_ratio,
             r->salt_intrusion_idx, r->crop_failure_idx,
             r->upstream_downstream_conflict_idx, r->conveyance_cost_k,
             r->equity_gini, r->basin_resilience_score);
}

bool dj_write_scenarios_and_samples(const char *out_dir,
                                    const DjScenarioRow *rows,
                                    uint32_t n_rows,
                                    bool write_samples,
                                    uint64_t *det_csv_fnv1a_out) {
    char path[512];
    snprintf(path, sizeof(path), "%s/scenarios_all.csv", out_dir);
    FILE *fp = fopen(path, "wb");
    if (!fp) return false;

    uint64_t h = dj_fnv1a_init();
    char line[1024];
    int n = snprintf(line, sizeof(line), "_file,%s\n", k_csv_cols);
    fwrite(line, 1, (size_t)n, fp);
    h = dj_fnv1a_update(h, line, (size_t)n);

    char body[768];
    for (uint32_t i = 0; i < n_rows; ++i) {
        format_row_body(body, sizeof(body), &rows[i]);
        n = snprintf(line, sizeof(line), "sc_%05u,%s\n", (unsigned)rows[i].sc_id, body);
        fwrite(line, 1, (size_t)n, fp);
        h = dj_fnv1a_update(h, line, (size_t)n);

        if (write_samples && i < DJ_NUM_SAMPLES) {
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
        "Synthetic Dujiangyan Basin Model (day013a) - Not real-world hydrology</text></svg>\n");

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
    if (fnv_io) *fnv_io = dj_fnv1a_update(*fnv_io, buf, (size_t)pos);
    return true;
}

bool dj_write_svgs_8700(const char *out_dir,
                        const DjRegistry *reg,
                        const DjAnalyticsSummary *ana,
                        const DjCrnSummary *crn,
                        uint32_t *svg_count_out,
                        uint32_t *max_bytes_out,
                        uint32_t *invalid_xml_out,
                        uint64_t *det_svg_fnv1a_out) {
    uint64_t h = dj_fnv1a_init();
    uint32_t max_b = 0;
    uint32_t bad_xml = 0;
    char path[512], title[96], sub[128];

    const char *bal_labels[6] = {"Util", "Recy", "Rej", "Loss", "Stor", "Bench"};
    const char *pol_labels[6] = {"Resil", "Salt", "Util", "Cost", "Gini", "CRN_t"};

    for (uint32_t idx = 0; idx < DJ_NUM_SVGS; ++idx) {
        snprintf(path, sizeof(path), "%s/svgs/svg_%04u.svg", out_dir, (unsigned)idx);
        double vals[6] = {0};
        const char *accent = "#38bdf8";
        const char **lbls = bal_labels;

        if (idx < DJ_NUM_ECOSYSTEMS) {
            const DjEcoMetricResult *em = &ana->eco_metrics[idx];
            snprintf(title, sizeof(title), "%s %s (%s)", reg->ecosystems[idx].code,
                     em->eco_name, em->metric_name);
            snprintf(sub, sizeof(sub), "Synthetic ecosystem benchmark=%.0f bp, actual=%.1f bp",
                     (double)em->benchmark_target_bp, em->specific_metric_bp);
            vals[0] = em->utilization_ratio * 100.0;
            vals[1] = (double)reg->ecosystems[idx].reuse_bp / 100.0;
            vals[2] = em->quality_reject_ratio * 100.0;
            vals[3] = (double)reg->ecosystems[idx].base_loss_ppm / 10000.0;
            vals[4] = (double)reg->ecosystems[idx].store_cap_kl / 10.0;
            vals[5] = em->specific_metric_bp / 100.0;
            accent = "#0ea5e9";
        } else if (idx < DJ_NUM_ECOSYSTEMS + DJ_NUM_POLICIES) {
            uint32_t p = idx - DJ_NUM_ECOSYSTEMS;
            snprintf(title, sizeof(title), "%s %s", reg->policies[p].code, reg->policies[p].name);
            snprintf(sub, sizeof(sub), "CRN mean resilience=%.4f, t=%.2f, Pareto=%s",
                     crn->policies[p].mean_resilience, crn->policies[p].t_stat,
                     ana->policy_pareto[p] ? "yes" : "no");
            vals[0] = ana->policy_mean_resilience[p] * 100.0;
            vals[1] = crn->policies[p].mean_salt_idx;
            vals[2] = crn->policies[p].mean_resilience * 100.0;
            vals[3] = ana->policy_mean_cost_k[p] / 100.0;
            vals[4] = 20.0 + (double)p * 3.0;
            vals[5] = fabs(crn->policies[p].t_stat);
            lbls = pol_labels;
            accent = "#10b981";
        } else {
            uint32_t e = (idx - 49U) % DJ_NUM_ENTITIES;
            uint32_t v = (idx - 49U) / DJ_NUM_ENTITIES + 1U;
            const DjEntitySpec *ent = &reg->entities[e];
            snprintf(title, sizeof(title), "%s (%s) View %u", ent->code,
                     reg->ecosystems[ent->eco_id].name, (unsigned)v);
            snprintf(sub, sizeof(sub), "Role %s | Zone %u | Supply %d kL | Cap %d kL",
                     reg->roles[ent->role_id].code, (unsigned)ent->zone,
                     ent->supply_kl, ent->canal_cap_kl);
            vals[0] = (double)ent->supply_kl * (0.8 + 0.04 * (double)v);
            vals[1] = (double)ent->demand_kl;
            vals[2] = (double)ent->canal_cap_kl;
            vals[3] = (double)ent->store_cap_kl;
            vals[4] = (double)ent->loss_ppm / 1000.0;
            vals[5] = (double)ent->reuse_bp / 50.0;
            accent = (ent->zone == ZONE_UPSTREAM) ? "#22d3ee" :
                     ((ent->zone == ZONE_MIDSTREAM) ? "#38bdf8" : "#f59e0b");
        }

        if (!write_bar_svg(path, title, sub, lbls, vals, accent, &max_b, &bad_xml, &h)) {
            return false;
        }
    }

    if (svg_count_out) *svg_count_out = DJ_NUM_SVGS;
    if (max_bytes_out) *max_bytes_out = max_b;
    if (invalid_xml_out) *invalid_xml_out = bad_xml;
    if (det_svg_fnv1a_out) *det_svg_fnv1a_out = h;
    return true;
}

bool dj_write_gallery_html(const char *out_dir, uint32_t svg_count) {
    char path[512];
    snprintf(path, sizeof(path), "%s/dujiangyan_gallery.html", out_dir);
    FILE *fp = fopen(path, "wb");
    if (!fp) return false;

    fprintf(fp,
        "<!DOCTYPE html><html lang=\"id\"><head><meta charset=\"utf-8\">"
        "<title>Dujiangyan SVG Gallery (day013a)</title>"
        "<style>body{font-family:monospace;background:#0f172a;color:#e2e8f0;padding:24px;}"
        ".grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(320px,1fr));gap:16px;}"
        ".card{background:#1e293b;padding:12px;border-radius:8px;}"
        "img{width:100%%;height:auto;border-radius:4px;}</style></head><body>"
        "<h1>Dujiangyan (day013a) - Galeri SVG Sintetis (%u berkas)</h1>"
        "<p>Cakupan Sintetis: 100%% model irigasi sintetis, bukan data hidrologi dunia nyata.</p>"
        "<div class=\"grid\">\n",
        (unsigned)svg_count);

    uint32_t show = (svg_count < 24U) ? svg_count : 24U;
    for (uint32_t i = 0; i < show; ++i) {
        fprintf(fp,
            "<div class=\"card\"><a href=\"svgs/svg_%04u.svg\">"
            "<img src=\"svgs/svg_%04u.svg\" alt=\"svg_%04u\"/></a>"
            "<div>svg_%04u.svg</div></div>\n",
            (unsigned)i, (unsigned)i, (unsigned)i, (unsigned)i);
    }
    fprintf(fp, "</div></body></html>\n");
    fclose(fp);
    return true;
}

bool dj_write_reference_and_sentinel_trace(const char *out_dir,
                                           const DjRegistry *reg,
                                           const DjPairTable *pt,
                                           const DjAnalyticsSummary *ana,
                                           const DjCrnSummary *crn,
                                           uint32_t *trace_rows_out) {
    char path[512];
    snprintf(path, sizeof(path), "%s/traces/trace_all_013a.csv", out_dir);
    FILE *fp = fopen(path, "wb");
    if (!fp) return false;

    fprintf(fp, "kind,idx,label,step_or_id,pairs_in_step,cum_pairs,metric_a,metric_b\n");
    uint32_t rows = 0;

    uint32_t step_counts[DJ_NUM_STEPS] = {0};
    for (uint32_t k = 0; k < pt->count; ++k) {
        step_counts[pt->step[k]]++;
    }
    uint32_t cum = 0;
    for (uint32_t s = 0; s < DJ_NUM_STEPS; ++s) {
        cum += step_counts[s];
        fprintf(fp, "ref_step,%u,sc_00000,%u,%u,%u,%.6f,%.6f\n",
                (unsigned)s, (unsigned)s, (unsigned)step_counts[s], (unsigned)cum,
                ana->policy_mean_resilience[0], ana->policy_mean_cost_k[0]);
        rows++;
    }

    for (uint32_t e = 0; e < DJ_NUM_ECOSYSTEMS; ++e) {
        fprintf(fp, "eco_summary,%u,%s,%u,34,%u,%.6f,%.2f\n",
                (unsigned)e, reg->ecosystems[e].name, (unsigned)e,
                (unsigned)DJ_NUM_PAIRS, ana->eco_metrics[e].utilization_ratio,
                ana->eco_metrics[e].specific_metric_bp);
        rows++;
    }

    for (uint32_t p = 0; p < DJ_NUM_POLICIES; ++p) {
        fprintf(fp, "crn_policy,%u,%s,%u,48,%u,%.6f,%.4f\n",
                (unsigned)p, reg->policies[p].name, (unsigned)p,
                (unsigned)DJ_NUM_PAIRS, crn->policies[p].mean_resilience,
                crn->policies[p].t_stat);
        rows++;
    }

    fclose(fp);
    if (trace_rows_out) *trace_rows_out = rows;
    return true;
}

bool dj_write_ecosystem_reports(const char *out_dir,
                                const DjRegistry *reg,
                                const DjAnalyticsSummary *ana) {
    char path[512];
    for (uint32_t e = 0; e < DJ_NUM_ECOSYSTEMS; ++e) {
        snprintf(path, sizeof(path), "%s/ecosystems/eco_%02u.json", out_dir, (unsigned)e);
        FILE *fp = fopen(path, "wb");
        if (!fp) return false;
        const DjEcoMetricResult *em = &ana->eco_metrics[e];
        fprintf(fp,
            "{\n  \"eco_id\": %u,\n  \"code\": \"%s\",\n  \"name\": \"%s\",\n"
            "  \"zone\": %u,\n  \"metric_name\": \"%s\",\n"
            "  \"utilization_ratio\": %.6f,\n  \"quality_reject_ratio\": %.6f,\n"
            "  \"specific_metric_bp\": %.2f,\n  \"benchmark_target_bp\": %d,\n"
            "  \"meets_benchmark\": %s,\n  \"balanced\": %s\n}\n",
            (unsigned)e, reg->ecosystems[e].code, reg->ecosystems[e].name,
            (unsigned)reg->ecosystems[e].zone, em->metric_name,
            em->utilization_ratio, em->quality_reject_ratio,
            em->specific_metric_bp, em->benchmark_target_bp,
            em->meets_benchmark ? "true" : "false",
            em->balanced ? "true" : "false");
        fclose(fp);
    }
    return true;
}
