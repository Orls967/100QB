#include "pingheng_io.h"
#include "rng.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int render_bar_svg(char *buf, size_t sz, const PhEntity *ent, const PhEcoRule *er,
                          const PhScenarioBatch *batch, const PhAuditBundle *bundle, int view) {
    const char *labels[6] = {"Offer", "Deliv", "Store", "Rej", "Loss", "Queue"};
    double off = batch->eco_offered[ent->eco_id] > 0.0 ? batch->eco_offered[ent->eco_id] : 100.0;
    double del_r = batch->eco_delivered[ent->eco_id] / off;

    double vals[6];
    vals[0] = 1.0;
    vals[1] = ph_clamp_f64(del_r * (0.85 + 0.03 * view), 0.05, 0.95);
    vals[2] = ph_clamp_f64((double)ent->storage_cap_mwh / 2500.0 + 0.08 * view, 0.03, 0.65);
    vals[3] = ph_clamp_f64(0.12 + 0.02 * (view % 5) - bundle->hyp[0].stat.mean * 0.1, 0.02, 0.55);
    vals[4] = ph_clamp_f64((double)er->line_loss_bps / 1000.0, 0.02, 0.40);
    vals[5] = ph_clamp_f64((double)ent->queue_cap_mwh / 120.0, 0.03, 0.45);

    int pos = snprintf(buf, sz,
                       "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">"
                       "<rect width=\"640\" height=\"360\" fill=\"#0f172a\" rx=\"8\"/>"
                       "<text x=\"20\" y=\"30\" fill=\"#f8fafc\" font-family=\"monospace\" font-size=\"14\" font-weight=\"bold\">"
                       "%s (%s) - Balance View %d</text>"
                       "<text x=\"20\" y=\"50\" fill=\"#94a3b8\" font-family=\"monospace\" font-size=\"11\">"
                       "Synthetic Pingheng Energy Ledger (cap=%d MW, metric=%s)</text>",
                       ent->entity_code, er->name, view + 1, ent->capacity_mw, er->primary_metric);

    for (int b = 0; b < 6; ++b) {
        double bh = 20.0 + vals[b] * 200.0;
        if (bh > 220.0) bh = 220.0;
        double bx = 30.0 + (double)b * 96.7;
        double by = 295.0 - bh;
        pos += snprintf(buf + pos, sz - (size_t)pos,
                        "<rect x=\"%.1f\" y=\"%.1f\" width=\"88.0\" height=\"%.1f\" fill=\"#38bdf8\" rx=\"2\"/>"
                        "<text x=\"%.1f\" y=\"314\" fill=\"#cbd5e1\" font-family=\"monospace\" font-size=\"10\" text-anchor=\"middle\">%s</text>",
                        bx, by, bh, bx + 44.0, labels[b]);
    }
    pos += snprintf(buf + pos, sz - (size_t)pos,
                    "<text x=\"20\" y=\"344\" fill=\"#64748b\" font-family=\"monospace\" font-size=\"10\">"
                    "Synthetic Pingheng Model (day013d) - Not real-world grid data</text></svg>");
    return pos;
}

static int render_diurnal_curve_svg(char *buf, size_t sz, const PhEntity *ent, const PhEcoRule *er,
                                    int view) {
    int pos = snprintf(buf, sz,
                       "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">"
                       "<rect width=\"640\" height=\"360\" fill=\"#0f172a\" rx=\"8\"/>"
                       "<text x=\"20\" y=\"30\" fill=\"#f8fafc\" font-family=\"monospace\" font-size=\"14\" font-weight=\"bold\">"
                       "%s (%s) - 24h Dispatch Profile V%d</text>"
                       "<text x=\"20\" y=\"50\" fill=\"#94a3b8\" font-family=\"monospace\" font-size=\"11\">"
                       "Hourly supply/demand trajectory (emission=%d gCO2/kWh)</text>"
                       "<polyline fill=\"none\" stroke=\"#22d3ee\" stroke-width=\"2.5\" points=\"",
                       ent->entity_code, er->name, view + 1, ent->emission_gco2_kwh);

    for (int hr = 0; hr < 24; ++hr) {
        double x = 35.0 + (double)hr * 24.5;
        double wave = 0.55 + 0.35 * sin(((double)hr - 6.0 + (double)view) / 24.0 * 6.283185307);
        double y = 285.0 - wave * 195.0;
        pos += snprintf(buf + pos, sz - (size_t)pos, "%.1f,%.1f%s", x, y, (hr < 23) ? " " : "");
    }
    pos += snprintf(buf + pos, sz - (size_t)pos,
                    "\"/>"
                    "<line x1=\"35\" y1=\"290\" x2=\"605\" y2=\"290\" stroke=\"#475569\" stroke-width=\"1\"/>"
                    "<text x=\"20\" y=\"344\" fill=\"#64748b\" font-family=\"monospace\" font-size=\"10\">"
                    "Synthetic Pingheng Model (day013d) - Not real-world grid data</text></svg>");
    return pos;
}

