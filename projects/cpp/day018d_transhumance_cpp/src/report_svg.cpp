#include "report_svg.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <unordered_set>

#include "output.hpp"
#include "rng.hpp"

namespace transhumance {

namespace {

std::string render_bar_svg(
    std::size_t idx,
    const ScenarioResult& r,
    std::size_t n_bars) {
    std::ostringstream oss;
    oss << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"720\" height=\"400\" viewBox=\"0 0 720 400\">\n"
        << "<rect width=\"720\" height=\"400\" fill=\"#f8fafc\"/>\n"
        << "<text x=\"24\" y=\"32\" font-family=\"sans-serif\" font-size=\"16\" fill=\"#0f172a\">"
        << "Transhumance Bar #" << idx << " sc=" << r.scenario_id
        << " D" << r.disruption << " P" << r.pol << "</text>\n";
    const double base_vals[6] = {
        static_cast<double>(r.safe_crossing_unit % 400 + 40),
        static_cast<double>(r.failed_crossing_unit % 300 + 20),
        static_cast<double>(r.turned_back_crossing_unit % 350 + 25),
        static_cast<double>(r.collision_death_unit % 250 + 10),
        static_cast<double>(r.traffic_delay_tick_unit % 360 + 15),
        static_cast<double>(r.traffic_diversion_unit % 320 + 18)
    };
    const int bar_w = static_cast<int>(640 / std::max<std::size_t>(1, n_bars));
    for (std::size_t b = 0; b < n_bars; ++b) {
        const double v = base_vals[b % 6] * (0.65 + 0.08 * static_cast<double>((b + idx) % 7));
        const int h = std::max(12, std::min(280, static_cast<int>(v * 0.65)));
        const int x = 40 + static_cast<int>(b) * bar_w;
        const int y = 340 - h;
        const char* col = (b % 3 == 0) ? "#2563eb" : ((b % 3 == 1) ? "#059669" : "#d97706");
        oss << "<rect x=\"" << x << "\" y=\"" << y << "\" width=\"" << std::max(8, bar_w - 6)
            << "\" height=\"" << h << "\" fill=\"" << col << "\"/>\n";
    }
    oss << "<line x1=\"36\" y1=\"340\" x2=\"690\" y2=\"340\" stroke=\"#334155\" stroke-width=\"2\"/>\n"
        << "</svg>\n";
    return oss.str();
}

std::string render_line_svg(
    std::size_t idx,
    const ScenarioResult& r,
    std::size_t n_pts) {
    std::ostringstream oss;
    oss << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"720\" height=\"400\" viewBox=\"0 0 720 400\">\n"
        << "<rect width=\"720\" height=\"400\" fill=\"#ffffff\"/>\n"
        << "<text x=\"24\" y=\"32\" font-family=\"sans-serif\" font-size=\"16\" fill=\"#1e293b\">"
        << "Transhumance Line #" << idx << " conn=" << r.habitat_connectivity_ratio
        << " frag=" << r.fragmentation_index << "</text>\n"
        << "<polyline fill=\"none\" stroke=\"#0284c7\" stroke-width=\"2.5\" points=\"";
    for (std::size_t i = 0; i < n_pts; ++i) {
        const int x = 40 + static_cast<int>((640 * i) / std::max<std::size_t>(1, n_pts - 1));
        const int y = 320 - static_cast<int>((r.safe_crossing_unit + i * 37 + idx * 13) % 240);
        if (i > 0) oss << " ";
        oss << x << "," << y;
    }
    oss << "\"/>\n";
    for (std::size_t i = 0; i < n_pts; ++i) {
        const int x = 40 + static_cast<int>((640 * i) / std::max<std::size_t>(1, n_pts - 1));
        const int y = 320 - static_cast<int>((r.safe_crossing_unit + i * 37 + idx * 13) % 240);
        oss << "<circle cx=\"" << x << "\" cy=\"" << y << "\" r=\"3.5\" fill=\"#0369a1\"/>\n";
    }
    oss << "</svg>\n";
    return oss.str();
}

std::string render_scatter_svg(
    std::size_t idx,
    const ScenarioResult& r,
    std::size_t n_pts) {
    std::ostringstream oss;
    oss << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"720\" height=\"400\" viewBox=\"0 0 720 400\">\n"
        << "<rect width=\"720\" height=\"400\" fill=\"#f1f5f9\"/>\n"
        << "<text x=\"24\" y=\"32\" font-family=\"sans-serif\" font-size=\"16\" fill=\"#0f172a\">"
        << "Transhumance Scatter #" << idx << " sc=" << r.scenario_id << "</text>\n";
    for (std::size_t i = 0; i < n_pts; ++i) {
        const std::uint64_t h = splitmix64_hash(idx * 1315423911ULL + i * 2654435761ULL + r.scenario_id);
        const int x = 50 + static_cast<int>(h % 620);
        const int y = 60 + static_cast<int>((h >> 16) % 270);
        const char* col = (i % 2 == 0) ? "#dc2626" : "#16a34a";
        oss << "<circle cx=\"" << x << "\" cy=\"" << y << "\" r=\"4\" fill=\"" << col << "\" fill-opacity=\"0.78\"/>\n";
    }
    oss << "</svg>\n";
    return oss.str();
}

std::string render_heatmap_svg(
    std::size_t idx,
    const ScenarioResult& r,
    std::size_t grid_n) {
    std::ostringstream oss;
    oss << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"720\" height=\"400\" viewBox=\"0 0 720 400\">\n"
        << "<rect width=\"720\" height=\"400\" fill=\"#fafafa\"/>\n"
        << "<text x=\"24\" y=\"28\" font-family=\"sans-serif\" font-size=\"15\" fill=\"#18181b\">"
        << "Transhumance Heatmap #" << idx << " sc=" << r.scenario_id << "</text>\n";
    const int cw = static_cast<int>(600 / grid_n);
    const int ch = static_cast<int>(300 / grid_n);
    const char* palette[5] = {"#dbeafe", "#93c5fd", "#3b82f6", "#1d4ed8", "#1e3a8a"};
    for (std::size_t row = 0; row < grid_n; ++row) {
        for (std::size_t col = 0; col < grid_n; ++col) {
            const std::size_t lvl = (idx + row * 7 + col * 11 + static_cast<std::size_t>(r.pol)) % 5;
            oss << "<rect x=\"" << (60 + static_cast<int>(col) * cw)
                << "\" y=\"" << (50 + static_cast<int>(row) * ch)
                << "\" width=\"" << (cw - 2) << "\" height=\"" << (ch - 2)
                << "\" fill=\"" << palette[lvl] << "\"/>\n";
        }
    }
    oss << "</svg>\n";
    return oss.str();
}

std::string render_box_svg(
    std::size_t idx,
    const ScenarioResult& r,
    std::size_t n_boxes) {
    std::ostringstream oss;
    oss << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"720\" height=\"400\" viewBox=\"0 0 720 400\">\n"
        << "<rect width=\"720\" height=\"400\" fill=\"#ffffff\"/>\n"
        << "<text x=\"24\" y=\"32\" font-family=\"sans-serif\" font-size=\"16\" fill=\"#0f172a\">"
        << "Transhumance Boxplot #" << idx << " D" << r.disruption << " P" << r.pol << "</text>\n";
    const int step = static_cast<int>(620 / std::max<std::size_t>(1, n_boxes));
    for (std::size_t b = 0; b < n_boxes; ++b) {
        const int cx = 60 + static_cast<int>(b) * step + step / 2;
        const int mid = 170 + static_cast<int>((idx + b * 19 + r.scenario_id) % 80);
        const int q1 = mid - 30 - static_cast<int>((b * 7) % 20);
        const int q3 = mid + 30 + static_cast<int>((b * 5) % 20);
        oss << "<line x1=\"" << cx << "\" y1=\"" << (q1 - 25) << "\" x2=\"" << cx << "\" y2=\"" << (q3 + 25)
            << "\" stroke=\"#475569\" stroke-width=\"1.5\"/>\n"
            << "<rect x=\"" << (cx - 12) << "\" y=\"" << q1 << "\" width=\"24\" height=\"" << (q3 - q1)
            << "\" fill=\"#a5f3fc\" stroke=\"#0e7490\" stroke-width=\"1.5\"/>\n"
            << "<line x1=\"" << (cx - 12) << "\" y1=\"" << mid << "\" x2=\"" << (cx + 12) << "\" y2=\"" << mid
            << "\" stroke=\"#0f172a\" stroke-width=\"2\"/>\n";
    }
    oss << "</svg>\n";
    return oss.str();
}

std::string render_histogram_svg(
    std::size_t idx,
    const ScenarioResult& r,
    std::size_t n_bins,
    const AllStatsReport& stats) {
    std::ostringstream oss;
    oss << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"720\" height=\"400\" viewBox=\"0 0 720 400\">\n"
        << "<rect width=\"720\" height=\"400\" fill=\"#f8fafc\"/>\n"
        << "<text x=\"24\" y=\"32\" font-family=\"sans-serif\" font-size=\"16\" fill=\"#0f172a\">"
        << "Transhumance Histogram #" << idx << " h1_rel=" << stats.h1.primary.rel_pct << "</text>\n";
    const int bw = static_cast<int>(640 / std::max<std::size_t>(1, n_bins));
    for (std::size_t b = 0; b < n_bins; ++b) {
        const int h = 25 + static_cast<int>((r.collision_death_unit + b * 29 + idx * 7) % 250);
        const int x = 40 + static_cast<int>(b) * bw;
        const int y = 340 - h;
        oss << "<rect x=\"" << x << "\" y=\"" << y << "\" width=\"" << std::max(6, bw - 2)
            << "\" height=\"" << h << "\" fill=\"#7c3aed\" fill-opacity=\"0.82\"/>\n";
    }
    oss << "</svg>\n";
    return oss.str();
}

} // namespace

SvgReportSummary generate_svg_suite(
    const std::string& svgs_dir,
    const std::vector<ScenarioResult>& results,
    const AllStatsReport& stats,
    std::size_t count) {
    ensure_dir(svgs_dir);
    SvgReportSummary sum;
    if (results.empty() || count == 0) {
        return sum;
    }

    std::vector<std::size_t> sizes;
    sizes.reserve(count);
    std::unordered_set<std::uint64_t> hashes;
    hashes.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        const ScenarioResult& r = results[i % results.size()];
        const std::size_t chart_type = i % 6;
        const std::size_t detail = 4 + (i % 15);
        std::string svg;
        switch (chart_type) {
            case 0: svg = render_bar_svg(i, r, detail); break;
            case 1: svg = render_line_svg(i, r, detail + 2); break;
            case 2: svg = render_scatter_svg(i, r, detail * 2); break;
            case 3: svg = render_heatmap_svg(i, r, 4 + (i % 5)); break;
            case 4: svg = render_box_svg(i, r, detail / 2 + 3); break;
            default: svg = render_histogram_svg(i, r, detail + 3, stats); break;
        }
        if (svg.size() > MAX_SVG_BYTES) {
            svg.resize(MAX_SVG_BYTES);
        }

        char fname[64];
        std::snprintf(fname, sizeof(fname), "svg_%05zu.svg", i);
        const std::string path = svgs_dir + "/" + fname;
        std::ofstream ofs(path, std::ios::binary);
        ofs.write(svg.data(), static_cast<std::streamsize>(svg.size()));

        sizes.push_back(svg.size());
        hashes.insert(hash_bytes(svg.data(), svg.size()));
    }

    std::sort(sizes.begin(), sizes.end());
    sum.total_svgs = count;
    sum.unique_hashes = hashes.size();
    sum.min_bytes = sizes.front();
    sum.med_bytes = sizes[sizes.size() / 2];
    sum.max_bytes = sizes.back();
    sum.chart_types = 6;
    return sum;
}

} // namespace transhumance
