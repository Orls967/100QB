#include "svg_charts.h"

#include <math.h>
#include <stdio.h>

static void svg_header(FILE *fp, int w, int h, const char *title) {
    fprintf(fp,
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" viewBox=\"0 0 %d %d\">\n"
            "  <rect width=\"%d\" height=\"%d\" fill=\"#0f172a\" rx=\"6\"/>\n"
            "  <text x=\"14\" y=\"22\" fill=\"#f8fafc\" font-size=\"12\" font-family=\"monospace\">%s</text>\n",
            w, h, w, h, w, h, title);
}

static void svg_footer(FILE *fp) {
    fputs("</svg>\n", fp);
}

static void draw_flow_bars(FILE *fp, const NgScenarioRow *r) {
    const char *labels[5] = {"Settled", "Netted", "Rejected", "Lost", "Buffered"};
    const char *colors[5] = {"#22c55e", "#38bdf8", "#f59e0b", "#ef4444", "#a855f7"};
    double buf_r = 1.0 - r->settled_ratio - r->netted_ratio - r->rejected_ratio - r->lost_ratio;
    if (buf_r < 0.0) buf_r = 0.0;
    double vals[5] = {r->settled_ratio, r->netted_ratio, r->rejected_ratio, r->lost_ratio, buf_r};

    for (int i = 0; i < 5; ++i) {
        int y = 36 + i * 20;
        int w = (int)(vals[i] * 220.0);
        if (w < 2) w = 2;
        fprintf(fp,
                "  <text x=\"14\" y=\"%d\" fill=\"#94a3b8\" font-size=\"10\" font-family=\"monospace\">%-8s</text>\n"
                "  <rect x=\"84\" y=\"%d\" width=\"%d\" height=\"13\" fill=\"%s\" rx=\"2\"/>\n"
                "  <text x=\"%d\" y=\"%d\" fill=\"#e2e8f0\" font-size=\"10\" font-family=\"monospace\">%.3f</text>\n",
                y + 10, labels[i], y, w, colors[i], 90 + w, y + 10, vals[i]);
    }
    fprintf(fp,
            "  <text x=\"14\" y=\"148\" fill=\"#64748b\" font-size=\"10\" font-family=\"monospace\">"
            "D%u Q%u F%u K%u M%u P%u | ctg=%.3f lat=%.2f</text>\n",
            (unsigned)r->disruption, (unsigned)r->quality, (unsigned)r->funding,
            (unsigned)r->capacity, (unsigned)r->contract, (unsigned)r->policy,
            r->contagion_index, r->clearing_latency);
}

static void draw_stress_series(FILE *fp, const NgScenarioRow *r, const NgModelTables *mt) {
    const NgDisruptionProfile *dp = &mt->disruptions[r->disruption];
    const NgPolicySpec *ps = &mt->policies[r->policy];
    fputs("  <polyline fill=\"none\" stroke=\"#38bdf8\" stroke-width=\"2\" points=\"", fp);
    for (int i = 0; i < 24; ++i) {
        double phase = (double)i * (6.2831853 / 24.0);
        double pulse = (i >= 6 && i <= 14) ? (1.0 - dp->liquidity_shock) * 0.55 : 0.08;
        double s = (0.12 + pulse + 0.04 * sin(phase * 2.0)) * (1.0 - 0.35 * ps->repo_backstop);
        if (s > 0.95) s = 0.95;
        int x = 16 + i * 14;
        int y = 130 - (int)(s * 85.0);
        fprintf(fp, "%d,%d ", x, y);
    }
    fputs("\"/>\n", fp);
    fprintf(fp,
            "  <text x=\"14\" y=\"148\" fill=\"#94a3b8\" font-size=\"10\" font-family=\"monospace\">"
            "1290-step curve D%u P%u set=%.3f</text>\n",
            (unsigned)r->disruption, (unsigned)r->policy, r->settled_ratio);
}

static void draw_policy_scatter(FILE *fp, const NgScenarioRow *r) {
    int cx = 40 + (int)(r->settled_ratio * 260.0);
    int cy = 130 - (int)(r->contagion_index * 90.0);
    fprintf(fp,
            "  <line x1=\"32\" y1=\"132\" x2=\"340\" y2=\"132\" stroke=\"#334155\" stroke-width=\"1\"/>\n"
            "  <line x1=\"32\" y1=\"34\" x2=\"32\" y2=\"132\" stroke=\"#334155\" stroke-width=\"1\"/>\n"
            "  <circle cx=\"%d\" cy=\"%d\" r=\"6\" fill=\"#22c55e\" stroke=\"#f8fafc\" stroke-width=\"1.5\"/>\n"
            "  <text x=\"14\" y=\"148\" fill=\"#94a3b8\" font-size=\"10\" font-family=\"monospace\">"
            "Frontier set=%.3f ctg=%.3f loss=%.3f</text>\n",
            cx, cy, r->settled_ratio, r->contagion_index, r->lost_ratio);
}

