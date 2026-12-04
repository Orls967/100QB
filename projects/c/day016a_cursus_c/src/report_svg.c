#include "output.h"
#include "rng.h"
#include <stdio.h>
#include <string.h>

static int write_summary_svg_header(FILE *fp, const char *title, const char *bg) {
    return fprintf(fp,
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"800\" height=\"440\" viewBox=\"0 0 800 440\">\n"
        "<rect width=\"800\" height=\"440\" fill=\"%s\"/>\n"
        "<text x=\"32\" y=\"34\" fill=\"#f8fafc\" font-size=\"16\" font-weight=\"bold\">%s</text>\n"
        "<line x1=\"64\" y1=\"56\" x2=\"64\" y2=\"380\" stroke=\"#64748b\" stroke-width=\"1.5\"/>\n"
        "<line x1=\"64\" y1=\"380\" x2=\"760\" y2=\"380\" stroke=\"#64748b\" stroke-width=\"1.5\"/>\n",
        bg, title);
}

static int write_fig_policies(const char *path, const cr_stats_report_t *stats) {
    FILE *fp = fopen(path, "wb");
    if (!fp) return 0;
    write_summary_svg_header(fp, "Cursus S07: On-Time Delivery % Across 9 Policies (CRN Mean & CI95)", "#0f172a");
    static const char *COLS[9] = {"#60a5fa","#34d399","#fbbf24","#f87171","#a78bfa","#2dd4bf","#fb923c","#f472b6","#38bdf8"};
    for (int g = 1; g <= 4; ++g) {
        int gy = 380 - g * 80;
        fprintf(fp, "<line x1=\"64\" y1=\"%d\" x2=\"760\" y2=\"%d\" stroke=\"#334155\" stroke-dasharray=\"4,4\"/>\n", gy, gy);
        fprintf(fp, "<text x=\"18\" y=\"%d\" fill=\"#94a3b8\" font-size=\"11\">%d%%</text>\n", gy + 4, g * 25);
    }
    for (int p = 0; p < CR_NUM_POLICIES; ++p) {
        double m = stats->pol_summary[p].mean_ontime_pct;
        double ci = stats->pol_summary[p].ci95;
        int h = (int)(m * 3.2);
        if (h < 10) h = 10;
        if (h > 315) h = 315;
        int x = 84 + p * 74;
        int y = 380 - h;
        int err = (int)(ci * 3.2);
        fprintf(fp, "<rect x=\"%d\" y=\"%d\" width=\"48\" height=\"%d\" fill=\"%s\" rx=\"3\"/>\n", x, y, h, COLS[p]);
        fprintf(fp, "<line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" stroke=\"#f8fafc\" stroke-width=\"1.5\"/>\n",
                x + 24, y - err, x + 24, y + err);
        fprintf(fp, "<text x=\"%d\" y=\"400\" fill=\"#cbd5e1\" font-size=\"11\">POL_%d</text>\n", x + 6, p);
        fprintf(fp, "<text x=\"%d\" y=\"%d\" fill=\"#e2e8f0\" font-size=\"10\">%.2f</text>\n", x + 4, y - err - 5, m);
    }
    fprintf(fp, "</svg>\n");
    fclose(fp);
    return 1;
}

static int write_fig_disturbances(const char *path, const cr_stats_report_t *stats) {
    FILE *fp = fopen(path, "wb");
    if (!fp) return 0;
    write_summary_svg_header(fp, "Cursus S07: 10 Disturbance Profiles (On-Time % vs Missed Handoffs/1k)", "#111827");
    for (int d = 0; d < CR_NUM_DIS; ++d) {
        int x = 84 + d * 68;
        int h_ot = (int)(stats->dis_ontime[d] * 3.0);
        int y_ot = 380 - h_ot;
        int cy_ms = 380 - (int)(stats->dis_missed[d] * 0.65);
        if (cy_ms < 64) cy_ms = 64;
        if (cy_ms > 375) cy_ms = 375;
        fprintf(fp, "<rect x=\"%d\" y=\"%d\" width=\"34\" height=\"%d\" fill=\"#38bdf8\" fill-opacity=\"0.8\"/>\n", x, y_ot, h_ot);
        fprintf(fp, "<circle cx=\"%d\" cy=\"%d\" r=\"5\" fill=\"#f43f5e\"/>\n", x + 17, cy_ms);
        fprintf(fp, "<text x=\"%d\" y=\"400\" fill=\"#cbd5e1\" font-size=\"11\">D%d</text>\n", x + 8, d);
        fprintf(fp, "<text x=\"%d\" y=\"%d\" fill=\"#bae6fd\" font-size=\"9\">%.1f</text>\n", x + 2, y_ot - 5, stats->dis_ontime[d]);
    }
    fprintf(fp, "</svg>\n");
    fclose(fp);
    return 1;
}

