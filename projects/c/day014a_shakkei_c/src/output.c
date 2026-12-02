#include "output.h"
#include "rng.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *k_csv_header =
    "_scenario,disruption_id,quality_id,cost_id,capacity_id,contract_id,policy_id,"
    "units_offered,units_licensed,units_sublicensed,units_rejected,units_lost,units_queued,"
    "licensed_ratio,sublicense_ratio,rejection_ratio,loss_ratio,queued_ratio,"
    "rights_conflict_reject_ratio,royalty_leakage_idx,dispute_idx,owner_platform_conflict_idx,"
    "transaction_cost_k,royalty_gini,federation_health_score";

static void sh_format_row(char *buf, size_t cap, const ShScenarioResult *r) {
    snprintf(buf, cap,
             "sc_%05u,%u,%u,%u,%u,%u,%u,"
             "%lld,%lld,%lld,%lld,%lld,%lld,"
             "%.6f,%.6f,%.6f,%.6f,%.6f,"
             "%.6f,%.6f,%.6f,%.6f,"
             "%.3f,%.6f,%.6f\n",
             r->scenario_id, r->dis_id, r->qual_id, r->cost_id, r->cap_id, r->con_id, r->pol_id,
             (long long)r->ledger.units_offered, (long long)r->ledger.units_licensed,
             (long long)r->ledger.units_sublicensed, (long long)r->ledger.units_rejected,
             (long long)r->ledger.units_lost, (long long)r->ledger.units_queued,
             r->licensed_ratio, r->sublicense_ratio, r->rejection_ratio, r->loss_ratio, r->queued_ratio,
             r->rights_conflict_reject_ratio, r->royalty_leakage_idx, r->dispute_idx,
             r->owner_platform_conflict_idx, r->transaction_cost_k, r->royalty_gini,
             r->federation_health_score);
}

