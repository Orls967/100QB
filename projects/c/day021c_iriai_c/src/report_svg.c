#include "report_svg.h"
#include "rng.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int cmp_int(const void* a, const void* b) {
    int x = *(const int*)a, y = *(const int*)b;
    return (x > y) - (x < y);
}

static int cmp_u64(const void* a, const void* b) {
    uint64_t x = *(const uint64_t*)a, y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

static size_t render_svg(int idx, const IriaiScenarioResult* r, char* buf, size_t cap) {
    int kind = idx % IRIAI_CHART_TYPES;
    size_t pos = 0;
    if (kind == 0) {
        int bars = 4 + (idx % 4);
        int64_t vals[6] = {
            r->harvested_wood_unit % 9000, r->poached_lost_wood_unit % 4000,
            r->supplied_fuel_unit % 5000, r->deferred_fuel_unit % 2500,
            r->no_show_idle_slot_unit % 1800, r->offseason_idle_slot_unit % 2200
        };
        pos += (size_t)snprintf(buf + pos, cap - pos,
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"320\" height=\"180\" viewBox=\"0 0 320 180\">"
            "<title>Iriai Bar #%d sc_%05d</title><rect x=\"0\" y=\"0\" width=\"320\" height=\"180\" fill=\"#f7fafc\"/>"
            "<text x=\"12\" y=\"18\" font-size=\"11\" fill=\"#1a202c\">Forest Bar #%d sc_%05d pol=%d</text>",
            idx, r->spec.id, idx, r->spec.id, (int)r->spec.policy);
        for (int b = 0; b < bars; ++b) {
            int h = 16 + (int)(vals[b % 6] % 110);
            pos += (size_t)snprintf(buf + pos, cap - pos, "<rect x=\"%d\" y=\"%d\" width=\"24\" height=\"%d\" fill=\"#276749\"/>",
                                    20 + b * 38, 160 - h, h);
        }
        pos += (size_t)snprintf(buf + pos, cap - pos, "</svg>");
    } else if (kind == 1) {
        int pts = 6 + (idx % 5);
        pos += (size_t)snprintf(buf + pos, cap - pos,
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"340\" height=\"170\" viewBox=\"0 0 340 170\">"
            "<title>Iriai Trajectory #%d</title><line x1=\"16\" y1=\"150\" x2=\"320\" y2=\"150\" stroke=\"#718096\"/>"
            "<polyline fill=\"none\" stroke=\"#9c4221\" stroke-width=\"2\" points=\"", idx);
        for (int p = 0; p < pts; ++p) {
            int x = 20 + p * 42;
            int y = 35 + (((int)r->poached_lost_wood_unit + idx * 7 + p * 31) % 110);
            pos += (size_t)snprintf(buf + pos, cap - pos, "%s%d,%d", p > 0 ? " " : "", x, y);
        }
        pos += (size_t)snprintf(buf + pos, cap - pos, "\"/>");
        for (int p = 0; p < pts; ++p) {
            int x = 20 + p * 42;
            int y = 35 + (((int)r->poached_lost_wood_unit + idx * 7 + p * 31) % 110);
            pos += (size_t)snprintf(buf + pos, cap - pos, "<circle cx=\"%d\" cy=\"%d\" r=\"3\" fill=\"#9c4221\"/>", x, y);
        }
        pos += (size_t)snprintf(buf + pos, cap - pos, "<text x=\"16\" y=\"18\" font-size=\"10\" fill=\"#2d3748\">Line #%d sc_%05d</text></svg>",
                                idx, r->spec.id);
    } else if (kind == 2) {
        int n = 8 + (idx % 6);
        pos += (size_t)snprintf(buf + pos, cap - pos,
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"320\" height=\"175\" viewBox=\"0 0 320 175\">"
            "<title>Iriai Scatter #%d</title><rect x=\"14\" y=\"22\" width=\"290\" height=\"140\" fill=\"none\" stroke=\"#cbd5e0\"/>", idx);
        for (int k = 0; k < n; ++k) {
            int cx = 24 + ((idx * 19 + k * 37 + (int)r->harvested_wood_unit) % 270);
            int cy = 28 + ((idx * 13 + k * 43 + (int)r->poached_lost_wood_unit) % 125);
            pos += (size_t)snprintf(buf + pos, cap - pos, "<circle cx=\"%d\" cy=\"%d\" r=\"%d\" fill=\"#2c7a7b\" opacity=\"0.8\"/>", cx, cy, 2 + (k % 3));
        }
        pos += (size_t)snprintf(buf + pos, cap - pos, "<text x=\"16\" y=\"15\" font-size=\"10\" fill=\"#1a202c\">Scatter #%d sc_%05d</text></svg>", idx, r->spec.id);
    } else if (kind == 3) {
        int rows = 3 + (idx % 2), cols = 5 + (idx % 3);
        const char* pal[5] = {"#fefcbf", "#f6e05e", "#d69e2e", "#975a16", "#5f370e"};
        pos += (size_t)snprintf(buf + pos, cap - pos,
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"300\" height=\"150\" viewBox=\"0 0 300 150\">"
            "<title>Iriai Heatmap #%d</title>", idx);
        for (int rr = 0; rr < rows; ++rr) {
            for (int cc = 0; cc < cols; ++cc) {
                int ci = (idx + rr * 3 + cc * 5 + (int)r->spec.policy) % 5;
                pos += (size_t)snprintf(buf + pos, cap - pos, "<rect x=\"%d\" y=\"%d\" width=\"32\" height=\"22\" fill=\"%s\"/>", 20 + cc * 34, 30 + rr * 24, pal[ci]);
            }
        }
        pos += (size_t)snprintf(buf + pos, cap - pos, "<text x=\"20\" y=\"18\" font-size=\"10\" fill=\"#222\">Heatmap #%d sc_%05d</text></svg>", idx, r->spec.id);
    } else if (kind == 4) {
        int axes = 5 + (idx % 2);
        double cx = 120.0, cy = 95.0, rmax = 60.0;
        pos += (size_t)snprintf(buf + pos, cap - pos,
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"240\" height=\"180\" viewBox=\"0 0 240 180\">"
            "<title>Iriai Radar #%d</title>", idx);
        for (int a = 0; a < axes; ++a) {
            double ang = 2.0 * 3.14159265358979323846 * (double)a / (double)axes;
            pos += (size_t)snprintf(buf + pos, cap - pos, "<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"#a0aec0\"/>",
                                    cx, cy, cx + rmax * cos(ang), cy + rmax * sin(ang));
        }
        pos += (size_t)snprintf(buf + pos, cap - pos, "<polygon points=\"");
        for (int a = 0; a < axes; ++a) {
            double ang = 2.0 * 3.14159265358979323846 * (double)a / (double)axes;
            double frac = 0.35 + 0.55 * (double)((idx + a * 11 + (int)r->supplied_fuel_unit) % 100) / 100.0;
            pos += (size_t)snprintf(buf + pos, cap - pos, "%s%.1f,%.1f", a > 0 ? " " : "", cx + rmax * frac * cos(ang), cy + rmax * frac * sin(ang));
        }
        pos += (size_t)snprintf(buf + pos, cap - pos, "\" fill=\"#38a169\" fill-opacity=\"0.35\" stroke=\"#22543d\"/>"
                                "<text x=\"10\" y=\"16\" font-size=\"10\" fill=\"#222\">Radar #%d sc_%05d</text></svg>", idx, r->spec.id);
    } else {
        int n = 5 + (idx % 4);
        pos += (size_t)snprintf(buf + pos, cap - pos,
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"320\" height=\"165\" viewBox=\"0 0 320 165\">"
            "<title>Iriai Fan #%d</title><path d=\"M20,75 ", idx);
        for (int k = 0; k < n; ++k) {
            int x = 20 + k * 40;
            int ym = 75 + ((idx * 5 + k * 17 + (int)r->poached_lost_wood_unit) % 40);
            int sp = 12 + ((idx + k * 3) % 18);
            pos += (size_t)snprintf(buf + pos, cap - pos, "L%d,%d ", x, ym - sp);
        }
        for (int k = n - 1; k >= 0; --k) {
            int x = 20 + k * 40;
            int ym = 75 + ((idx * 5 + k * 17 + (int)r->poached_lost_wood_unit) % 40);
            int sp = 12 + ((idx + k * 3) % 18);
            pos += (size_t)snprintf(buf + pos, cap - pos, "L%d,%d ", x, ym + sp);
        }
        pos += (size_t)snprintf(buf + pos, cap - pos, "Z\" fill=\"#c6f6d5\" stroke=\"none\"/><polyline fill=\"none\" stroke=\"#276749\" stroke-width=\"2\" points=\"");
        for (int k = 0; k < n; ++k) {
            int x = 20 + k * 40;
            int ym = 75 + ((idx * 5 + k * 17 + (int)r->poached_lost_wood_unit) % 40);
            pos += (size_t)snprintf(buf + pos, cap - pos, "%s%d,%d", k > 0 ? " " : "", x, ym);
        }
        pos += (size_t)snprintf(buf + pos, cap - pos, "\"/><text x=\"16\" y=\"16\" font-size=\"10\" fill=\"#222\">Fan #%d sc_%05d</text></svg>", idx, r->spec.id);
    }
    return pos;
}

IriaiSVGSummary iriai_generate_all_svgs(const char* dir, const IriaiScenarioResult* results, int n_res) {
    int* sizes = (int*)calloc(IRIAI_TARGET_SVGS, sizeof(int));
    uint64_t* hashes = (uint64_t*)calloc(IRIAI_TARGET_SVGS, sizeof(uint64_t));
    IriaiFNV1a agg;
    iriai_fnv_init(&agg);

    char buf[4096];
    char path[512];
    for (int i = 0; i < IRIAI_TARGET_SVGS; ++i) {
        const IriaiScenarioResult* r = &results[(i * 13) % n_res];
        size_t len = render_svg(i, r, buf, sizeof(buf));
        sizes[i] = (int)len;
        hashes[i] = iriai_fnv_hash_bytes(buf, len);
        iriai_fnv_bytes(&agg, buf, len);
        snprintf(path, sizeof(path), "%s/fig_%04d_t%d.svg", dir, i, i % IRIAI_CHART_TYPES);
        FILE* fp = fopen(path, "wb");
        if (fp) { fwrite(buf, 1, len, fp); fclose(fp); }
    }

    qsort(sizes, IRIAI_TARGET_SVGS, sizeof(int), cmp_int);
    qsort(hashes, IRIAI_TARGET_SVGS, sizeof(uint64_t), cmp_u64);
    int uniq = 0;
    for (int i = 0; i < IRIAI_TARGET_SVGS; ++i) {
        if (i == 0 || hashes[i] != hashes[i - 1]) uniq++;
    }

    IriaiSVGSummary sum;
    sum.count = IRIAI_TARGET_SVGS;
    sum.chart_types = IRIAI_CHART_TYPES;
    sum.min_bytes = sizes[0];
    sum.med_bytes = sizes[IRIAI_TARGET_SVGS / 2];
    sum.max_bytes = sizes[IRIAI_TARGET_SVGS - 1];
    sum.unique_hashes = uniq;
    iriai_fnv_hex(&agg, sum.det_svg_fnv1a);

    free(sizes);
    free(hashes);
    return sum;
}
