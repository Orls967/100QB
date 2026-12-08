#include "report_svg.hpp"
#include "rng.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>

namespace annona::report_svg {

namespace {
void render_bar(std::string& out, int idx, const model::ScenarioResult& r) {
    char buf[256];
    std::snprintf(buf, sizeof(buf),
                  "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"320\" height=\"180\" viewBox=\"0 0 320 180\"><title>Annona Bar #%d</title><rect x=\"0\" y=\"0\" width=\"320\" height=\"180\" fill=\"#fafafa\"/>",
                  idx);
    out += buf;
    int bars = 4 + (idx % 5);
    for (int b = 0; b < bars; ++b) {
        int h = 20 + ((r.fulfilled_order_unit + idx * 7 + b * 19) % 110);
        int x = 20 + b * 28;
        int y = 150 - h;
        std::snprintf(buf, sizeof(buf), "<rect x=\"%d\" y=\"%d\" width=\"20\" height=\"%d\" fill=\"#2c5f8a\"/>", x, y, h);
        out += buf;
    }
    std::snprintf(buf, sizeof(buf), "<text x=\"12\" y=\"20\" font-size=\"11\" fill=\"#111\">SC_%05d Fulfilled=%d POL_%d</text></svg>",
                  r.scenario_id, r.fulfilled_order_unit, static_cast<int>(r.policy));
    out += buf;
}

void render_line(std::string& out, int idx, const model::ScenarioResult& r) {
    char buf[256];
    std::snprintf(buf, sizeof(buf),
                  "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"340\" height=\"180\" viewBox=\"0 0 340 180\"><title>Annona Timeline #%d</title><polyline fill=\"none\" stroke=\"#1f7a5c\" stroke-width=\"2\" points=\"",
                  idx);
    out += buf;
    int pts = 6 + (idx % 7);
    for (int p = 0; p < pts; ++p) {
        int x = 20 + p * 38;
        int y = 140 - ((r.distributed_stock_unit + idx * 11 + p * 23) % 100);
        if (p > 0) out += ' ';
        std::snprintf(buf, sizeof(buf), "%d,%d", x, y);
        out += buf;
    }
    out += "\"/>";
    for (int p = 0; p < pts; ++p) {
        int x = 20 + p * 38;
        int y = 140 - ((r.distributed_stock_unit + idx * 11 + p * 23) % 100);
        std::snprintf(buf, sizeof(buf), "<circle cx=\"%d\" cy=\"%d\" r=\"3\" fill=\"#1f7a5c\"/>", x, y);
        out += buf;
    }
    std::snprintf(buf, sizeof(buf), "<text x=\"14\" y=\"18\" font-size=\"10\" fill=\"#222\">Timeline #%d Dist=%d</text></svg>",
                  idx, r.distributed_stock_unit);
    out += buf;
}

void render_scatter(std::string& out, int idx, const model::ScenarioResult& r) {
    char buf[256];
    std::snprintf(buf, sizeof(buf),
                  "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"320\" height=\"190\" viewBox=\"0 0 320 190\"><title>Annona Tradeoff #%d</title><line x1=\"25\" y1=\"160\" x2=\"300\" y2=\"160\" stroke=\"#444\"/><line x1=\"25\" y1=\"20\" x2=\"25\" y2=\"160\" stroke=\"#444\"/>",
                  idx);
    out += buf;
    int n = 5 + (idx % 8);
    for (int k = 0; k < n; ++k) {
        int cx = 35 + ((idx * 13 + k * 31 + r.lapsed_order_unit) % 250);
        int cy = 30 + ((idx * 17 + k * 29 + r.spoiled_stock_unit) % 120);
        std::snprintf(buf, sizeof(buf), "<circle cx=\"%d\" cy=\"%d\" r=\"4\" fill=\"#c0392b\" opacity=\"0.8\"/>", cx, cy);
        out += buf;
    }
    std::snprintf(buf, sizeof(buf), "<text x=\"30\" y=\"18\" font-size=\"10\" fill=\"#111\">Tradeoff #%d Lapse=%d</text></svg>",
                  idx, r.lapsed_order_unit);
    out += buf;
}

void render_heatmap(std::string& out, int idx, const model::ScenarioResult& r) {
    char buf[256];
    std::snprintf(buf, sizeof(buf),
                  "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"300\" height=\"200\" viewBox=\"0 0 300 200\"><title>Annona Heatmap #%d</title>",
                  idx);
    out += buf;
    int cols = 5 + (idx % 4);
    int rows = 3 + (idx % 3);
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            int v = (idx + row * 17 + col * 29 + r.no_show_idle_storage_unit) % 200;
            std::snprintf(buf, sizeof(buf), "<rect x=\"%d\" y=\"%d\" width=\"22\" height=\"22\" fill=\"rgb(%d,130,165)\"/>",
                          20 + col * 25, 30 + row * 25, 40 + v);
            out += buf;
        }
    }
    std::snprintf(buf, sizeof(buf), "<text x=\"20\" y=\"20\" font-size=\"10\" fill=\"#111\">StoreGrid #%d SC_%05d</text></svg>",
                  idx, r.scenario_id);
    out += buf;
}

