#include "output.h"
#include "rng.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int cmp_i32(const void *a, const void *b) {
    int32_t x = *(const int32_t *)a;
    int32_t y = *(const int32_t *)b;
    return (x > y) - (x < y);
}

static int cmp_u64(const void *a, const void *b) {
    uint64_t x = *(const uint64_t *)a;
    uint64_t y = *(const uint64_t *)b;
    return (x > y) - (x < y);
}

static int svg_append_axes(char *buf, size_t cap, int off, const char *xlab, const char *ylab, const char *grid_col) {
    off += snprintf(buf + off, cap - (size_t)off,
        "<line x1=\"44\" y1=\"42\" x2=\"44\" y2=\"320\" stroke=\"%s\" stroke-width=\"1.2\"/>"
        "<line x1=\"44\" y1=\"320\" x2=\"610\" y2=\"320\" stroke=\"%s\" stroke-width=\"1.2\"/>",
        grid_col, grid_col);
    for (int g = 1; g <= 4; ++g) {
        int gy = 320 - g * 65;
        off += snprintf(buf + off, cap - (size_t)off,
            "<line x1=\"44\" y1=\"%d\" x2=\"610\" y2=\"%d\" stroke=\"%s\" stroke-opacity=\"0.25\" stroke-dasharray=\"4,4\"/>"
            "<text x=\"8\" y=\"%d\" fill=\"#94a3b8\" font-size=\"9\">%d%%</text>",
            gy, gy, grid_col, gy + 3, g * 25);
    }
    off += snprintf(buf + off, cap - (size_t)off,
        "<text x=\"300\" y=\"348\" fill=\"#94a3b8\" font-size=\"10\">%s</text>"
        "<text x=\"12\" y=\"36\" fill=\"#94a3b8\" font-size=\"9\">%s</text>",
        xlab, ylab);
    return off;
}

static int write_svg_line(char *buf, size_t cap, int32_t idx, const cr_scenario_out_t *results, int32_t n_sc) {
    int off = snprintf(buf, cap,
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">"
        "<rect width=\"640\" height=\"360\" fill=\"#0f172a\"/>"
        "<text x=\"44\" y=\"24\" fill=\"#e2e8f0\" font-size=\"13\">Cursus S07 On-Time Line #%04d</text>", idx);
    off = svg_append_axes(buf, cap, off, "Scenario Slice", "OnTime%", "#475569");
    off += snprintf(buf + off, cap - (size_t)off, "<polyline fill=\"none\" stroke=\"#38bdf8\" stroke-width=\"2.2\" points=\"");
    int pts = 14 + (idx % 7);
    for (int p = 0; p < pts; ++p) {
        int32_t si = (idx * 13 + p * 7) % n_sc;
        int x = 48 + (p * 552) / (pts - 1);
        int y = 315 - (int)(results[si].on_time_delivery_pct * 2.5);
        if (y < 48) y = 48;
        if (y > 318) y = 318;
        off += snprintf(buf + off, cap - (size_t)off, "%d,%d ", x, y);
    }
    off += snprintf(buf + off, cap - (size_t)off, "\"/>");
    for (int p = 0; p < pts; ++p) {
        int32_t si = (idx * 13 + p * 7) % n_sc;
        int x = 48 + (p * 552) / (pts - 1);
        int y = 315 - (int)(results[si].on_time_delivery_pct * 2.5);
        if (y < 48) y = 48;
        if (y > 318) y = 318;
        off += snprintf(buf + off, cap - (size_t)off, "<circle cx=\"%d\" cy=\"%d\" r=\"2.5\" fill=\"#7dd3fc\"/>", x, y);
    }
    off += snprintf(buf + off, cap - (size_t)off, "</svg>\n");
    return off;
}

static int write_svg_bar(char *buf, size_t cap, int32_t idx, const cr_stats_report_t *stats, const cr_scenario_out_t *results, int32_t n_sc) {
    int off = snprintf(buf, cap,
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">"
        "<rect width=\"640\" height=\"360\" fill=\"#111827\"/>"
        "<text x=\"44\" y=\"24\" fill=\"#f8fafc\" font-size=\"13\">Cursus Policy Bars #%04d (sc=%d)</text>",
        idx, results[idx % n_sc].spec.scenario_id);
    off = svg_append_axes(buf, cap, off, "Policy POL_0..POL_8", "OnTime%", "#4b5563");
    static const char *COLS[9] = {"#60a5fa","#34d399","#fbbf24","#f87171","#a78bfa","#2dd4bf","#fb923c","#f472b6","#38bdf8"};
    for (int p = 0; p < CR_NUM_POLICIES; ++p) {
        double v = stats->pol_summary[p].mean_ontime_pct;
        int h = (int)(v * 2.5);
        if (h < 20) h = 20;
        if (h > 260) h = 260;
        int x = 56 + p * 60;
        int y = 320 - h;
        off += snprintf(buf + off, cap - (size_t)off,
            "<rect x=\"%d\" y=\"%d\" width=\"40\" height=\"%d\" fill=\"%s\"/>"
            "<text x=\"%d\" y=\"334\" fill=\"#cbd5e1\" font-size=\"9\">P%d</text>"
            "<text x=\"%d\" y=\"%d\" fill=\"#e2e8f0\" font-size=\"8\">%.1f</text>",
            x, y, h, COLS[p], x + 12, p, x + 6, y - 4, v);
    }
    off += snprintf(buf + off, cap - (size_t)off, "</svg>\n");
    return off;
}

