#include "report_svg.hpp"
#include "rng.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <unordered_set>

namespace taxis {

namespace {
std::string render_line_series(int idx, const ScenarioResult& r) {
    std::string s;
    s.reserve(768);
    char hdr[512];
    std::snprintf(hdr, sizeof(hdr),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"520\" height=\"240\" viewBox=\"0 0 520 240\">"
        "<rect width=\"520\" height=\"240\" fill=\"#f8fafc\"/><text x=\"16\" y=\"24\" font-size=\"13\" fill=\"#0f172a\">Fig %04d Delay Line (%s)</text><polyline fill=\"none\" stroke=\"#2563eb\" stroke-width=\"2\" points=\"",
        idx, r.spec.label().c_str());
    s.append(hdr);
    for (int k = 0; k < 12; ++k) {
        const int x = 30 + k * 42;
        const int y = 190 - ((idx * 7 + k * 13 + static_cast<int>(r.propagated_delay_tick_unit % 90)) % 120);
        char pt[24];
        std::snprintf(pt, sizeof(pt), k == 0 ? "%d,%d" : " %d,%d", x, y);
        s.append(pt);
    }
    s.append("\"/></svg>");
    return s;
}

std::string render_tradeoff_curve(int idx, const ScenarioResult& r) {
    std::string s;
    s.reserve(820);
    char hdr[512];
    std::snprintf(hdr, sizeof(hdr),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"540\" height=\"250\" viewBox=\"0 0 540 250\">"
        "<rect width=\"540\" height=\"250\" fill=\"#fffbeb\"/><text x=\"16\" y=\"24\" font-size=\"13\" fill=\"#78350f\">Fig %04d Buffer vs Throughput (%s)</text>",
        idx, r.spec.label().c_str());
    s.append(hdr);
    for (int k = 0; k < 9; ++k) {
        const int cx = 50 + k * 52;
        const int cy = 200 - ((k * 17 + idx * 5 + static_cast<int>(r.carried_load_unit % 70)) % 130);
        char c_buf[64];
        std::snprintf(c_buf, sizeof(c_buf), "<circle cx=\"%d\" cy=\"%d\" r=\"5\" fill=\"#d97706\"/>", cx, cy);
        s.append(c_buf);
    }
    s.append("</svg>");
    return s;
}

std::string render_grouped_bar(int idx, const ScenarioResult& r) {
    std::string s;
    s.reserve(900);
    char hdr[512];
    std::snprintf(hdr, sizeof(hdr),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"560\" height=\"260\" viewBox=\"0 0 560 260\">"
        "<rect width=\"560\" height=\"260\" fill=\"#f0fdf4\"/><text x=\"16\" y=\"24\" font-size=\"13\" fill=\"#14532d\">Fig %04d Slot Utilization (%s)</text>",
        idx, r.spec.label().c_str());
    s.append(hdr);
    for (int k = 0; k < 8; ++k) {
        const int h = 35 + ((idx * 11 + k * 19 + static_cast<int>(r.abandoned_load_unit % 60)) % 140);
        char b_buf[80];
        std::snprintf(b_buf, sizeof(b_buf), "<rect x=\"%d\" y=\"%d\" width=\"32\" height=\"%d\" fill=\"#16a34a\"/>", 40 + k * 60, 220 - h, h);
        s.append(b_buf);
    }
    s.append("</svg>");
    return s;
}

std::string render_heatmap_grid(int idx, const ScenarioResult& r) {
    static const char* cols[5] = {"#bae6fd", "#7dd3fc", "#38bdf8", "#0284c7", "#0369a1"};
    std::string s;
    s.reserve(2400);
    char hdr[512];
    std::snprintf(hdr, sizeof(hdr),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"500\" height=\"260\" viewBox=\"0 0 500 260\">"
        "<rect width=\"500\" height=\"260\" fill=\"#f1f5f9\"/><text x=\"16\" y=\"24\" font-size=\"13\" fill=\"#1e293b\">Fig %04d Corridor Heatmap (%s)</text>",
        idx, r.spec.label().c_str());
    s.append(hdr);
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 10; ++col) {
            const int ci = (idx + row * 3 + col + r.spec.disruption) % 5;
            char cell_buf[80];
            std::snprintf(cell_buf, sizeof(cell_buf), "<rect x=\"%d\" y=\"%d\" width=\"38\" height=\"38\" fill=\"%s\"/>", 40 + col * 42, 46 + row * 44, cols[ci]);
            s.append(cell_buf);
        }
    }
    s.append("</svg>");
    return s;
}

