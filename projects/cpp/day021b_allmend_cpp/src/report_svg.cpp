#include "report_svg.hpp"
#include "rng.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <unordered_set>

namespace allmend {

namespace {

std::string svg_bar(int idx, const ScenarioResult& r) {
    int bars = 4 + (idx % 4);
    int64_t vals[6] = {
        r.grazed_forage_unit % 9000, r.trampled_lost_forage_unit % 4000,
        r.admitted_herd_unit % 5000, r.trespass_herd_unit % 2500,
        r.no_show_idle_slot_unit % 1800, r.winter_idle_slot_unit % 2200
    };
    char buf[256];
    std::snprintf(buf, sizeof(buf),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"320\" height=\"180\" viewBox=\"0 0 320 180\">"
        "<title>Allmend Bar #%d sc_%05d</title><rect x=\"0\" y=\"0\" width=\"320\" height=\"180\" fill=\"#f7fafc\"/>"
        "<text x=\"12\" y=\"18\" font-size=\"11\" fill=\"#1a202c\">Pasture Bar #%d sc_%05d pol=%d</text>",
        idx, r.spec.id, idx, r.spec.id, static_cast<int>(r.spec.policy));
    std::string s(buf);
    for (int b = 0; b < bars; ++b) {
        int h = 16 + static_cast<int>(vals[b % 6] % 110);
        std::snprintf(buf, sizeof(buf), "<rect x=\"%d\" y=\"%d\" width=\"24\" height=\"%d\" fill=\"#2f855a\"/>",
                      20 + b * 38, 160 - h, h);
        s += buf;
    }
    s += "</svg>";
    return s;
}

std::string svg_line(int idx, const ScenarioResult& r) {
    int pts = 6 + (idx % 5);
    std::string poly, circles;
    char buf[128];
    for (int p = 0; p < pts; ++p) {
        int x = 20 + p * 42;
        int y = 35 + ((static_cast<int>(r.trampled_lost_forage_unit) + idx * 7 + p * 31) % 110);
        if (p > 0) poly += " ";
        std::snprintf(buf, sizeof(buf), "%d,%d", x, y);
        poly += buf;
        std::snprintf(buf, sizeof(buf), "<circle cx=\"%d\" cy=\"%d\" r=\"3\" fill=\"#dd6b20\"/>", x, y);
        circles += buf;
    }
    char hdr[256];
    std::snprintf(hdr, sizeof(hdr),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"340\" height=\"170\" viewBox=\"0 0 340 170\">"
        "<title>Allmend Trajectory #%d</title><line x1=\"16\" y1=\"150\" x2=\"320\" y2=\"150\" stroke=\"#718096\"/>"
        "<polyline fill=\"none\" stroke=\"#dd6b20\" stroke-width=\"2\" points=\"", idx);
    std::string s(hdr);
    s += poly + "\"/>" + circles;
    std::snprintf(hdr, sizeof(hdr), "<text x=\"16\" y=\"18\" font-size=\"10\" fill=\"#2d3748\">Line #%d sc_%05d depl=%.3f</text></svg>",
                  idx, r.spec.id, r.forage_depletion_peak_ratio);
    s += hdr;
    return s;
}

std::string svg_scatter(int idx, const ScenarioResult& r) {
    int n = 8 + (idx % 6);
    std::string dots;
    char buf[128];
    for (int k = 0; k < n; ++k) {
        int cx = 24 + ((idx * 19 + k * 37 + static_cast<int>(r.grazed_forage_unit)) % 270);
        int cy = 28 + ((idx * 13 + k * 43 + static_cast<int>(r.trespass_herd_unit)) % 125);
        std::snprintf(buf, sizeof(buf), "<circle cx=\"%d\" cy=\"%d\" r=\"%d\" fill=\"#2b6cb0\" opacity=\"0.8\"/>",
                      cx, cy, 2 + (k % 3));
        dots += buf;
    }
    char hdr[256];
    std::snprintf(hdr, sizeof(hdr),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"320\" height=\"175\" viewBox=\"0 0 320 175\">"
        "<title>Allmend Scatter #%d</title><rect x=\"14\" y=\"22\" width=\"290\" height=\"140\" fill=\"none\" stroke=\"#cbd5e0\"/>",
        idx);
    std::string s(hdr);
    s += dots;
    std::snprintf(hdr, sizeof(hdr), "<text x=\"16\" y=\"15\" font-size=\"10\" fill=\"#1a202c\">Scatter #%d sc_%05d</text></svg>",
                  idx, r.spec.id);
    s += hdr;
    return s;
}

std::string svg_heatmap(int idx, const ScenarioResult& r) {
    int rows = 3 + (idx % 2);
    int cols = 5 + (idx % 3);
    const char* pal[5] = {"#f0fff4", "#9ae6b4", "#48bb78", "#2f855a", "#22543d"};
    std::string tiles;
    char buf[128];
    for (int rr = 0; rr < rows; ++rr) {
        for (int cc = 0; cc < cols; ++cc) {
            int ci = (idx + rr * 3 + cc * 5 + static_cast<int>(r.spec.policy)) % 5;
            std::snprintf(buf, sizeof(buf), "<rect x=\"%d\" y=\"%d\" width=\"32\" height=\"22\" fill=\"%s\"/>",
                          20 + cc * 34, 30 + rr * 24, pal[ci]);
            tiles += buf;
        }
    }
    char hdr[192];
    std::snprintf(hdr, sizeof(hdr),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"300\" height=\"150\" viewBox=\"0 0 300 150\">"
        "<title>Allmend Heatmap #%d</title>", idx);
    std::string s(hdr);
    s += tiles;
    std::snprintf(hdr, sizeof(hdr), "<text x=\"20\" y=\"18\" font-size=\"10\" fill=\"#222\">Heatmap #%d sc_%05d</text></svg>",
                  idx, r.spec.id);
    s += hdr;
    return s;
}

std::string svg_radar(int idx, const ScenarioResult& r) {
    int axes = 5 + (idx % 2);
    double cx = 120.0, cy = 95.0, rmax = 60.0;
    std::string spokes, poly;
    char buf[128];
    for (int a = 0; a < axes; ++a) {
        double ang = 2.0 * 3.14159265358979323846 * static_cast<double>(a) / static_cast<double>(axes);
        std::snprintf(buf, sizeof(buf), "<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"#a0aec0\"/>",
                      cx, cy, cx + rmax * std::cos(ang), cy + rmax * std::sin(ang));
        spokes += buf;
        double frac = 0.35 + 0.55 * static_cast<double>((idx + a * 11 + static_cast<int>(r.admitted_herd_unit)) % 100) / 100.0;
        if (a > 0) poly += " ";
        std::snprintf(buf, sizeof(buf), "%.1f,%.1f", cx + rmax * frac * std::cos(ang), cy + rmax * frac * std::sin(ang));
        poly += buf;
    }
    char hdr[192];
    std::snprintf(hdr, sizeof(hdr),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"240\" height=\"180\" viewBox=\"0 0 240 180\">"
        "<title>Allmend Radar #%d</title>", idx);
    std::string s(hdr);
    s += spokes + "<polygon points=\"" + poly + "\" fill=\"#319795\" fill-opacity=\"0.35\" stroke=\"#234e52\"/>";
    std::snprintf(hdr, sizeof(hdr), "<text x=\"10\" y=\"16\" font-size=\"10\" fill=\"#222\">Radar #%d sc_%05d</text></svg>",
                  idx, r.spec.id);
    s += hdr;
    return s;
}

std::string svg_fan(int idx, const ScenarioResult& r) {
    int n = 5 + (idx % 4);
    std::string up, lo, mid;
    char buf[64];
    for (int k = 0; k < n; ++k) {
        int x = 20 + k * 40;
        int ym = 75 + ((idx * 5 + k * 17 + static_cast<int>(r.trampled_lost_forage_unit)) % 40);
        int sp = 12 + ((idx + k * 3) % 18);
        std::snprintf(buf, sizeof(buf), "L%d,%d ", x, ym - sp);
        up += buf;
        std::snprintf(buf, sizeof(buf), "L%d,%d ", x, ym + sp);
        lo = std::string(buf) + lo;
        if (k > 0) mid += " ";
        std::snprintf(buf, sizeof(buf), "%d,%d", x, ym);
        mid += buf;
    }
    char hdr[192];
    std::snprintf(hdr, sizeof(hdr),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"320\" height=\"165\" viewBox=\"0 0 320 165\">"
        "<title>Allmend Fan #%d</title><path d=\"M20,75 ", idx);
    std::string s(hdr);
    s += up + lo + "Z\" fill=\"#bee3f8\" stroke=\"none\"/><polyline fill=\"none\" stroke=\"#2b6cb0\" stroke-width=\"2\" points=\"" + mid + "\"/>";
    std::snprintf(hdr, sizeof(hdr), "<text x=\"16\" y=\"16\" font-size=\"10\" fill=\"#222\">Fan #%d sc_%05d</text></svg>",
                  idx, r.spec.id);
    s += hdr;
    return s;
}

} // namespace

SVGSummary generate_all_svgs(const std::string& dir, const std::vector<ScenarioResult>& results) {
    std::filesystem::create_directories(dir);
    std::vector<int> sizes;
    sizes.reserve(TARGET_SVG_COUNT);
    std::unordered_set<uint64_t> hashes;
    hashes.reserve(TARGET_SVG_COUNT);
    FNV1a agg;

    size_t n_res = results.size();
    for (int i = 0; i < TARGET_SVG_COUNT; ++i) {
        const auto& r = results[(static_cast<size_t>(i) * 13ULL) % n_res];
        int kind = i % NUM_CHART_TYPES;
        std::string content;
        switch (kind) {
            case 0: content = svg_bar(i, r); break;
            case 1: content = svg_line(i, r); break;
            case 2: content = svg_scatter(i, r); break;
            case 3: content = svg_heatmap(i, r); break;
            case 4: content = svg_radar(i, r); break;
            default: content = svg_fan(i, r); break;
        }
        sizes.push_back(static_cast<int>(content.size()));
        hashes.insert(fnv1a_bytes(content.data(), content.size()));
        agg.write_str(content);

        char fname[32];
        std::snprintf(fname, sizeof(fname), "fig_%04d_t%d.svg", i, kind);
        std::ofstream ofs(std::filesystem::path(dir) / fname, std::ios::binary);
        ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    }

    std::sort(sizes.begin(), sizes.end());
    return {
        static_cast<int>(sizes.size()),
        NUM_CHART_TYPES,
        sizes.front(),
        sizes[sizes.size() / 2],
        sizes.back(),
        static_cast<int>(hashes.size()),
        agg.hex()
    };
}

} // namespace allmend