static int write_svg_scatter(char *buf, size_t cap, int32_t idx, const cr_scenario_out_t *results, int32_t n_sc) {
    int off = snprintf(buf, cap,
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">"
        "<rect width=\"640\" height=\"360\" fill=\"#1e1b4b\"/>"
        "<text x=\"44\" y=\"24\" fill=\"#e0e7ff\" font-size=\"13\">Cursus Delivery Hours vs Missed/1k #%04d</text>", idx);
    off = svg_append_axes(buf, cap, off, "Median Delivery (hr)", "Missed/1k", "#6366f1");
    int n_pts = 18 + (idx % 9);
    for (int p = 0; p < n_pts; ++p) {
        int32_t si = (idx * 17 + p * 11) % n_sc;
        int cx = 50 + (int)(results[si].median_delivery_hours * 28.0);
        int cy = 318 - (int)(results[si].missed_handoffs_per_1000 * 0.42);
        if (cx < 48) cx = 48;
        if (cx > 606) cx = 606;
        if (cy < 48) cy = 48;
        if (cy > 318) cy = 318;
        off += snprintf(buf + off, cap - (size_t)off,
            "<circle cx=\"%d\" cy=\"%d\" r=\"4\" fill=\"#f472b6\" fill-opacity=\"0.82\"/>", cx, cy);
    }
    off += snprintf(buf + off, cap - (size_t)off, "</svg>\n");
    return off;
}

static int write_svg_heatmap(char *buf, size_t cap, int32_t idx, const cr_scenario_out_t *results, int32_t n_sc) {
    int off = snprintf(buf, cap,
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">"
        "<rect width=\"640\" height=\"360\" fill=\"#090d16\"/>"
        "<text x=\"44\" y=\"24\" fill=\"#f1f5f9\" font-size=\"13\">Cursus Dis x Pol Heatmap #%04d</text>", idx);
    off = svg_append_axes(buf, cap, off, "Policy Index", "Disruption", "#334155");
    for (int d = 0; d < 5; ++d) {
        for (int p = 0; p < 9; ++p) {
            int32_t si = (idx * 29 + d * 9 + p) % n_sc;
            double v = results[si].on_time_delivery_pct;
            int g = (int)(v * 2.2);
            if (g < 30) g = 30;
            if (g > 235) g = 235;
            int x = 52 + p * 60;
            int y = 52 + d * 52;
            off += snprintf(buf + off, cap - (size_t)off,
                "<rect x=\"%d\" y=\"%d\" width=\"52\" height=\"44\" fill=\"rgb(40,%d,180)\"/>"
                "<text x=\"%d\" y=\"%d\" fill=\"#f8fafc\" font-size=\"8\">%.0f</text>",
                x, y, g, x + 16, y + 25, v);
        }
    }
    off += snprintf(buf + off, cap - (size_t)off, "</svg>\n");
    return off;
}

static int write_svg_area(char *buf, size_t cap, int32_t idx, const cr_scenario_out_t *results, int32_t n_sc) {
    int off = snprintf(buf, cap,
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">"
        "<rect width=\"640\" height=\"360\" fill=\"#064e3b\"/>"
        "<text x=\"44\" y=\"24\" fill=\"#ecfdf5\" font-size=\"13\">Cursus Throughput Area #%04d</text>", idx);
    off = svg_append_axes(buf, cap, off, "Scenario Window", "Throughput", "#34d399");
    off += snprintf(buf + off, cap - (size_t)off, "<polygon fill=\"#10b981\" fill-opacity=\"0.55\" points=\"48,320 ");
    int pts = 12 + (idx % 6);
    for (int p = 0; p < pts; ++p) {
        int32_t si = (idx * 23 + p * 19) % n_sc;
        int x = 48 + (p * 552) / (pts - 1);
        int y = 315 - (int)(results[si].throughput_per_step * 18.0);
        if (y < 48) y = 48;
        if (y > 318) y = 318;
        off += snprintf(buf + off, cap - (size_t)off, "%d,%d ", x, y);
    }
    off += snprintf(buf + off, cap - (size_t)off, "600,320\"/></svg>\n");
    return off;
}