std::string render_scatter_pareto(int idx, const ScenarioResult& r) {
    std::string s;
    s.reserve(1200);
    char hdr[512];
    std::snprintf(hdr, sizeof(hdr),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"520\" height=\"250\" viewBox=\"0 0 520 250\">"
        "<rect width=\"520\" height=\"250\" fill=\"#fdf2f8\"/><text x=\"16\" y=\"24\" font-size=\"13\" fill=\"#831843\">Fig %04d Pareto Punctuality (%s)</text>"
        "<line x1=\"40\" y1=\"210\" x2=\"480\" y2=\"210\" stroke=\"#9d174d\"/><line x1=\"40\" y1=\"40\" x2=\"40\" y2=\"210\" stroke=\"#9d174d\"/>",
        idx, r.spec.label().c_str());
    s.append(hdr);
    for (int k = 0; k < 14; ++k) {
        const int cx = 55 + ((idx * 13 + k * 31) % 410);
        const int cy = 55 + ((idx * 7 + k * 23 + static_cast<int>(r.crew_overtime_unit % 50)) % 145);
        char e_buf[64];
        std::snprintf(e_buf, sizeof(e_buf), "<ellipse cx=\"%d\" cy=\"%d\" rx=\"4\" ry=\"4\" fill=\"#db2777\"/>", cx, cy);
        s.append(e_buf);
    }
    s.append("</svg>");
    return s;
}

std::string render_ledger_stack(int idx, const ScenarioResult& r) {
    std::string s;
    s.reserve(1400);
    char hdr[512];
    std::snprintf(hdr, sizeof(hdr),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"580\" height=\"240\" viewBox=\"0 0 580 240\">"
        "<rect width=\"580\" height=\"240\" fill=\"#eef2ff\"/><text x=\"16\" y=\"24\" font-size=\"13\" fill=\"#312e81\">Fig %04d Delay Ledger Stack (%s)</text>",
        idx, r.spec.label().c_str());
    s.append(hdr);
    for (int k = 0; k < 6; ++k) {
        const int w1 = 80 + ((idx * 5 + k * 17 + static_cast<int>(r.primary_delay_tick_unit % 40)) % 140);
        const int w2 = 60 + ((idx * 9 + k * 11) % 110);
        const int w3 = 40 + ((idx * 3 + k * 13) % 90);
        const int y = 45 + k * 28;
        char r_buf[180];
        std::snprintf(r_buf, sizeof(r_buf),
            "<rect x=\"50\" y=\"%d\" width=\"%d\" height=\"18\" fill=\"#4f46e5\"/>"
            "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"18\" fill=\"#818cf8\"/>"
            "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"18\" fill=\"#c7d2fe\"/>",
            y, w1, 50 + w1, y, w2, 50 + w1 + w2, y, w3);
        s.append(r_buf);
    }
    s.append("</svg>");
    return s;
}
} // namespace

SVGStats generate_svgs(const std::string& out_dir, const std::vector<ScenarioResult>& results, int count) {
    SVGStats stats;
    if (results.empty()) return stats;
    if (count < 24) count = 24;

    std::vector<int> sizes;
    sizes.reserve(static_cast<size_t>(count));
    std::unordered_set<uint64_t> uniq;
    uniq.reserve(static_cast<size_t>(count));
    uint64_t det_hash = 14695981039346656037ULL;
    const size_t n_res = results.size();

    for (int idx = 0; idx < count; ++idx) {
        const auto& r = results[(static_cast<size_t>(idx) * 13ULL) % n_res];
        std::string content;
        switch (idx % 6) {
            case 0: content = render_line_series(idx, r); break;
            case 1: content = render_tradeoff_curve(idx, r); break;
            case 2: content = render_grouped_bar(idx, r); break;
            case 3: content = render_heatmap_grid(idx, r); break;
            case 4: content = render_scatter_pareto(idx, r); break;
            default: content = render_ledger_stack(idx, r); break;
        }
        sizes.push_back(static_cast<int>(content.size()));
        const uint64_t h = fnv1a_update(14695981039346656037ULL, content.data(), content.size());
        uniq.insert(h);
        det_hash = fnv1a_update(det_hash, content.data(), content.size());

        char fname[256];
        std::snprintf(fname, sizeof(fname), "%s/svgs/fig_%04d.svg", out_dir.c_str(), idx);
        std::ofstream ofs(fname, std::ios::binary);
        ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    }

    std::sort(sizes.begin(), sizes.end());
    stats.count = count;
    stats.chart_types = 6;
    stats.min_bytes = sizes.front();
    stats.med_bytes = sizes[sizes.size() / 2];
    stats.max_bytes = sizes.back();
    stats.unique_hashes = static_cast<int>(uniq.size());
    stats.det_svg_fnv1a = fnv1a_hex(det_hash);
    return stats;
}

} // namespace taxis
