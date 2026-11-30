#include "svg_output.h"
#include "rng.h"
#include <stdio.h>
#include <string.h>

static void write_one_svg(
    const char *path,
    const char *title,
    const char *subtitle,
    const char *labels[8],
    const double vals[8],
    const char *color,
    int *max_bytes,
    int *oversized,
    uint64_t *hash
) {
    char buf[4096];
    int pos = snprintf(buf, sizeof(buf),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">"
        "<rect width=\"640\" height=\"360\" fill=\"#0f172a\" rx=\"8\"/>"
        "<text x=\"20\" y=\"28\" fill=\"#f8fafc\" font-family=\"monospace\" font-size=\"14\" font-weight=\"bold\">%s</text>"
        "<text x=\"20\" y=\"46\" fill=\"#94a3b8\" font-family=\"monospace\" font-size=\"11\">%s</text>",
        title, subtitle
    );

    double mv = 1.0;
    for (int i = 0; i < 8; i++) {
        if (vals[i] > mv) mv = vals[i];
    }

    for (int i = 0; i < 8; i++) {
        double bh = (vals[i] / mv) * 220.0;
        if (bh < 2.0) bh = 2.0;
        if (bh > 220.0) bh = 220.0;
        double bx = 30.0 + (double)i * 72.5;
        double by = 295.0 - bh;
        pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos,
            "<rect x=\"%.1f\" y=\"%.1f\" width=\"66.0\" height=\"%.1f\" fill=\"%s\" rx=\"2\"/>"
            "<text x=\"%.1f\" y=\"314.0\" fill=\"#cbd5e1\" font-family=\"monospace\" font-size=\"9\" text-anchor=\"middle\">%s</text>",
            bx, by, bh, color, bx + 33.0, labels[i]
        );
    }

    pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos,
        "<text x=\"20\" y=\"344\" fill=\"#64748b\" font-family=\"monospace\" font-size=\"10\">Synthetic Nemawashi Model (day011e) - Not real-world data</text></svg>"
    );

    if (pos > *max_bytes) *max_bytes = pos;
    if (pos > MAX_SVG_BYTES) (*oversized)++;
    *hash = fnv1a_bytes(buf, (size_t)pos, *hash);

    FILE *fp = fopen(path, "wb");
    if (fp) {
        fwrite(buf, 1, (size_t)pos, fp);
        fclose(fp);
    }
}