static void draw_waterfall(FILE *fp, const NgScenarioRow *r) {
    double steps[4] = {1.0, r->settled_ratio, r->settled_ratio + r->netted_ratio,
                       r->settled_ratio + r->netted_ratio + r->rejected_ratio};
    const char *cols[4] = {"#64748b", "#22c55e", "#38bdf8", "#f59e0b"};
    for (int i = 0; i < 4; ++i) {
        int x = 24 + i * 80;
        int h = (int)(steps[i] * 84.0);
        if (h < 4) h = 4;
        int y = 128 - h;
        fprintf(fp, "  <rect x=\"%d\" y=\"%d\" width=\"54\" height=\"%d\" fill=\"%s\" rx=\"3\"/>\n",
                x, y, h, cols[i]);
    }
    fprintf(fp,
            "  <text x=\"14\" y=\"148\" fill=\"#94a3b8\" font-size=\"10\" font-family=\"monospace\">"
            "Ledger Waterfall Scen#%d OK=%u</text>\n",
            r->scenario_id, (unsigned)r->ledger_ok);
}

static void draw_eco_heatmap(FILE *fp, const NgScenarioRow *r, const NgRegistry *reg) {
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 15; ++col) {
            int e = row * 15 + col;
            double hc = reg->ecosystems[e].base_haircut_bps / 2000.0;
            const char *fill = (hc < 0.15) ? "#22c55e" : ((hc < 0.35) ? "#38bdf8" : ((hc < 0.65) ? "#f59e0b" : "#ef4444"));
            fprintf(fp, "  <rect x=\"%d\" y=\"%d\" width=\"19\" height=\"19\" fill=\"%s\" rx=\"2\"/>\n",
                    18 + col * 22, 36 + row * 22, fill);
        }
    }
    fprintf(fp,
            "  <text x=\"14\" y=\"148\" fill=\"#94a3b8\" font-size=\"10\" font-family=\"monospace\">"
            "60-Eco Tier Grid | Q%u P%u</text>\n",
            (unsigned)r->quality, (unsigned)r->policy);
}

static void draw_ring_summary(FILE *fp, const NgScenarioRow *r) {
    int rad1 = 22 + (int)(r->settled_ratio * 24.0);
    int rad2 = 10 + (int)(r->contagion_index * 24.0);
    fprintf(fp,
            "  <circle cx=\"110\" cy=\"84\" r=\"%d\" fill=\"none\" stroke=\"#22c55e\" stroke-width=\"6\"/>\n"
            "  <circle cx=\"230\" cy=\"84\" r=\"%d\" fill=\"none\" stroke=\"#ef4444\" stroke-width=\"6\"/>\n"
            "  <text x=\"14\" y=\"148\" fill=\"#94a3b8\" font-size=\"10\" font-family=\"monospace\">"
            "Settle=%d%% Contagion=%d%%</text>\n",
            rad1, rad2, (int)(r->settled_ratio * 100.0), (int)(r->contagion_index * 100.0));
}

int ng_svg_write_chart(const char *path, NgChartKind kind, const NgScenarioRow *row,
                       const NgRegistry *reg, const NgModelTables *mt, int chart_idx) {
    FILE *fp = fopen(path, "w");
    if (!fp) return 0;

    char title[96];
    snprintf(title, sizeof(title), "Nagare day013c #%05d (Scen %d)", chart_idx, row->scenario_id);
    svg_header(fp, 380, 160, title);

    switch (kind) {
        case NG_CHART_FLOW_BARS: draw_flow_bars(fp, row); break;
        case NG_CHART_STRESS_SERIES: draw_stress_series(fp, row, mt); break;
        case NG_CHART_POLICY_SCATTER: draw_policy_scatter(fp, row); break;
        case NG_CHART_WATERFALL: draw_waterfall(fp, row); break;
        case NG_CHART_ECO_HEATMAP: draw_eco_heatmap(fp, row, reg); break;
        case NG_CHART_RING_SUMMARY: draw_ring_summary(fp, row); break;
        default: draw_flow_bars(fp, row); break;
    }

    svg_footer(fp);
    fclose(fp);
    return 1;
}