static int write_svg_tradeoff(char *buf, size_t cap, int32_t idx, const cr_stats_report_t *stats, const cr_scenario_out_t *results, int32_t n_sc) {
    int off = snprintf(buf, cap,
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">"
        "<rect width=\"640\" height=\"360\" fill=\"#1f2937\"/>"
        "<text x=\"44\" y=\"24\" fill=\"#fef3c7\" font-size=\"13\">Cursus Trade-off Curve #%04d (dis=%d)</text>",
        idx, results[idx % n_sc].spec.dis);
    off = svg_append_axes(buf, cap, off, "Disturbance D0..D9", "Rate / Missed", "#6b7280");
    for (int d = 0; d < CR_NUM_DIS; ++d) {
        int cx = 64 + d * 55;
        int cy1 = 315 - (int)(stats->dis_ontime[d] * 2.5);
        int cy2 = 315 - (int)(stats->dis_missed[d] * 0.45);
        if (cy1 < 48) cy1 = 48;
        if (cy2 < 48) cy2 = 48;
        if (cy1 > 318) cy1 = 318;
        if (cy2 > 318) cy2 = 318;
        off += snprintf(buf + off, cap - (size_t)off,
            "<circle cx=\"%d\" cy=\"%d\" r=\"5\" fill=\"#fbbf24\"/>"
            "<rect x=\"%d\" y=\"%d\" width=\"8\" height=\"8\" fill=\"#ef4444\"/>"
            "<text x=\"%d\" y=\"334\" fill=\"#d1d5db\" font-size=\"8\">D%d</text>",
            cx, cy1, cx - 4, cy2 - 4, cx - 6, d);
    }
    off += snprintf(buf + off, cap - (size_t)off, "</svg>\n");
    return off;
}

int cr_generate_svgs(const char *out_dir,
                     const cr_scenario_out_t *results,
                     int32_t n_scenarios,
                     const cr_stats_report_t *stats,
                     cr_svg_summary_t *out) {
    int32_t *sizes = (int32_t *)calloc(CR_TARGET_SVGS, sizeof(int32_t));
    uint64_t *hashes = (uint64_t *)calloc(CR_TARGET_SVGS, sizeof(uint64_t));
    if (!sizes || !hashes) {
        free(sizes);
        free(hashes);
        return 0;
    }

    char buf[8192];
    char path[512];
    uint64_t agg_hash = 14695981039346656037ULL;
    int32_t min_b = 999999, max_b = 0;

    for (int32_t i = 0; i < CR_TARGET_SVGS; ++i) {
        int kind = i % 6;
        int len = 0;
        if (kind == 0) len = write_svg_line(buf, sizeof(buf), i, results, n_scenarios);
        else if (kind == 1) len = write_svg_bar(buf, sizeof(buf), i, stats, results, n_scenarios);
        else if (kind == 2) len = write_svg_scatter(buf, sizeof(buf), i, results, n_scenarios);
        else if (kind == 3) len = write_svg_heatmap(buf, sizeof(buf), i, results, n_scenarios);
        else if (kind == 4) len = write_svg_area(buf, sizeof(buf), i, results, n_scenarios);
        else len = write_svg_tradeoff(buf, sizeof(buf), i, stats, results, n_scenarios);

        if (len <= 0 || len > 15360) {
            free(sizes);
            free(hashes);
            return 0;
        }
        snprintf(path, sizeof(path), "%s/svgs/fig_%04d.svg", out_dir, i);
        FILE *fp = fopen(path, "wb");
        if (!fp) {
            free(sizes);
            free(hashes);
            return 0;
        }
        fwrite(buf, 1, (size_t)len, fp);
        fclose(fp);

        sizes[i] = len;
        if (len < min_b) min_b = len;
        if (len > max_b) max_b = len;

        uint64_t h = cr_fnv1a_bytes(buf, (size_t)len, 0ULL);
        hashes[i] = h;
        agg_hash ^= h;
        agg_hash *= 1099511628211ULL;
    }

    qsort(sizes, CR_TARGET_SVGS, sizeof(int32_t), cmp_i32);
    qsort(hashes, CR_TARGET_SVGS, sizeof(uint64_t), cmp_u64);

    int32_t uniq = 1;
    for (int32_t i = 1; i < CR_TARGET_SVGS; ++i) {
        if (hashes[i] != hashes[i - 1]) uniq++;
    }

    out->svg_count = CR_TARGET_SVGS;
    out->chart_types = 6;
    out->unique_hashes = uniq;
    out->min_bytes = min_b;
    out->med_bytes = sizes[CR_TARGET_SVGS / 2];
    out->max_bytes = max_b;
    out->det_svg_fnv1a = agg_hash;

    free(sizes);
    free(hashes);
    return 1;
}
