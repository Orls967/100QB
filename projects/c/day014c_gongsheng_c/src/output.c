#include "output.h"
#include "rng.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *k_csv_header =
    "_scenario,disruption_id,habitability_id,cost_id,capacity_id,contract_id,policy_id,"
    "units_offered,units_occupied,units_sublet,units_rejected,units_lost,units_stored,"
    "occupied_ratio,sublet_ratio,rejection_ratio,loss_ratio,stored_ratio,"
    "habitability_reject_ratio,arrears_idx,eviction_risk_idx,housing_gini";

static void gs_format_row(char *buf, size_t cap, const GsScenarioResult *r) {
    snprintf(buf, cap,
             "sc_%05u,%u,%u,%u,%u,%u,%u,"
             "%lld,%lld,%lld,%lld,%lld,%lld,"
             "%.6f,%.6f,%.6f,%.6f,%.6f,"
             "%.6f,%.6f,%.6f,%.6f\n",
             r->scenario_id, r->dis_id, r->hab_id, r->cost_id, r->cap_id, r->con_id, r->pol_id,
             (long long)r->ledger.units_offered, (long long)r->ledger.units_occupied,
             (long long)r->ledger.units_sublet, (long long)r->ledger.units_rejected,
             (long long)r->ledger.units_lost, (long long)r->ledger.units_stored,
             r->occupied_ratio, r->sublet_ratio, r->rejection_ratio, r->loss_ratio, r->stored_ratio,
             r->habitability_reject_ratio, r->arrears_idx, r->eviction_risk_idx, r->housing_gini);
}