void render_area(std::string& out, int idx, const model::ScenarioResult& r) {
    char buf[256];
    std::snprintf(buf, sizeof(buf),
                  "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"330\" height=\"180\" viewBox=\"0 0 330 180\"><title>Annona Area #%d</title><polygon fill=\"#d6eaf8\" stroke=\"#2980b9\" points=\"20,155 ",
                  idx);
    out += buf;
    int pts = 5 + (idx % 6);
    for (int p = 0; p < pts; ++p) {
        int x = 20 + p * 45;
        int y = 145 - ((r.offseason_idle_storage_unit + idx * 9 + p * 31) % 105);
        std::snprintf(buf, sizeof(buf), "%d,%d ", x, y);
        out += buf;
    }
    std::snprintf(buf, sizeof(buf), "%d,155\"/><path d=\"M 20 155 L %d 155\" stroke=\"#2980b9\"/></svg>",
                  20 + (pts - 1) * 45, 20 + (pts - 1) * 45);
    out += buf;
}

void render_radar(std::string& out, int idx, const model::ScenarioResult& r) {
    char buf[256];
    std::snprintf(buf, sizeof(buf),
                  "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"240\" height=\"220\" viewBox=\"0 0 240 220\"><title>Annona Radar #%d</title><polygon fill=\"#f9e79f\" stroke=\"#d4ac0d\" points=\"",
                  idx);
    out += buf;
    int spokes = 5 + (idx % 4);
    int cx = 120, cy = 110;
    for (int s = 0; s < spokes; ++s) {
        int rad = 25 + ((idx * 7 + s * 19 + r.spoiled_stock_unit) % 55);
        int dx = ((s * 37) % 11 - 5) * rad / 6;
        int dy = ((s * 53) % 11 - 5) * rad / 6;
        if (s > 0) out += ' ';
        std::snprintf(buf, sizeof(buf), "%d,%d", cx + dx, cy + dy);
        out += buf;
    }
    out += "\"/>";
    for (int s = 0; s < spokes; ++s) {
        int dx = ((s * 37) % 11 - 5) * 12;
        int dy = ((s * 53) % 11 - 5) * 12;
        std::snprintf(buf, sizeof(buf), "<line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" stroke=\"#888\"/>", cx, cy, cx + dx, cy + dy);
        out += buf;
    }
    std::snprintf(buf, sizeof(buf), "<text x=\"12\" y=\"18\" font-size=\"10\" fill=\"#222\">Cluster #%d</text></svg>", idx);
    out += buf;
}
} // namespace

SVGSummary generate_all(const std::string& svg_dir, const std::vector<model::ScenarioResult>& results) {
    std::filesystem::create_directories(svg_dir);
    std::vector<int> sizes;
    sizes.reserve(kTargetSVGCount);
    std::set<uint64_t> seen_hashes;
    rng::FNV1a agg_hash;

    std::string content;
    content.reserve(2048);
    char fname[64];

    for (int idx = 0; idx < kTargetSVGCount; ++idx) {
        content.clear();
        const auto& r = results[(idx * 13) % static_cast<int>(results.size())];
        switch (idx % 6) {
        case 0: render_bar(content, idx, r); break;
        case 1: render_line(content, idx, r); break;
        case 2: render_scatter(content, idx, r); break;
        case 3: render_heatmap(content, idx, r); break;
        case 4: render_area(content, idx, r); break;
        default: render_radar(content, idx, r); break;
        }
        uint64_t h = rng::hash_bytes(content.data(), content.size());
        seen_hashes.insert(h);
        agg_hash.write_bytes(content.data(), content.size());
        sizes.push_back(static_cast<int>(content.size()));

        std::snprintf(fname, sizeof(fname), "/fig_%05d.svg", idx);
        std::ofstream out(svg_dir + fname, std::ios::binary);
        out.write(content.data(), static_cast<std::streamsize>(content.size()));
    }

    std::sort(sizes.begin(), sizes.end());
    SVGSummary s;
    s.count = static_cast<int>(sizes.size());
    s.chart_types = 6;
    s.min_bytes = sizes.front();
    s.med_bytes = sizes[sizes.size() / 2];
    s.max_bytes = sizes.back();
    s.unique_hashes = static_cast<int>(seen_hashes.size());
    s.det_svg_fnv1a = agg_hash.hex();
    return s;
}

} // namespace annona::report_svg
