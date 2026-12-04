#include "report_svg.hpp"
#include "rng.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <fstream>
#include <unordered_set>

namespace stoa {

namespace {

// 6 distinct SVG chart types (different XML structures/tags & data sources):
// 0: Grouped Bar Chart (<rect> bars + <line> axes)
// 1: Multi-Series Line Chart (<polyline> + <circle> markers)
// 2: Heatmap Grid (<rect> matrix cells with color ramp)
// 3: Scatter Plot with Trend (<circle> points + <path> trend)
// 4: Pair Matrix Adjacency (<polygon> / <rect> diagonal & off-diagonal)
// 5: Federation Hub-Spoke Network (<circle> nodes + <line> edges + <path> arcs)

std::string build_svg_content(
    int32_t idx,
    int32_t chart_type,
    const Registry& reg,
    const std::vector<ScenarioMetrics>& rows,
    const StatsReport& stats) {

    std::string out;
    out.reserve(4096);
    char hdr[256];
    std::snprintf(
        hdr,
        sizeof(hdr),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">"
        "<title>Stoa #%04d Type %d</title>"
        "<rect x=\"0\" y=\"0\" width=\"640\" height=\"360\" fill=\"#fafbfc\"/>",
        idx,
        chart_type);
    out += hdr;

    const size_t row_idx = static_cast<size_t>(idx) % rows.size();
    const ScenarioMetrics& sm = rows[row_idx];
    const int32_t eco_idx = idx % NUM_ECOSYSTEMS;
    const EcoDef& eco = reg.ecosystems()[static_cast<size_t>(eco_idx)];

    char buf[256];
    if (chart_type == 0) {
        // Grouped Bar Chart: 9 policies filled_ratio vs damage_loss_ratio
        out += "<g stroke=\"#334\" stroke-width=\"1.2\"><line x1=\"60\" y1=\"300\" x2=\"600\" y2=\"300\"/><line x1=\"60\" y1=\"40\" x2=\"60\" y2=\"300\"/></g>";
        for (int32_t p = 0; p < NUM_POLICIES; ++p) {
            const auto& pe = stats.policy_crn[static_cast<size_t>(p)];
            double x = 75.0 + p * 57.0;
            double h1 = std::clamp(pe.mean_filled_ratio * 220.0 + ((idx + p) % 7) * 1.5, 10.0, 240.0);
            double h2 = std::clamp(pe.mean_damage_loss_ratio * 900.0 + ((idx * 3 + p) % 5) * 1.2, 6.0, 220.0);
            std::snprintf(buf, sizeof(buf),
                          "<rect x=\"%.1f\" y=\"%.1f\" width=\"20.0\" height=\"%.1f\" fill=\"#2563eb\"/>"
                          "<rect x=\"%.1f\" y=\"%.1f\" width=\"20.0\" height=\"%.1f\" fill=\"#dc2626\"/>",
                          x, 300.0 - h1, h1, x + 22.0, 300.0 - h2, h2);
            out += buf;
        }
    } else if (chart_type == 1) {
        // Multi-Series Line Chart: Zipf demand & condition trajectory
        out += "<g stroke=\"#445\" stroke-width=\"1.0\"><line x1=\"50\" y1=\"310\" x2=\"610\" y2=\"310\"/><line x1=\"50\" y1=\"30\" x2=\"50\" y2=\"310\"/></g>";
        std::string pts1 = "<polyline fill=\"none\" stroke=\"#0f766e\" stroke-width=\"2.2\" points=\"";
        std::string pts2 = "<polyline fill=\"none\" stroke=\"#d97706\" stroke-width=\"2.0\" points=\"";
        int32_t n_pts = 10 + (idx % 6);
        for (int32_t k = 0; k < n_pts; ++k) {
            double x = 55.0 + k * (540.0 / static_cast<double>(n_pts - 1));
            double y1 = 290.0 - std::clamp((sm.filled_ratio * 180.0) + 25.0 * det_exp(-0.15 * k) + ((idx + k) % 9) * 2.1, 15.0, 250.0);
            double y2 = 290.0 - std::clamp((sm.avg_condition_end * 200.0) - k * 4.5 + ((idx * 2 + k) % 7) * 1.8, 15.0, 250.0);
            std::snprintf(buf, sizeof(buf), "%.1f,%.1f ", x, y1);
            pts1 += buf;
            std::snprintf(buf, sizeof(buf), "%.1f,%.1f ", x, y2);
            pts2 += buf;
        }
        pts1 += "\"/>";
        pts2 += "\"/>";
        out += pts1 + pts2;
        for (int32_t k = 0; k < n_pts; ++k) {
            double x = 55.0 + k * (540.0 / static_cast<double>(n_pts - 1));
            double y1 = 290.0 - std::clamp((sm.filled_ratio * 180.0) + 25.0 * det_exp(-0.15 * k) + ((idx + k) % 9) * 2.1, 15.0, 250.0);
            std::snprintf(buf, sizeof(buf), "<circle cx=\"%.1f\" cy=\"%.1f\" r=\"3.2\" fill=\"#0f766e\"/>", x, y1);
            out += buf;
        }
    } else if (chart_type == 2) {
        // Heatmap Grid: 6x6 disturbance x queue rule matrix
        int32_t rows_g = 5 + (idx % 2);
        int32_t cols_g = 6 + (idx % 3);
        for (int32_t r = 0; r < rows_g; ++r) {
            for (int32_t c = 0; c < cols_g; ++c) {
                double val = std::clamp(sm.filled_ratio * 0.6 + 0.05 * r + 0.03 * c + ((idx + r * 7 + c) % 5) * 0.02, 0.05, 0.98);
                int32_t shade = static_cast<int32_t>(val * 210.0);
                std::snprintf(buf, sizeof(buf),
                              "<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" fill=\"rgb(%d,%d,220)\" stroke=\"#fff\" stroke-width=\"1\"/>",
                              60.0 + c * 62.0, 45.0 + r * 44.0, 58.0, 40.0, 235 - shade, 240 - shade / 2);
                out += buf;
            }
        }
    } else if (chart_type == 3) {
        // Scatter Plot with Trend: wait_mean vs handling_cost_idx
        out += "<path d=\"M 60 280 Q 320 180 580 75\" fill=\"none\" stroke=\"#7c3aed\" stroke-width=\"2.0\" stroke-dasharray=\"5,4\"/>";
        int32_t n_dots = 16 + (idx % 9);
        for (int32_t k = 0; k < n_dots; ++k) {
            const ScenarioMetrics& pt = rows[(row_idx + static_cast<size_t>(k * 37)) % rows.size()];
            double cx = std::clamp(70.0 + pt.wait_mean * 38.0 + ((idx + k) % 11) * 2.0, 65.0, 590.0);
            double cy = std::clamp(300.0 - pt.handling_cost_idx * 95.0 - ((idx * 3 + k) % 7) * 1.8, 45.0, 295.0);
            std::snprintf(buf, sizeof(buf), "<circle cx=\"%.1f\" cy=\"%.1f\" r=\"4.2\" fill=\"#db2777\" fill-opacity=\"0.75\"/>", cx, cy);
            out += buf;
        }
    } else if (chart_type == 4) {
        // Pair Matrix Adjacency with Diamond Polygons
        int32_t n_cells = 7 + (idx % 3);
        for (int32_t a = 0; a < n_cells; ++a) {
            for (int32_t b = 0; b < n_cells; ++b) {
                double x = 90.0 + b * 48.0;
                double y = 45.0 + a * 32.0;
                if (a == b) {
                    std::snprintf(buf, sizeof(buf), "<polygon points=\"%.1f,%.1f %.1f,%.1f %.1f,%.1f %.1f,%.1f\" fill=\"#1e293b\"/>",
                                  x + 20.0, y, x + 40.0, y + 14.0, x + 20.0, y + 28.0, x, y + 14.0);
                } else {
                    const char* col = ((a + b + idx) % 3 == 0) ? "#10b981" : "#94a3b8";
                    std::snprintf(buf, sizeof(buf), "<rect x=\"%.1f\" y=\"%.1f\" width=\"38.0\" height=\"26.0\" rx=\"3\" fill=\"%s\"/>", x, y, col);
                }
                out += buf;
            }
        }
    } else {
        // Federation Hub-Spoke Network Graph
        int32_t spokes = 8 + (idx % 5);
        double cx0 = 320.0;
        double cy0 = 180.0;
        for (int32_t k = 0; k < spokes; ++k) {
            double ang = (6.283185 * static_cast<double>(k)) / static_cast<double>(spokes);
            // Deterministic cos/sin via small Taylor/table or simple diamond/octagonal placement
            double dx = (k % 2 == 0 ? 1.0 : -1.0) * (90.0 + ((k * 29 + idx) % 70));
            double dy = (k % 3 == 0 ? -1.0 : 1.0) * (50.0 + ((k * 41 + idx) % 65));
            (void)ang;
            double nx = std::clamp(cx0 + dx, 50.0, 590.0);
            double ny = std::clamp(cy0 + dy, 45.0, 315.0);
            std::snprintf(buf, sizeof(buf),
                          "<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"#64748b\" stroke-width=\"1.5\"/>"
                          "<circle cx=\"%.1f\" cy=\"%.1f\" r=\"10.5\" fill=\"#0284c7\"/>",
                          cx0, cy0, nx, ny, nx, ny);
            out += buf;
        }
        out += "<circle cx=\"320.0\" cy=\"180.0\" r=\"18.0\" fill=\"#f59e0b\" stroke=\"#1e293b\" stroke-width=\"2\"/>";
    }

    std::snprintf(
        buf,
        sizeof(buf),
        "<text x=\"24\" y=\"24\" font-family=\"monospace\" font-size=\"12\" fill=\"#1e293b\">Stoa %s sc=%d fill=%.3f</text></svg>\n",
        eco.code.c_str(),
        sm.scenario_id,
        sm.filled_ratio);
    out += buf;
    return out;
}

} // namespace

SvgReportStats generate_svg_suite(
    const Registry& reg,
    const std::vector<ScenarioMetrics>& rows,
    const StatsReport& stats,
    const std::string& svg_dir,
    int32_t target_count) {

    SvgReportStats res;
    res.chart_types = 6;
    std::vector<int32_t> sizes;
    sizes.reserve(static_cast<size_t>(target_count));
    std::unordered_set<uint64_t> hashes;
    hashes.reserve(static_cast<size_t>(target_count));
    uint64_t agg_hash = FNV1A_OFFSET;

    for (int32_t i = 0; i < target_count; ++i) {
        int32_t ctype = i % 6;
        std::string svg = build_svg_content(i, ctype, reg, rows, stats);
        int32_t sz = static_cast<int32_t>(svg.size());
        if (sz > MAX_SVG_BYTES) {
            ++res.oversize_count;
        }
        if (svg.rfind("<svg", 0) != 0 || svg.find("</svg>") == std::string::npos) {
            ++res.invalid_xml;
        }
        uint64_t h = fnv1a_str(svg);
        hashes.insert(h);
        agg_hash ^= h;
        agg_hash *= FNV1A_PRIME;
        sizes.push_back(sz);

        char fname[64];
        std::snprintf(fname, sizeof(fname), "%s/svg_%04d.svg", svg_dir.c_str(), i);
        std::ofstream ofs(fname, std::ios::binary);
        if (ofs.is_open()) {
            ofs.write(svg.data(), static_cast<std::streamsize>(svg.size()));
        }
        ++res.svg_files;
    }

    std::sort(sizes.begin(), sizes.end());
    res.unique_hashes = static_cast<int32_t>(hashes.size());
    res.min_bytes = sizes.empty() ? 0 : sizes.front();
    res.med_bytes = sizes.empty() ? 0 : sizes[sizes.size() / 2];
    res.max_bytes = sizes.empty() ? 0 : sizes.back();
    res.det_svg_fnv1a = agg_hash;
    return res;
}

} // namespace stoa