bool gs_write_scenarios_and_samples(const char *out_dir, const GsScenarioResult *results, uint32_t n_jobs) {
    char path[512];
    snprintf(path, sizeof(path), "%s/scenarios_all.csv", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;

    fprintf(fp, "_file,%s\n", k_csv_header);
    char row[1024];
    for (uint32_t i = 0; i < n_jobs; ++i) {
        gs_format_row(row, sizeof(row), &results[i]);
        fprintf(fp, "sc_%05u,%s", results[i].scenario_id, row);
        if (i < GS_NUM_SAMPLES) {
            char spath[512];
            snprintf(spath, sizeof(spath), "%s/samples/sc_%05u.csv", out_dir, i);
            FILE *sfp = fopen(spath, "w");
            if (!sfp) { fclose(fp); return false; }
            fprintf(sfp, "%s\n%s", k_csv_header, row);
            fclose(sfp);
        }
    }
    fclose(fp);
    return true;
}

bool gs_write_svgs_4370(const char *out_dir, const GsScenarioResult *results, uint32_t n_jobs,
                        const GsPolicyCrnRow *crn_rows, uint32_t *max_svg_bytes_out, uint64_t *svg_hash_out) {
    uint32_t max_b = 0;
    uint64_t h = gs_fnv1a_init();
    char path[512], svg_buf[2048];

    for (uint32_t i = 0; i < GS_NUM_SVGS; ++i) {
        uint32_t sc_idx = (n_jobs > 0) ? ((i * 13U) % n_jobs) : 0U;
        const GsScenarioResult *r = &results[sc_idx];
        uint32_t pol = i % GS_NUM_POLICIES;

        double w_occ = round(r->occupied_ratio * 2200.0) / 10.0;
        double w_sub = round(r->sublet_ratio * 2200.0) / 10.0;
        double w_rej = round(r->rejection_ratio * 2200.0) / 10.0;
        double w_los = round(r->loss_ratio * 2200.0) / 10.0;
        double w_sto = round(r->stored_ratio * 2200.0) / 10.0;
        double w_crn = round(crn_rows[pol].mean_occupied * 2200.0) / 10.0;

        int len = snprintf(
            svg_buf, sizeof(svg_buf),
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"360\" height=\"190\" viewBox=\"0 0 360 190\">\n"
            "  <rect x=\"0\" y=\"0\" width=\"360\" height=\"190\" fill=\"#f8fafc\"/>\n"
            "  <text x=\"12\" y=\"20\" font-size=\"11\" font-family=\"monospace\" fill=\"#0f172a\">"
            "Gongsheng #%04u %s</text>\n"
            "  <rect x=\"90\" y=\"34\" width=\"%.1f\" height=\"14\" fill=\"#2563eb\"/>\n"
            "  <rect x=\"90\" y=\"54\" width=\"%.1f\" height=\"14\" fill=\"#0891b2\"/>\n"
            "  <rect x=\"90\" y=\"74\" width=\"%.1f\" height=\"14\" fill=\"#dc2626\"/>\n"
            "  <rect x=\"90\" y=\"94\" width=\"%.1f\" height=\"14\" fill=\"#d97706\"/>\n"
            "  <rect x=\"90\" y=\"114\" width=\"%.1f\" height=\"14\" fill=\"#64748b\"/>\n"
            "  <rect x=\"90\" y=\"138\" width=\"%.1f\" height=\"14\" fill=\"#16a34a\"/>\n"
            "  <text x=\"12\" y=\"45\" font-size=\"10\" fill=\"#334155\">Occupied</text>\n"
            "  <text x=\"12\" y=\"65\" font-size=\"10\" fill=\"#334155\">Sublet</text>\n"
            "  <text x=\"12\" y=\"85\" font-size=\"10\" fill=\"#334155\">Rejected</text>\n"
            "  <text x=\"12\" y=\"105\" font-size=\"10\" fill=\"#334155\">Lost</text>\n"
            "  <text x=\"12\" y=\"125\" font-size=\"10\" fill=\"#334155\">Stored</text>\n"
            "  <text x=\"12\" y=\"149\" font-size=\"10\" fill=\"#334155\">CRN_Mean</text>\n"
            "  <text x=\"12\" y=\"174\" font-size=\"9\" fill=\"#475569\">sc_%05u arrears=%.3f</text>\n"
            "</svg>\n",
            i, k_policies[pol].name,
            w_occ < 1.0 ? 1.0 : w_occ, w_sub < 1.0 ? 1.0 : w_sub,
            w_rej < 1.0 ? 1.0 : w_rej, w_los < 1.0 ? 1.0 : w_los,
            w_sto < 1.0 ? 1.0 : w_sto, w_crn < 1.0 ? 1.0 : w_crn,
            r->scenario_id, r->arrears_idx);

        if (len <= 0 || len >= (int)sizeof(svg_buf)) return false;
        if ((uint32_t)len > max_b) max_b = (uint32_t)len;
        h = gs_fnv1a_bytes(h, svg_buf, (size_t)len);

        snprintf(path, sizeof(path), "%s/svgs/svg_%04u.svg", out_dir, i);
        FILE *fp = fopen(path, "w");
        if (!fp) return false;
        fwrite(svg_buf, 1, (size_t)len, fp);
        fclose(fp);
    }
    if (max_svg_bytes_out) *max_svg_bytes_out = max_b;
    if (svg_hash_out) *svg_hash_out = h;
    return true;
}

bool gs_write_gallery_html(const char *out_dir) {
    char path[512];
    snprintf(path, sizeof(path), "%s/gongsheng_gallery.html", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;
    fprintf(fp, "<!DOCTYPE html>\n<html lang=\"id\">\n<head>\n<meta charset=\"utf-8\">\n"
                "<title>Gongsheng (day014c) Galeri SVG</title>\n"
                "<style>body{font-family:sans-serif;margin:24px;background:#f8fafc;}"
                ".grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(360px,1fr));gap:16px;}"
                ".card{background:#fff;border:1px solid #cbd5e1;padding:12px;border-radius:8px;}</style>\n"
                "</head>\n<body>\n<h1>Gongsheng — Federasi Hunian Sewa Sintetis (day014c)</h1>\n"
                "<p>24 SVG sampel terlacak (tautan relatif; arsip penuh di svgs_all.tar.gz).</p>\n"
                "<div class=\"grid\">\n");
    for (int i = 0; i < 24; ++i) {
        fprintf(fp, "<div class=\"card\"><h3>svg_%04d.svg</h3><img src=\"svgs/svg_%04d.svg\" alt=\"svg_%04d\"/></div>\n", i, i, i);
    }
    fprintf(fp, "</div>\n</body>\n</html>\n");
    fclose(fp);
    return true;
}

bool gs_write_reference_and_sentinel_trace(const char *out_dir, const GsRegistry *reg,
                                           const GsPairTable *pt, uint32_t *trace_rows_out) {
    char path[512];
    snprintf(path, sizeof(path), "%s/traces/trace_all_014c.csv", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;

    fprintf(fp, "trace_kind,scenario_id,step,src_entity,dst_entity,eco_dst,event_kind,"
                "units_offered,units_occupied,units_sublet,units_rejected,units_lost,units_stored\n");
    uint32_t rows = 0;
    uint32_t step_seen[GS_NUM_STEPS] = {0};
    for (uint32_t k = 0; k < pt->count && rows < GS_NUM_STEPS; ++k) {
        uint16_t st = pt->step[k];
        if (!step_seen[st]) {
            step_seen[st] = 1;
            uint16_t s = pt->src[k], d = pt->dst[k];
            uint64_t noise = gs_pair_noise_u64(s, d, 0, 0);
            GsPairEvalResult pr = gs_evaluate_housing_transfer(&reg->entities[s], &reg->entities[d], 0, 2, 2, 2, 0, 0, noise);
            fprintf(fp, "ref,0,%u,ENT_%03u,ENT_%03u,%s,%u,%lld,%lld,%lld,%lld,%lld,%lld\n",
                    st, s, d, k_ecosystems[reg->entities[d].eco_id].code, pr.event_kind,
                    (long long)pr.ledger.units_offered, (long long)pr.ledger.units_occupied,
                    (long long)pr.ledger.units_sublet, (long long)pr.ledger.units_rejected,
                    (long long)pr.ledger.units_lost, (long long)pr.ledger.units_stored);
            rows++;
        }
    }
    for (uint32_t r = 0; r < GS_CRN_REPS; ++r) {
        uint32_t k = (r * 9511U) % pt->count;
        uint16_t s = pt->src[k], d = pt->dst[k];
        uint8_t pol = (uint8_t)(r % GS_NUM_POLICIES);
        uint64_t noise = gs_pair_noise_u64(s, d, 1000U + r, r + 1U);
        GsPairEvalResult pr = gs_evaluate_housing_transfer(
            &reg->entities[s], &reg->entities[d], (uint8_t)(1 + (r % 9)), (uint8_t)(2 + (r % 6)),
            (uint8_t)(r % 5), 2, (uint8_t)(r % 4), pol, noise);
        fprintf(fp, "sentinel,%u,%u,ENT_%03u,ENT_%03u,%s,%u,%lld,%lld,%lld,%lld,%lld,%lld\n",
                1000U + r, pt->step[k], s, d, k_ecosystems[reg->entities[d].eco_id].code, pr.event_kind,
                (long long)pr.ledger.units_offered, (long long)pr.ledger.units_occupied,
                (long long)pr.ledger.units_sublet, (long long)pr.ledger.units_rejected,
                (long long)pr.ledger.units_lost, (long long)pr.ledger.units_stored);
        rows++;
    }
    fclose(fp);
    if (trace_rows_out) *trace_rows_out = rows;
    return true;
}

bool gs_write_ecosystems_csv(const char *out_dir, const GsRegistry *reg, const GsPairTable *pt,
                             double eco_occ_ratios_out[GS_NUM_ECOSYSTEMS]) {
    uint64_t *bm = (uint64_t *)malloc((size_t)GS_BITMAP_WORDS * sizeof(uint64_t));
    if (!bm) return false;
    GsHousingLedger eco_l[GS_NUM_ECOSYSTEMS];
    int64_t eco_es[GS_NUM_ECOSYSTEMS], eco_cnt[GS_NUM_ECOSYSTEMS];
    gs_evaluate_scenario_pairs(reg, pt, bm, 0, 0, 1, 3, 2, 2, 1, 0, eco_l, eco_es, eco_cnt);
    free(bm);

    char path[512];
    snprintf(path, sizeof(path), "%s/ecosystems.csv", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;
    fprintf(fp, "eco_id,name,social_tier,units_offered,units_occupied,units_sublet,"
                "units_rejected,units_lost,units_stored,occupied_ratio,eco_score_bp,special_metric\n");
    for (uint16_t e = 0; e < GS_NUM_ECOSYSTEMS; ++e) {
        double off = (eco_l[e].units_offered > 0) ? (double)eco_l[e].units_offered : 1.0;
        double orat = (double)eco_l[e].units_occupied / off;
        if (eco_occ_ratios_out) eco_occ_ratios_out[e] = orat;
        int32_t sc = gs_compute_eco_metric(e, &eco_l[e], eco_es[e], eco_cnt[e]);
        fprintf(fp, "%u,%s,%u,%lld,%lld,%lld,%lld,%lld,%lld,%.6f,%d,%s\n",
                e, k_ecosystems[e].name, k_ecosystems[e].social_tier,
                (long long)eco_l[e].units_offered, (long long)eco_l[e].units_occupied,
                (long long)eco_l[e].units_sublet, (long long)eco_l[e].units_rejected,
                (long long)eco_l[e].units_lost, (long long)eco_l[e].units_stored,
                orat, sc, k_ecosystems[e].special_metric);
    }
    fclose(fp);
    return true;
}