static int write_fig_ecosystems(const char *path, const double eco_ontime[CR_NUM_ECOSYSTEMS]) {
    FILE *fp = fopen(path, "wb");
    if (!fp) return 0;
    write_summary_svg_header(fp, "Cursus S07: Control Benchmark Across 30 Ecosystems (E00-E29)", "#090d16");
    for (int e = 0; e < CR_NUM_ECOSYSTEMS; ++e) {
        int x = 72 + e * 22;
        int h = (int)(eco_ontime[e] * 3.1);
        if (h < 8) h = 8;
        if (h > 315) h = 315;
        int y = 380 - h;
        const char *col = (e < 4) ? "#fbbf24" : "#34d399";
        fprintf(fp, "<rect x=\"%d\" y=\"%d\" width=\"16\" height=\"%d\" fill=\"%s\"/>\n", x, y, h, col);
        fprintf(fp, "<text x=\"%d\" y=\"398\" fill=\"#94a3b8\" font-size=\"8\">%02d</text>\n", x + 2, e);
    }
    fprintf(fp, "</svg>\n");
    fclose(fp);
    return 1;
}

static int write_fig_tradeoffs(const char *path, const cr_stats_report_t *stats) {
    FILE *fp = fopen(path, "wb");
    if (!fp) return 0;
    write_summary_svg_header(fp, "Cursus S07: Policy Trade-offs (POL_1 Freq vs Throughput, POL_2 Urgency vs Disparity)", "#1e1b4b");
    fprintf(fp, "<polyline fill=\"none\" stroke=\"#38bdf8\" stroke-width=\"2.5\" points=\"");
    for (int k = 0; k < 4; ++k) {
        int x = 110 + k * 180;
        int y = 360 - (int)(stats->tradeoff_pol1[k].primary_val * 0.9);
        if (y < 70) y = 70;
        fprintf(fp, "%d,%d ", x, y);
    }
    fprintf(fp, "\"/>\n");
    fprintf(fp, "<polyline fill=\"none\" stroke=\"#fbbf24\" stroke-width=\"2.5\" points=\"");
    for (int k = 0; k < 4; ++k) {
        int x = 110 + k * 180;
        int y = 360 - (int)(stats->tradeoff_pol2[k].secondary_val * 420.0);
        if (y < 70) y = 70;
        fprintf(fp, "%d,%d ", x, y);
    }
    fprintf(fp, "\"/>\n");
    for (int k = 0; k < 4; ++k) {
        int x = 110 + k * 180;
        int y1 = 360 - (int)(stats->tradeoff_pol1[k].primary_val * 0.9);
        int y2 = 360 - (int)(stats->tradeoff_pol2[k].secondary_val * 420.0);
        if (y1 < 70) y1 = 70;
        if (y2 < 70) y2 = 70;
        fprintf(fp, "<circle cx=\"%d\" cy=\"%d\" r=\"5\" fill=\"#38bdf8\"/>\n", x, y1);
        fprintf(fp, "<circle cx=\"%d\" cy=\"%d\" r=\"5\" fill=\"#fbbf24\"/>\n", x, y2);
        fprintf(fp, "<text x=\"%d\" y=\"400\" fill=\"#cbd5e1\" font-size=\"10\">Step %d</text>\n", x - 14, k);
    }
    fprintf(fp, "</svg>\n");
    fclose(fp);
    return 1;
}