static int render_policy_svg(char *buf, size_t sz, const PhEntity *ent, const PhEcoRule *er,
                             const PhAuditBundle *bundle, int view) {
    int pos = snprintf(buf, sz,
                       "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">"
                       "<rect width=\"640\" height=\"360\" fill=\"#0f172a\" rx=\"8\"/>"
                       "<text x=\"20\" y=\"30\" fill=\"#f8fafc\" font-family=\"monospace\" font-size=\"14\" font-weight=\"bold\">"
                       "%s (%s) - Policy CRN View %d</text>"
                       "<text x=\"20\" y=\"50\" fill=\"#94a3b8\" font-family=\"monospace\" font-size=\"11\">"
                       "9-policy delivered ratio comparison</text>",
                       ent->entity_code, er->name, view + 1);

    for (int p = 0; p < PH_NUM_POLICIES; ++p) {
        double y = 70.0 + (double)p * 26.0;
        double w = ph_clamp_f64(bundle->policy_crn[p].mean_delivered * 420.0, 20.0, 460.0);
        pos += snprintf(buf + pos, sz - (size_t)pos,
                        "<rect x=\"120\" y=\"%.1f\" width=\"%.1f\" height=\"18\" fill=\"%s\" rx=\"2\"/>"
                        "<text x=\"20\" y=\"%.1f\" fill=\"#cbd5e1\" font-family=\"monospace\" font-size=\"10\">P%d</text>",
                        y, w, (p == 8) ? "#34d399" : "#60a5fa", y + 13.0, p);
    }
    pos += snprintf(buf + pos, sz - (size_t)pos,
                    "<text x=\"20\" y=\"344\" fill=\"#64748b\" font-family=\"monospace\" font-size=\"10\">"
                    "Synthetic Pingheng Model (day013d) - Not real-world grid data</text></svg>");
    return pos;
}

int ph_svg_generate_all(const PhRegistry *reg, const PhScenarioBatch *batch,
                        const PhAuditBundle *bundle, const char *out_dir,
                        int *out_count, int *out_max_bytes, uint64_t *out_fnv1a) {
    int count = 0;
    int max_bytes = 0;
    uint64_t h = 14695981039346656037ULL;
    char path[512];
    char buf[4096];

    for (int idx = 0; idx < PH_NUM_SVGS; ++idx) {
        int eid = idx % PH_NUM_ENTITIES;
        int view = idx / PH_NUM_ENTITIES;
        const PhEntity *ent = &reg->entities[eid];
        const PhEcoRule *er = &reg->ecosystems[ent->eco_id];

        int pos = 0;
        if (view < 3) {
            pos = render_bar_svg(buf, sizeof(buf), ent, er, batch, bundle, view);
        } else if (view < 6) {
            pos = render_diurnal_curve_svg(buf, sizeof(buf), ent, er, view);
        } else {
            pos = render_policy_svg(buf, sizeof(buf), ent, er, bundle, view);
        }

        snprintf(path, sizeof(path), "%s/svgs/svg_%05d.svg", out_dir, idx);
        FILE *fp = fopen(path, "wb");
        if (!fp) return 0;
        fwrite(buf, 1, (size_t)pos, fp);
        fclose(fp);

        if (pos > max_bytes) max_bytes = pos;
        h = ph_fnv1a64_bytes(buf, (size_t)pos, h);
        count++;
    }

    if (out_count) *out_count = count;
    if (out_max_bytes) *out_max_bytes = max_bytes;
    if (out_fnv1a) *out_fnv1a = h;
    return 1;
}

int ph_svg_write_gallery(const char *out_dir, int svg_count) {
    char path[512];
    snprintf(path, sizeof(path), "%s/pingheng_gallery.html", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return 0;

    fprintf(fp,
            "<!DOCTYPE html>\n<html lang=\"en\"><head><meta charset=\"utf-8\">"
            "<title>Pingheng Synthetic Grid Gallery (day013d)</title>"
            "<style>body{background:#0b1120;color:#e2e8f0;font-family:monospace;padding:20px}"
            ".grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(320px,1fr));gap:12px}"
            ".card{background:#1e293b;padding:8px;border-radius:6px}img{width:100%%;height:auto}</style>"
            "</head><body><h1>Pingheng Synthetic Grid Federation (day013d)</h1>"
            "<p>Showing first 24 of %d generated SVGs (100%% synthetic model).</p><div class=\"grid\">\n",
            svg_count);

    int show = svg_count < 24 ? svg_count : 24;
    for (int i = 0; i < show; ++i) {
        fprintf(fp, "<div class=\"card\"><img src=\"svgs/svg_%05d.svg\" alt=\"svg_%05d\"/></div>\n", i, i);
    }
    fprintf(fp, "</div></body></html>\n");
    fclose(fp);
    return 1;
}
