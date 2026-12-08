#define _POSIX_C_SOURCE 200809L
#include "report_svg.h"
#include "rng.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int cmp_int(const void *a, const void *b) {
    int x = *(const int *)a;
    int y = *(const int *)b;
    return (x > y) - (x < y);
}

static int cmp_u64(const void *a, const void *b) {
    uint64_t x = *(const uint64_t *)a;
    uint64_t y = *(const uint64_t *)b;
    return (x > y) - (x < y);
}

static int render_svg(char *buf, size_t cap, int idx, const cl_scenario_result_t *r) {
    int pos = 0;
    int kind = idx % 6;
    if (kind == 0) {
        pos += snprintf(buf + pos, cap - (size_t)pos,
                        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"320\" height=\"180\" viewBox=\"0 0 320 180\"><title>Cloaca Bar #%d</title><rect x=\"0\" y=\"0\" width=\"320\" height=\"180\" fill=\"#fafafa\"/>", idx);
        int bars = 4 + (idx % 5);
        for (int b = 0; b < bars; ++b) {
            int h = 20 + ((r->treated_waste_unit + idx * 7 + b * 19) % 110);
            pos += snprintf(buf + pos, cap - (size_t)pos, "<rect x=\"%d\" y=\"%d\" width=\"20\" height=\"%d\" fill=\"#2a6f97\"/>", 20 + b * 28, 150 - h, h);
        }
        pos += snprintf(buf + pos, cap - (size_t)pos, "<text x=\"12\" y=\"20\" font-size=\"11\" fill=\"#111\">SC_%05d Treated=%d POL_%d</text></svg>", r->scenario_id, r->treated_waste_unit, (int)r->policy);
    } else if (kind == 1) {
        pos += snprintf(buf + pos, cap - (size_t)pos, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"340\" height=\"180\" viewBox=\"0 0 340 180\"><title>Cloaca Line #%d</title><polyline fill=\"none\" stroke=\"#1f7a5c\" stroke-width=\"2\" points=\"", idx);
        int pts = 6 + (idx % 7);
        for (int p = 0; p < pts; ++p) {
            int y = 140 - ((r->dispensed_water_unit + idx * 11 + p * 23) % 100);
            pos += snprintf(buf + pos, cap - (size_t)pos, "%s%d,%d", p > 0 ? " " : "", 20 + p * 38, y);
        }
        pos += snprintf(buf + pos, cap - (size_t)pos, "\"/>");
        for (int p = 0; p < pts; ++p) {
            int y = 140 - ((r->dispensed_water_unit + idx * 11 + p * 23) % 100);
            pos += snprintf(buf + pos, cap - (size_t)pos, "<circle cx=\"%d\" cy=\"%d\" r=\"3\" fill=\"#1f7a5c\"/>", 20 + p * 38, y);
        }
        pos += snprintf(buf + pos, cap - (size_t)pos, "<text x=\"14\" y=\"18\" font-size=\"10\" fill=\"#222\">Timeline #%d Water=%d</text></svg>", idx, r->dispensed_water_unit);
    } else if (kind == 2) {
        pos += snprintf(buf + pos, cap - (size_t)pos, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"320\" height=\"190\" viewBox=\"0 0 320 190\"><title>Cloaca Scatter #%d</title><line x1=\"25\" y1=\"160\" x2=\"300\" y2=\"160\" stroke=\"#444\"/><line x1=\"25\" y1=\"20\" x2=\"25\" y2=\"160\" stroke=\"#444\"/>", idx);
        int n = 5 + (idx % 8);
        for (int k = 0; k < n; ++k) {
            int cx = 35 + ((idx * 13 + k * 31 + r->overflow_waste_unit) % 250);
            int cy = 30 + ((idx * 17 + k * 29 + r->contaminated_lost_water_unit) % 120);
            pos += snprintf(buf + pos, cap - (size_t)pos, "<circle cx=\"%d\" cy=\"%d\" r=\"4\" fill=\"#c0392b\" opacity=\"0.8\"/>", cx, cy);
        }
        pos += snprintf(buf + pos, cap - (size_t)pos, "<text x=\"30\" y=\"18\" font-size=\"10\" fill=\"#111\">Tradeoff #%d Ov=%d</text></svg>", idx, r->overflow_waste_unit);
    } else if (kind == 3) {
        pos += snprintf(buf + pos, cap - (size_t)pos, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"300\" height=\"200\" viewBox=\"0 0 300 200\"><title>Cloaca Heatmap #%d</title>", idx);
        int cols = 5 + (idx % 4), rows = 3 + (idx % 3);
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < cols; ++col) {
                int v = (idx + row * 17 + col * 29 + r->no_show_idle_slot_unit) % 200;
                pos += snprintf(buf + pos, cap - (size_t)pos, "<rect x=\"%d\" y=\"%d\" width=\"22\" height=\"22\" fill=\"rgb(%d,135,160)\"/>", 20 + col * 25, 30 + row * 25, 40 + v);
            }
        }
        pos += snprintf(buf + pos, cap - (size_t)pos, "<text x=\"20\" y=\"20\" font-size=\"10\" fill=\"#111\">AlleyGrid #%d SC_%05d</text></svg>", idx, r->scenario_id);
    } else if (kind == 4) {
        pos += snprintf(buf + pos, cap - (size_t)pos, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"330\" height=\"180\" viewBox=\"0 0 330 180\"><title>Cloaca Area #%d</title><polygon fill=\"#d6eaf8\" stroke=\"#2980b9\" points=\"20,155 ", idx);
        int pts = 5 + (idx % 6);
        for (int p = 0; p < pts; ++p) {
            int y = 145 - ((r->dryseason_idle_slot_unit + idx * 9 + p * 31) % 105);
            pos += snprintf(buf + pos, cap - (size_t)pos, "%d,%d ", 20 + p * 45, y);
        }
        pos += snprintf(buf + pos, cap - (size_t)pos, "%d,155\"/><path d=\"M 20 155 L %d 155\" stroke=\"#2980b9\"/></svg>", 20 + (pts - 1) * 45, 20 + (pts - 1) * 45);
    } else {
        pos += snprintf(buf + pos, cap - (size_t)pos, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"240\" height=\"220\" viewBox=\"0 0 240 220\"><title>Cloaca Radar #%d</title><polygon fill=\"#f9e79f\" stroke=\"#d4ac0d\" points=\"", idx);
        int spokes = 5 + (idx % 4), cx = 120, cy = 110;
        for (int s = 0; s < spokes; ++s) {
            int rad = 25 + ((idx * 7 + s * 19 + r->contaminated_lost_water_unit) % 55);
            int dx = ((s * 37) % 11 - 5) * rad / 6;
            int dy = ((s * 53) % 11 - 5) * rad / 6;
            pos += snprintf(buf + pos, cap - (size_t)pos, "%s%d,%d", s > 0 ? " " : "", cx + dx, cy + dy);
        }
        pos += snprintf(buf + pos, cap - (size_t)pos, "\"/>");
        for (int s = 0; s < spokes; ++s) {
            int dx = ((s * 37) % 11 - 5) * 12;
            int dy = ((s * 53) % 11 - 5) * 12;
            pos += snprintf(buf + pos, cap - (size_t)pos, "<line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" stroke=\"#888\"/>", cx, cy, cx + dx, cy + dy);
        }
        pos += snprintf(buf + pos, cap - (size_t)pos, "<text x=\"12\" y=\"18\" font-size=\"10\" fill=\"#222\">Cluster #%d</text></svg>", idx);
    }
    return pos;
}