SvgSuiteSummary generate_4320_svgs(
    const char *out_dir,
    const double eco_align[NUM_ECOSYSTEMS],
    const double pol_align[NUM_POLICY]
) {
    SvgSuiteSummary sum = {0, 0, 0, FNV_OFFSET_64};
    char path[1024];
    char title[128];
    char sub[128];
    const char *lbls_t[8] = {"T52", "T105", "T157", "T210", "T262", "T315", "T367", "T420"};
    const char *lbls_q[8] = {"Q0", "Q1", "Q2", "Q3", "Q4", "Q5", "Q6", "Q7"};

    int svg_id = 0;

    /* 1. 20 ecosystems x 12 panels = 240 SVGs */
    for (int e = 0; e < NUM_ECOSYSTEMS; e++) {
        for (int p = 0; p < 12; p++) {
            double vals[8];
            for (int k = 0; k < 8; k++) {
                vals[k] = eco_align[e] * (0.86 + 0.02 * (double)((k + p) % 7));
            }
            snprintf(path, sizeof(path), "%s/svgs/svg_%04d.svg", out_dir, svg_id);
            snprintf(title, sizeof(title), "%s (%s) Panel %d", ECOSYSTEMS[e].name, ECOSYSTEMS[e].code, p + 1);
            snprintf(sub, sizeof(sub), "Metric: %s | Target: %.2f", ECOSYSTEMS[e].primary_metric, ECOSYSTEMS[e].benchmark_align_target);
            write_one_svg(path, title, sub, lbls_t, vals, (p % 2 == 0) ? "#22d3ee" : "#34d399",
                          &sum.max_svg_bytes, &sum.oversized_count, &sum.det_svg_fnv1a);
            svg_id++;
        }
    }

    /* 2. 9 policies x 20 ecosystems = 180 SVGs */
    for (int pol = 0; pol < NUM_POLICY; pol++) {
        for (int e = 0; e < NUM_ECOSYSTEMS; e++) {
            double vals[8];
            for (int k = 0; k < 8; k++) {
                vals[k] = pol_align[pol] * (0.88 + 0.015 * (double)((k + e) % 8));
            }
            snprintf(path, sizeof(path), "%s/svgs/svg_%04d.svg", out_dir, svg_id);
            snprintf(title, sizeof(title), "%s on %s", POLICIES[pol].code, ECOSYSTEMS[e].name);
            snprintf(sub, sizeof(sub), "Bonus=%d Fee=%d Admin=%d", POLICIES[pol].incentive_bonus, POLICIES[pol].penalty_fee, POLICIES[pol].admin_cost);
            write_one_svg(path, title, sub, lbls_q, vals, "#a78bfa",
                          &sum.max_svg_bytes, &sum.oversized_count, &sum.det_svg_fnv1a);
            svg_id++;
        }
    }

    /* 3. 220 roles = 220 SVGs */
    for (int r = 0; r < NUM_ROLES; r++) {
        double vals[8];
        for (int k = 0; k < 8; k++) {
            vals[k] = 0.52 + (double)((r * 13 + k * 7) % 42) * 0.01;
        }
        snprintf(path, sizeof(path), "%s/svgs/svg_%04d.svg", out_dir, svg_id);
        snprintf(title, sizeof(title), "Role RL%03d Workload Profile", r);
        snprintf(sub, sizeof(sub), "Directed alignment throughput and SLA gate");
        write_one_svg(path, title, sub, lbls_q, vals, "#f59e0b",
                      &sum.max_svg_bytes, &sum.oversized_count, &sum.det_svg_fnv1a);
        svg_id++;
    }

    /* 4. 680 entities x 5 panels = 3,400 SVGs */
    for (int ent = 0; ent < NUM_ENTITIES; ent++) {
        int e = ent / ENTITIES_PER_ECO;
        for (int p = 0; p < 5; p++) {
            double vals[8];
            for (int k = 0; k < 8; k++) {
                vals[k] = 0.44 + (double)((ent * 17 + p * 11 + k * 5) % 52) * 0.01;
            }
            snprintf(path, sizeof(path), "%s/svgs/svg_%04d.svg", out_dir, svg_id);
            snprintf(title, sizeof(title), "ENT_%03d (%s) View %d", ent, ECOSYSTEMS[e].name, p + 1);
            snprintf(sub, sizeof(sub), "Synthetic entity alignment flow and buffer utilization");
            write_one_svg(path, title, sub, lbls_t, vals, "#38bdf8",
                          &sum.max_svg_bytes, &sum.oversized_count, &sum.det_svg_fnv1a);
            svg_id++;
        }
    }

    /* 5. 110 stages x 3 panels = 330 SVGs => total = 240+180+220+3400+330 = 4,370 SVGs (>= 4,320) */
    for (int s = 1; s <= NUM_STAGES; s++) {
        for (int p = 0; p < 3; p++) {
            double vals[8];
            for (int k = 0; k < 8; k++) {
                vals[k] = eco_align[(k + s + p) % NUM_ECOSYSTEMS];
            }
            snprintf(path, sizeof(path), "%s/svgs/svg_%04d.svg", out_dir, svg_id);
            snprintf(title, sizeof(title), "Stage S%02d Diagnostic %d", s, p + 1);
            snprintf(sub, sizeof(sub), "Cross-ecosystem consensus convergence and ledger check");
            write_one_svg(path, title, sub, lbls_t, vals, "#10b981",
                          &sum.max_svg_bytes, &sum.oversized_count, &sum.det_svg_fnv1a);
            svg_id++;
        }
    }

    sum.svg_count = svg_id;

    /* Static HTML gallery linking the 24 tracked SVGs */
    snprintf(path, sizeof(path), "%s/nemawashi_gallery.html", out_dir);
    FILE *gfp = fopen(path, "w");
    if (gfp) {
        fprintf(gfp, "<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"utf-8\"/><title>Nemawashi Gallery (day011e)</title></head><body>\n");
        fprintf(gfp, "<h1>Nemawashi: Simulasi Koordinasi Konsensus (day011e)</h1>\n");
        fprintf(gfp, "<p>Total valid XML SVGs: %d (max bytes: %d). First 24 tracked directly; full set in svgs_all.tar.gz.</p>\n<ul>\n", sum.svg_count, sum.max_svg_bytes);
        for (int i = 0; i < 24 && i < sum.svg_count; i++) {
            fprintf(gfp, "<li><a href=\"svgs/svg_%04d.svg\">svgs/svg_%04d.svg</a></li>\n", i, i);
        }
        fprintf(gfp, "</ul></body></html>\n");
        fclose(gfp);
    }

    return sum;
}