bool sh_write_scenarios_and_samples(const char *out_dir, const ShScenarioResult *results, uint32_t n_jobs) {
    char path[512];
    snprintf(path, sizeof(path), "%s/scenarios_all.csv", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;

    fprintf(fp, "_file,%s\n", k_csv_header);
    char row[1024];
    for (uint32_t i = 0; i < n_jobs; ++i) {
        sh_format_row(row, sizeof(row), &results[i]);
        fprintf(fp, "sc_%05u,%s", results[i].scenario_id, row);

        if (i < SH_NUM_SAMPLES) {
            char spath[512];
            snprintf(spath, sizeof(spath), "%s/samples/sc_%05u.csv", out_dir, i);
            FILE *sfp = fopen(spath, "w");
            if (!sfp) {
                fclose(fp);
                return false;
            }
            fprintf(sfp, "%s\n%s", k_csv_header, row);
            fclose(sfp);
        }
    }
    fclose(fp);
    return true;
}

bool sh_write_svgs_8700(const char *out_dir, const ShScenarioResult *results, uint32_t n_jobs,
                        const ShPolicyCrnRow *crn_rows, const ShDeepAnalytics *da,
                        uint32_t *max_svg_bytes_out, uint64_t *svg_hash_out) {
    uint32_t max_b = 0;
    uint64_t h = sh_fnv1a_init();
    char path[512];
    char svg_buf[2048];

    for (uint32_t i = 0; i < SH_NUM_SVGS; ++i) {
        uint32_t sc_idx = (n_jobs > 0) ? ((i * 17U) % n_jobs) : 0U;
        const ShScenarioResult *r = &results[sc_idx];
        uint32_t pol = i % SH_NUM_POLICIES;
        uint32_t dis = (i / SH_NUM_POLICIES) % SH_NUM_DISRUPTIONS;

        int bar_lic = (int)llround(r->licensed_ratio * 220.0);
        int bar_sub = (int)llround(r->sublicense_ratio * 220.0);
        int bar_rej = (int)llround(r->rejection_ratio * 220.0);
        int bar_los = (int)llround(r->loss_ratio * 220.0);
        int bar_que = (int)llround(r->queued_ratio * 220.0);
        int bar_crn = (int)llround(crn_rows[pol].mean_licensed * 220.0);
        int bar_hlth = (int)llround(da->pol_dis_health[pol][dis] * 220.0);

        int len = snprintf(
            svg_buf, sizeof(svg_buf),
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"360\" height=\"220\" viewBox=\"0 0 360 220\">\n"
            "  <rect x=\"0\" y=\"0\" width=\"360\" height=\"220\" fill=\"#f8fafc\"/>\n"
            "  <text x=\"12\" y=\"20\" font-size=\"11\" font-family=\"monospace\" fill=\"#0f172a\">"
            "Shakkei #%04u %s %s</text>\n"
            "  <rect x=\"90\" y=\"36\" width=\"%d\" height=\"16\" fill=\"#2563eb\"/>\n"
            "  <rect x=\"90\" y=\"58\" width=\"%d\" height=\"16\" fill=\"#0891b2\"/>\n"
            "  <rect x=\"90\" y=\"80\" width=\"%d\" height=\"16\" fill=\"#dc2626\"/>\n"
            "  <rect x=\"90\" y=\"102\" width=\"%d\" height=\"16\" fill=\"#d97706\"/>\n"
            "  <rect x=\"90\" y=\"124\" width=\"%d\" height=\"16\" fill=\"#64748b\"/>\n"
            "  <rect x=\"90\" y=\"148\" width=\"%d\" height=\"16\" fill=\"#16a34a\"/>\n"
            "  <rect x=\"90\" y=\"170\" width=\"%d\" height=\"16\" fill=\"#7c3aed\"/>\n"
            "  <text x=\"12\" y=\"48\" font-size=\"10\" fill=\"#334155\">Licensed</text>\n"
            "  <text x=\"12\" y=\"70\" font-size=\"10\" fill=\"#334155\">Sublicense</text>\n"
            "  <text x=\"12\" y=\"92\" font-size=\"10\" fill=\"#334155\">Rejected</text>\n"
            "  <text x=\"12\" y=\"114\" font-size=\"10\" fill=\"#334155\">Lost</text>\n"
            "  <text x=\"12\" y=\"136\" font-size=\"10\" fill=\"#334155\">Queued</text>\n"
            "  <text x=\"12\" y=\"160\" font-size=\"10\" fill=\"#334155\">CRN_Mean</text>\n"
            "  <text x=\"12\" y=\"182\" font-size=\"10\" fill=\"#334155\">Health</text>\n"
            "  <text x=\"12\" y=\"206\" font-size=\"9\" fill=\"#475569\">sc_%05u health=%.3f</text>\n"
            "</svg>\n",
            i, k_policies[pol].name, k_disruptions[dis].name,
            bar_lic < 1 ? 1 : bar_lic,
            bar_sub < 1 ? 1 : bar_sub,
            bar_rej < 1 ? 1 : bar_rej,
            bar_los < 1 ? 1 : bar_los,
            bar_que < 1 ? 1 : bar_que,
            bar_crn < 1 ? 1 : bar_crn,
            bar_hlth < 1 ? 1 : bar_hlth,
            r->scenario_id, r->federation_health_score);

        if (len <= 0 || len >= (int)sizeof(svg_buf)) return false;
        if ((uint32_t)len > max_b) max_b = (uint32_t)len;
        h = sh_fnv1a_bytes(h, svg_buf, (size_t)len);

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

bool sh_write_gallery_html(const char *out_dir) {
    char path[512];
    snprintf(path, sizeof(path), "%s/shakkei_gallery.html", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;
    fprintf(fp,
            "<!DOCTYPE html>\n<html lang=\"id\">\n<head>\n"
            "<meta charset=\"utf-8\">\n"
            "<title>Shakkei (day014a) Galeri SVG</title>\n"
            "<style>body{font-family:sans-serif;margin:24px;background:#f8fafc;}"
            ".grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(360px,1fr));gap:16px;}"
            ".card{background:#fff;border:1px solid #cbd5e1;padding:12px;border-radius:8px;}</style>\n"
            "</head>\n<body>\n"
            "<h1>Shakkei — Federasi Lisensi Konten Sintetis (day014a)</h1>\n"
            "<p>24 SVG sampel terlacak (tautan relatif; arsip penuh di svgs_all.tar.gz).</p>\n"
            "<div class=\"grid\">\n");
    for (int i = 0; i < 24; ++i) {
        fprintf(fp,
                "<div class=\"card\"><h3>svg_%04d.svg</h3>"
                "<img src=\"svgs/svg_%04d.svg\" alt=\"svg_%04d\"/></div>\n",
                i, i, i);
    }
    fprintf(fp, "</div>\n</body>\n</html>\n");
    fclose(fp);
    return true;
}

bool sh_write_reference_and_sentinel_trace(const char *out_dir, const ShRegistry *reg,
                                           const ShPairTable *pt, uint32_t *trace_rows_out) {
    char path[512];
    snprintf(path, sizeof(path), "%s/traces/trace_all_014a.csv", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;

    fprintf(fp, "trace_kind,scenario_id,step,src_entity,dst_entity,eco_dst,event_kind,"
                "units_offered,units_licensed,units_sublicensed,units_rejected,units_lost,units_queued\n");

    uint32_t rows = 0;
    /* Reference scenario: sample 1 event per step across all 825 steps (steps 0..824) */
    uint32_t step_seen[SH_NUM_STEPS] = {0};
    for (uint32_t k = 0; k < pt->count && rows < SH_NUM_STEPS; ++k) {
        uint16_t st = pt->step[k];
        if (!step_seen[st]) {
            step_seen[st] = 1;
            uint16_t s = pt->src[k];
            uint16_t d = pt->dst[k];
            uint64_t noise = sh_pair_noise_u64(s, d, 0, 0);
            ShPairEvalResult pr = sh_evaluate_license_transfer(
                &reg->entities[s], &reg->entities[d], 0, 2, 2, 3, 0, 0, noise);
            fprintf(fp, "ref,0,%u,ENT_%04u,ENT_%04u,%s,%u,%lld,%lld,%lld,%lld,%lld,%lld\n",
                    st, s, d, k_ecosystems[reg->entities[d].eco_id].code, pr.event_kind,
                    (long long)pr.ledger.units_offered, (long long)pr.ledger.units_licensed,
                    (long long)pr.ledger.units_sublicensed, (long long)pr.ledger.units_rejected,
                    (long long)pr.ledger.units_lost, (long long)pr.ledger.units_queued);
            rows++;
        }
    }

    /* Sentinel traces: 48 rows across sentinel policies */
    for (uint32_t r = 0; r < SH_CRN_REPS; ++r) {
        uint32_t k = (r * 38497U) % pt->count;
        uint16_t s = pt->src[k];
        uint16_t d = pt->dst[k];
        uint8_t pol = (uint8_t)(r % SH_NUM_POLICIES);
        uint64_t noise = sh_pair_noise_u64(s, d, 1000U + r, r + 1U);
        ShPairEvalResult pr = sh_evaluate_license_transfer(
            &reg->entities[s], &reg->entities[d], (uint8_t)(1 + (r % 9)), (uint8_t)(2 + (r % 8)),
            (uint8_t)(r % 5), 2, (uint8_t)(r % 5), pol, noise);
        fprintf(fp, "sentinel,%u,%u,ENT_%04u,ENT_%04u,%s,%u,%lld,%lld,%lld,%lld,%lld,%lld\n",
                1000U + r, pt->step[k], s, d, k_ecosystems[reg->entities[d].eco_id].code, pr.event_kind,
                (long long)pr.ledger.units_offered, (long long)pr.ledger.units_licensed,
                (long long)pr.ledger.units_sublicensed, (long long)pr.ledger.units_rejected,
                (long long)pr.ledger.units_lost, (long long)pr.ledger.units_queued);
        rows++;
    }

    fclose(fp);
    if (trace_rows_out) *trace_rows_out = rows;
    return true;
}

bool sh_write_ecosystems_csv(const char *out_dir, const ShRegistry *reg, const ShPairTable *pt,
                             double eco_lic_ratios_out[SH_NUM_ECOSYSTEMS]) {
    uint64_t *bm = (uint64_t *)malloc((size_t)SH_BITMAP_WORDS * sizeof(uint64_t));
    if (!bm) return false;

    ShLicenseLedger eco_l[SH_NUM_ECOSYSTEMS];
    int64_t eco_cs[SH_NUM_ECOSYSTEMS];
    int64_t eco_cnt[SH_NUM_ECOSYSTEMS];
    sh_evaluate_scenario_pairs(reg, pt, bm, 0, 0, 1, 4, 2, 2, 1, 0, eco_l, eco_cs, eco_cnt);
    free(bm);

    char path[512];
    snprintf(path, sizeof(path), "%s/ecosystems.csv", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;

    fprintf(fp, "eco_id,name,rights_density,ter_scope,units_offered,units_licensed,"
                "units_sublicensed,units_rejected,units_lost,units_queued,licensed_ratio,eco_score_bp,special_metric\n");
    for (uint16_t e = 0; e < SH_NUM_ECOSYSTEMS; ++e) {
        double off = (eco_l[e].units_offered > 0) ? (double)eco_l[e].units_offered : 1.0;
        double lic_r = (double)eco_l[e].units_licensed / off;
        if (eco_lic_ratios_out) eco_lic_ratios_out[e] = lic_r;
        int32_t score = sh_compute_eco_metric(e, &eco_l[e], eco_cs[e], eco_cnt[e]);
        fprintf(fp, "%u,%s,%u,%u,%lld,%lld,%lld,%lld,%lld,%lld,%.6f,%d,%s\n",
                e, k_ecosystems[e].name, k_ecosystems[e].rights_density, k_ecosystems[e].ter_scope,
                (long long)eco_l[e].units_offered, (long long)eco_l[e].units_licensed,
                (long long)eco_l[e].units_sublicensed, (long long)eco_l[e].units_rejected,
                (long long)eco_l[e].units_lost, (long long)eco_l[e].units_queued,
                lic_r, score, k_ecosystems[e].special_metric);
    }
    fclose(fp);
    return true;
}