cl_svg_summary_t cl_generate_all_svgs(const char *svg_dir, const cl_scenario_result_t *results, int count) {
    mkdir(svg_dir, 0755);
    int *sizes = (int *)calloc(CL_TARGET_SVG_COUNT, sizeof(int));
    uint64_t *hashes = (uint64_t *)calloc(CL_TARGET_SVG_COUNT, sizeof(uint64_t));
    cl_fnv1a_t agg;
    cl_fnv1a_init(&agg);

    char *svg_buf = (char *)malloc(8192);
    char fname[512];
    for (int idx = 0; idx < CL_TARGET_SVG_COUNT; ++idx) {
        const cl_scenario_result_t *r = &results[(idx * 13) % count];
        int len = render_svg(svg_buf, 8192, idx, r);
        sizes[idx] = len;
        hashes[idx] = cl_hash_bytes(svg_buf, (size_t)len);
        cl_fnv1a_write_bytes(&agg, svg_buf, (size_t)len);
        snprintf(fname, sizeof(fname), "%s/fig_%05d.svg", svg_dir, idx);
        FILE *fp = fopen(fname, "wb");
        if (fp) {
            fwrite(svg_buf, 1, (size_t)len, fp);
            fclose(fp);
        }
    }
    free(svg_buf);

    qsort(sizes, CL_TARGET_SVG_COUNT, sizeof(int), cmp_int);
    qsort(hashes, CL_TARGET_SVG_COUNT, sizeof(uint64_t), cmp_u64);
    int uniq = 1;
    for (int i = 1; i < CL_TARGET_SVG_COUNT; ++i) {
        if (hashes[i] != hashes[i - 1]) ++uniq;
    }

    cl_svg_summary_t s;
    s.count = CL_TARGET_SVG_COUNT;
    s.chart_types = 6;
    s.min_bytes = sizes[0];
    s.med_bytes = sizes[CL_TARGET_SVG_COUNT / 2];
    s.max_bytes = sizes[CL_TARGET_SVG_COUNT - 1];
    s.unique_hashes = uniq;
    cl_fnv1a_hex(&agg, s.det_svg_fnv1a);

    free(sizes);
    free(hashes);
    return s;
}