static int write_fig_schedules_caps(const char *path, const cr_stats_report_t *stats) {
    FILE *fp = fopen(path, "wb");
    if (!fp) return 0;
    write_summary_svg_header(fp, "Cursus S07: Relay Schedule Regimes (SCH_0..SCH_8) & Capacity Levels", "#064e3b");
    fprintf(fp, "<polyline fill=\"none\" stroke=\"#a7f3d0\" stroke-width=\"2.5\" points=\"");
    for (int s = 0; s < CR_NUM_SCH; ++s) {
        int x = 90 + s * 78;
        int y = 380 - (int)(stats->sch_ontime[s] * 3.1);
        if (y < 64) y = 64;
        fprintf(fp, "%d,%d ", x, y);
    }
    fprintf(fp, "\"/>\n");
    for (int s = 0; s < CR_NUM_SCH; ++s) {
        int x = 90 + s * 78;
        int y = 380 - (int)(stats->sch_ontime[s] * 3.1);
        if (y < 64) y = 64;
        fprintf(fp, "<circle cx=\"%d\" cy=\"%d\" r=\"5\" fill=\"#34d399\"/>\n", x, y);
        fprintf(fp, "<text x=\"%d\" y=\"400\" fill=\"#d1fae5\" font-size=\"10\">SCH_%d</text>\n", x - 16, s);
    }
    fprintf(fp, "</svg>\n");
    fclose(fp);
    return 1;
}

static int write_fig_interaction(const char *path, const cr_stats_report_t *stats) {
    FILE *fp = fopen(path, "wb");
    if (!fp) return 0;
    write_summary_svg_header(fp, "Cursus S07: POL_8 = POL_1 + POL_3 Non-Additivity Interaction Check", "#1f2937");
    double vals[4] = {
        stats->pol_summary[1].diff_vs_ctrl,
        stats->pol_summary[3].diff_vs_ctrl,
        stats->pol8_inter.add_expected_ontime,
        stats->pol8_inter.pol8_observed_ontime
    };
    static const char *LBL[4] = {"POL_1-Ctrl", "POL_3-Ctrl", "Additive Exp", "POL_8 Obs"};
    static const char *COL[4] = {"#38bdf8", "#f87171", "#fbbf24", "#a78bfa"};
    int base_y = 220;
    fprintf(fp, "<line x1=\"64\" y1=\"%d\" x2=\"760\" y2=\"%d\" stroke=\"#9ca3af\" stroke-dasharray=\"3,3\"/>\n", base_y, base_y);
    for (int k = 0; k < 4; ++k) {
        int h = (int)(vals[k] * 10.0);
        int x = 120 + k * 155;
        int y = (h >= 0) ? (base_y - h) : base_y;
        int hh = (h >= 0) ? h : -h;
        if (hh < 4) hh = 4;
        fprintf(fp, "<rect x=\"%d\" y=\"%d\" width=\"72\" height=\"%d\" fill=\"%s\"/>\n", x, y, hh, COL[k]);
        fprintf(fp, "<text x=\"%d\" y=\"400\" fill=\"#e5e7eb\" font-size=\"11\">%s</text>\n", x - 4, LBL[k]);
        fprintf(fp, "<text x=\"%d\" y=\"%d\" fill=\"#f9fafb\" font-size=\"10\">%+.2f%%</text>\n", x + 8, y - 6, vals[k]);
    }
    fprintf(fp, "</svg>\n");
    fclose(fp);
    return 1;
}

int cr_write_summary_figures(const char *fig_dir,
                             const cr_stats_report_t *stats,
                             const double eco_ontime[CR_NUM_ECOSYSTEMS]) {
    char p[512];
    int ok = 1;
    snprintf(p, sizeof(p), "%s/day016a_policies_crn.svg", fig_dir);
    ok &= write_fig_policies(p, stats);
    snprintf(p, sizeof(p), "%s/day016a_disturbances.svg", fig_dir);
    ok &= write_fig_disturbances(p, stats);
    snprintf(p, sizeof(p), "%s/day016a_ecosystems_30.svg", fig_dir);
    ok &= write_fig_ecosystems(p, eco_ontime);
    snprintf(p, sizeof(p), "%s/day016a_tradeoffs.svg", fig_dir);
    ok &= write_fig_tradeoffs(p, stats);
    snprintf(p, sizeof(p), "%s/day016a_schedules.svg", fig_dir);
    ok &= write_fig_schedules_caps(p, stats);
    snprintf(p, sizeof(p), "%s/day016a_pol8_interaction.svg", fig_dir);
    ok &= write_fig_interaction(p, stats);
    return ok;
}
