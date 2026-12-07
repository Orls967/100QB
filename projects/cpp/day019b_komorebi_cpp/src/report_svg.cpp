#include "report_svg.hpp"
#include "chargers.hpp"
#include "rng.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <unordered_set>

namespace komorebi {

static std::string RenderSvg(size_t idx, const ScenarioResult& r) {
    const size_t chart_type = idx % kSvgChartTypes;
    const auto& ecos = GetEcosystems();
    const auto& eco = ecos[idx % kNumEcosystems];
    const size_t w = 420 + (idx % 7) * 10;
    const size_t h = 240 + (idx % 5) * 12;

    char buf[2048];
    if (chart_type == 0) {
        const size_t b1 = static_cast<size_t>((r.charged_vehicle_unit % 130) + 20);
        const size_t b2 = static_cast<size_t>((r.delivered_energy_unit % 125) + 18);
        const size_t b3 = static_cast<size_t>((r.curtailed_energy_unit % 95) + 14);
        const size_t b4 = static_cast<size_t>((r.balked_vehicle_unit % 85) + 12);
        std::snprintf(
            buf, sizeof(buf),
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%zu\" height=\"%zu\" viewBox=\"0 0 %zu %zu\">"
            "<rect width=\"100%%\" height=\"100%%\" fill=\"#f8fafc\"/>"
            "<text x=\"16\" y=\"24\" font-size=\"13\" fill=\"#0f172a\">Komorebi Bar #%zu %s (%s)</text>"
            "<rect x=\"30\" y=\"%zu\" width=\"52\" height=\"%zu\" fill=\"#0284c7\"/>"
            "<rect x=\"105\" y=\"%zu\" width=\"52\" height=\"%zu\" fill=\"#16a34a\"/>"
            "<rect x=\"180\" y=\"%zu\" width=\"52\" height=\"%zu\" fill=\"#ea580c\"/>"
            "<rect x=\"255\" y=\"%zu\" width=\"52\" height=\"%zu\" fill=\"#dc2626\"/>"
            "</svg>\n",
            w, h, w, h, idx, r.code.c_str(), eco.name,
            h - 30 - b1, b1, h - 30 - b2, b2, h - 30 - b3, b3, h - 30 - b4, b4);
        return std::string(buf);
    }
    if (chart_type == 1) {
        const size_t p1 = 180 - std::min<size_t>(130, static_cast<size_t>(r.queue_wait_tick * 5.0));
        const size_t p2 = 180 - std::min<size_t>(130, static_cast<size_t>(r.flexible_wait_tick * 5.0));
        const size_t p3 = 180 - std::min<size_t>(130, static_cast<size_t>(r.highway_wait_tick * 5.0));
        const size_t p4 = 180 - std::min<size_t>(130, static_cast<size_t>(r.fleet_wait_tick * 5.0));
        std::snprintf(
            buf, sizeof(buf),
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%zu\" height=\"%zu\" viewBox=\"0 0 %zu %zu\">"
            "<rect width=\"100%%\" height=\"100%%\" fill=\"#ffffff\"/>"
            "<line x1=\"30\" y1=\"190\" x2=\"380\" y2=\"190\" stroke=\"#94a3b8\" stroke-width=\"1.5\"/>"
            "<polyline fill=\"none\" stroke=\"#2563eb\" stroke-width=\"2.5\" points=\"40,%zu 140,%zu 240,%zu 340,%zu\"/>"
            "<text x=\"16\" y=\"24\" font-size=\"12\" fill=\"#1e293b\">Queue Curve #%zu %s pol=%u</text>"
            "</svg>\n",
            w, h, w, h, p1, p2, p3, p4, idx, r.code.c_str(), static_cast<unsigned>(r.policy));
        return std::string(buf);
    }
    if (chart_type == 2) {
        const size_t cx1 = 55 + (static_cast<size_t>(r.peak_load_unit) % 240);
        const size_t cy1 = 50 + (static_cast<size_t>(r.flexible_wait_tick * 8.0) % 130);
        const size_t cx2 = 70 + (static_cast<size_t>(r.no_show_idle_charger_hour_unit) % 220);
        const size_t cy2 = 60 + (static_cast<size_t>(r.offpeak_idle_charger_hour_unit) % 120);
        std::snprintf(
            buf, sizeof(buf),
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%zu\" height=\"%zu\" viewBox=\"0 0 %zu %zu\">"
            "<rect width=\"100%%\" height=\"100%%\" fill=\"#f1f5f9\"/>"
            "<circle cx=\"%zu\" cy=\"%zu\" r=\"7\" fill=\"#7c3aed\"/>"
            "<circle cx=\"%zu\" cy=\"%zu\" r=\"9\" fill=\"#0d9488\" fill-opacity=\"0.75\"/>"
            "<text x=\"16\" y=\"24\" font-size=\"12\" fill=\"#0f172a\">Load vs Idle #%zu %s %s</text>"
            "</svg>\n",
            w, h, w, h, cx1, cy1, cx2, cy2, idx, r.code.c_str(), r.disruption);
        return std::string(buf);
    }
    if (chart_type == 3) {
        std::string cells;
        for (size_t row = 0; row < 3; ++row) {
            for (size_t col = 0; col < 3; ++col) {
                const size_t shade = 45 + (((idx + row * 19 + col * 29 + r.policy * 11) * 17) % 175);
                char cbuf[128];
                std::snprintf(cbuf, sizeof(cbuf), "<rect x=\"%zu\" y=\"%zu\" width=\"54\" height=\"40\" fill=\"rgb(%zu,135,205)\"/>",
                              40 + col * 62, 45 + row * 48, shade);
                cells += cbuf;
            }
        }
        std::snprintf(
            buf, sizeof(buf),
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%zu\" height=\"%zu\" viewBox=\"0 0 %zu %zu\">"
            "<rect width=\"100%%\" height=\"100%%\" fill=\"#fafafa\"/>"
            "<text x=\"16\" y=\"24\" font-size=\"12\" fill=\"#111827\">Feeder Grid #%zu %s</text>%s</svg>\n",
            w, h, w, h, idx, eco.name, cells.c_str());
        return std::string(buf);
    }
    if (chart_type == 4) {
        const size_t rad = 34 + (idx % 18);
        const size_t dash = 75 + (static_cast<size_t>(r.charging_access_gap_ratio * 140.0) % 130);
        std::snprintf(
            buf, sizeof(buf),
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%zu\" height=\"%zu\" viewBox=\"0 0 %zu %zu\">"
            "<rect width=\"100%%\" height=\"100%%\" fill=\"#fffbeb\"/>"
            "<circle cx=\"180\" cy=\"125\" r=\"%zu\" fill=\"none\" stroke=\"#e5e7eb\" stroke-width=\"12\"/>"
            "<circle cx=\"180\" cy=\"125\" r=\"%zu\" fill=\"none\" stroke=\"#059669\" stroke-width=\"12\" stroke-dasharray=\"%zu 300\"/>"
            "<text x=\"16\" y=\"24\" font-size=\"12\" fill=\"#1f2937\">Access Gauge #%zu %s</text>"
            "</svg>\n",
            w, h, w, h, rad, rad, dash, idx, r.code.c_str());
        return std::string(buf);
    }
    const size_t xm = 155 + (idx % 75);
    const size_t yt = 58 + (static_cast<size_t>(r.delivered_energy_unit) % 45);
    const size_t yb = 140 + (static_cast<size_t>(r.charged_vehicle_unit) % 45);
    std::snprintf(
        buf, sizeof(buf),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%zu\" height=\"%zu\" viewBox=\"0 0 %zu %zu\">"
        "<rect width=\"100%%\" height=\"100%%\" fill=\"#f0fdf4\"/>"
        "<path d=\"M 40 110 C %zu %zu, %zu %zu, 360 110\" fill=\"none\" stroke=\"#15803d\" stroke-width=\"3\"/>"
        "<text x=\"16\" y=\"24\" font-size=\"12\" fill=\"#14532d\">Energy Flow #%zu %s %s</text>"
        "</svg>\n",
        w, h, w, h, xm, yt, xm, yb, idx, r.code.c_str(), r.rule);
    return std::string(buf);
}

bool GenerateSvgs(const std::string& out_dir, const std::vector<ScenarioResult>& results, size_t count, SvgStats& stats_out) {
    const std::string svg_dir = out_dir + "/svgs";
    std::filesystem::create_directories(svg_dir);

    std::vector<size_t> sizes;
    sizes.reserve(count);
    std::unordered_set<uint64_t> hashes;
    hashes.reserve(count);
    uint64_t agg_hash = 0xcbf29ce484222325ULL;

    const size_t step = std::max<size_t>(1, results.size() / std::max<size_t>(1, count));
    for (size_t idx = 0; idx < count; ++idx) {
        const auto& r = results[(idx * step) % results.size()];
        const std::string svg = RenderSvg(idx, r);
        const uint64_t h = Fnv1a64(svg.data(), svg.size());
        hashes.insert(h);
        agg_hash ^= h;
        agg_hash *= 0x0100000001b3ULL;
        sizes.push_back(svg.size());

        char fbuf[64];
        std::snprintf(fbuf, sizeof(fbuf), "/komorebi_%04zu.svg", idx);
        std::ofstream f(svg_dir + fbuf, std::ios::binary);
        if (!f) {
            return false;
        }
        f.write(svg.data(), static_cast<std::streamsize>(svg.size()));
    }

    std::sort(sizes.begin(), sizes.end());
    stats_out.svg_count = count;
    stats_out.chart_types = kSvgChartTypes;
    stats_out.min_bytes = sizes.empty() ? 0 : sizes.front();
    stats_out.median_bytes = sizes.empty() ? 0 : sizes[sizes.size() / 2];
    stats_out.max_bytes = sizes.empty() ? 0 : sizes.back();
    stats_out.unique_hashes = hashes.size();

    char hbuf[32];
    std::snprintf(hbuf, sizeof(hbuf), "%016llx", static_cast<unsigned long long>(agg_hash));
    stats_out.det_svg_fnv1a = hbuf;
    return true;
}

}  // namespace komorebi
