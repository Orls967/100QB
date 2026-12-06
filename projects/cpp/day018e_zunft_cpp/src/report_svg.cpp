#include "report_svg.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <thread>
#include <unordered_set>

#include "output.hpp"
#include "rng.hpp"

namespace zunft {

namespace {

std::string render_bar_svg(std::size_t idx, const ScenarioResult& r, std::size_t n_bars) {
    std::ostringstream oss;
    oss << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"320\" viewBox=\"0 0 640 320\">\n"
        << "<rect width=\"640\" height=\"320\" fill=\"#f8fafc\"/>\n"
        << "<text x=\"16\" y=\"24\" font-family=\"sans-serif\" font-size=\"13\" fill=\"#0f172a\">"
        << "Zunft Bar #" << idx << " sc=" << r.scenario_id << " D" << r.disruption << " P" << r.pol << "</text>\n";
    const int vals[6] = {
        static_cast<int>(r.completed_work_unit % 220 + 20),
        static_cast<int>(r.deferred_loss_work_unit % 180 + 15),
        static_cast<int>(r.consumed_material_unit % 200 + 25),
        static_cast<int>(r.wasted_material_unit % 160 + 10),
        static_cast<int>(r.applied_skill_hour_unit % 210 + 20),
        static_cast<int>(r.final_skill_hour_unit % 190 + 15)
    };
    const int bw = static_cast<int>(560 / std::max<std::size_t>(1, n_bars));
    for (std::size_t b = 0; b < n_bars; ++b) {
        const int h = std::max(10, std::min(220, vals[b % 6] + static_cast<int>((idx + b * 7) % 30)));
        const int x = 32 + static_cast<int>(b) * bw;
        oss << "<rect x=\"" << x << "\" y=\"" << (280 - h) << "\" width=\"" << std::max(6, bw - 4)
            << "\" height=\"" << h << "\" fill=\"#2563eb\"/>\n";
    }
    oss << "</svg>\n";
    return oss.str();
}

std::string render_line_svg(std::size_t idx, const ScenarioResult& r, std::size_t n_pts) {
    std::ostringstream oss;
    oss << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"320\" viewBox=\"0 0 640 320\">\n"
        << "<rect width=\"640\" height=\"320\" fill=\"#ffffff\"/>\n"
        << "<text x=\"16\" y=\"24\" font-family=\"sans-serif\" font-size=\"13\" fill=\"#1e293b\">"
        << "Zunft Line #" << idx << " sc=" << r.scenario_id << " clr=" << r.backlog_clearance_ratio << "</text>\n"
        << "<polyline fill=\"none\" stroke=\"#059669\" stroke-width=\"2\" points=\"";
    for (std::size_t i = 0; i < n_pts; ++i) {
        const int x = 32 + static_cast<int>((560 * i) / std::max<std::size_t>(1, n_pts - 1));
        const int y = 260 - static_cast<int>((r.completed_work_unit + i * 23 + idx * 11) % 200);
        if (i > 0) oss << " ";
        oss << x << "," << y;
    }
    oss << "\"/>\n</svg>\n";
    return oss.str();
}

std::string render_scatter_svg(std::size_t idx, const ScenarioResult& r, std::size_t n_pts) {
    std::ostringstream oss;
    oss << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"320\" viewBox=\"0 0 640 320\">\n"
        << "<rect width=\"640\" height=\"320\" fill=\"#f1f5f9\"/>\n"
        << "<text x=\"16\" y=\"24\" font-family=\"sans-serif\" font-size=\"13\" fill=\"#0f172a\">"
        << "Zunft Scatter #" << idx << " sc=" << r.scenario_id << "</text>\n";
    for (std::size_t i = 0; i < n_pts; ++i) {
        const std::uint64_t h = splitmix64_hash(idx * 1315423911ULL + i * 2654435761ULL + r.scenario_id);
        const int x = 40 + static_cast<int>(h % 560);
        const int y = 45 + static_cast<int>((h >> 16) % 230);
        oss << "<circle cx=\"" << x << "\" cy=\"" << y << "\" r=\"3\" fill=\"#dc2626\"/>\n";
    }
    oss << "</svg>\n";
    return oss.str();
}

std::string render_heatmap_svg(std::size_t idx, const ScenarioResult& r, std::size_t grid_n) {
    std::ostringstream oss;
    oss << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"320\" viewBox=\"0 0 640 320\">\n"
        << "<rect width=\"640\" height=\"320\" fill=\"#fafafa\"/>\n"
        << "<text x=\"16\" y=\"24\" font-family=\"sans-serif\" font-size=\"13\" fill=\"#18181b\">"
        << "Zunft Heatmap #" << idx << " sc=" << r.scenario_id << "</text>\n";
    const int cw = static_cast<int>(540 / grid_n);
    const int ch = static_cast<int>(240 / grid_n);
    const char* pal[4] = {"#dbeafe", "#60a5fa", "#2563eb", "#1e3a8a"};
    for (std::size_t row = 0; row < grid_n; ++row) {
        for (std::size_t col = 0; col < grid_n; ++col) {
            const std::size_t lvl = (idx + row * 5 + col * 9 + static_cast<std::size_t>(r.pol)) % 4;
            oss << "<rect x=\"" << (40 + static_cast<int>(col) * cw)
                << "\" y=\"" << (40 + static_cast<int>(row) * ch)
                << "\" width=\"" << (cw - 2) << "\" height=\"" << (ch - 2)
                << "\" fill=\"" << pal[lvl] << "\"/>\n";
        }
    }
    oss << "</svg>\n";
    return oss.str();
}

std::string render_box_svg(std::size_t idx, const ScenarioResult& r, std::size_t n_boxes) {
    std::ostringstream oss;
    oss << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"320\" viewBox=\"0 0 640 320\">\n"
        << "<rect width=\"640\" height=\"320\" fill=\"#ffffff\"/>\n"
        << "<text x=\"16\" y=\"24\" font-family=\"sans-serif\" font-size=\"13\" fill=\"#0f172a\">"
        << "Zunft Box #" << idx << " D" << r.disruption << " P" << r.pol << "</text>\n";
    const int step = static_cast<int>(560 / std::max<std::size_t>(1, n_boxes));
    for (std::size_t b = 0; b < n_boxes; ++b) {
        const int cx = 40 + static_cast<int>(b) * step + step / 2;
        const int q1 = 100 + static_cast<int>((idx + b * 17 + r.scenario_id) % 70);
        oss << "<rect x=\"" << (cx - 10) << "\" y=\"" << q1 << "\" width=\"20\" height=\"60\""
            << " fill=\"#a5f3fc\" stroke=\"#0e7490\" stroke-width=\"1.2\"/>\n";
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
    oss << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"320\" viewBox=\"0 0 640 320\">\n"
        << "<rect width=\"640\" height=\"320\" fill=\"#f8fafc\"/>\n"
        << "<text x=\"16\" y=\"24\" font-family=\"sans-serif\" font-size=\"13\" fill=\"#0f172a\">"
        << "Zunft Hist #" << idx << " h1=" << stats.h1.primary.rel_pct << "</text>\n";
    const int bw = static_cast<int>(560 / std::max<std::size_t>(1, n_bins));
    for (std::size_t b = 0; b < n_bins; ++b) {
        const int h = 20 + static_cast<int>((r.procured_material_unit + b * 23 + idx * 5) % 210);
        oss << "<rect x=\"" << (32 + static_cast<int>(b) * bw) << "\" y=\"" << (280 - h)
            << "\" width=\"" << std::max(5, bw - 2) << "\" height=\"" << h << "\" fill=\"#7c3aed\"/>\n";
    }
    oss << "</svg>\n";
    return oss.str();
}

} // namespace

SvgReportSummary generate_svg_suite(
    const std::string& svgs_dir,
    const std::vector<ScenarioResult>& results,
    const AllStatsReport& stats,
    std::size_t workers,
    std::size_t count) {
    ensure_dir(svgs_dir);
    SvgReportSummary sum;
    if (results.empty() || count == 0) return sum;

    const std::size_t w_cnt = std::max<std::size_t>(1, std::min(workers, count));
    std::vector<std::size_t> sizes(count, 0);
    std::vector<std::uint64_t> item_hashes(count, 0);
    std::vector<std::thread> threads;
    threads.reserve(w_cnt);

    for (std::size_t w = 0; w < w_cnt; ++w) {
        const std::size_t begin = (count * w) / w_cnt;
        const std::size_t end = (count * (w + 1)) / w_cnt;
        threads.emplace_back([&, begin, end]() {
            char fname[64];
            for (std::size_t i = begin; i < end; ++i) {
                const ScenarioResult& r = results[i % results.size()];
                const std::size_t chart_type = i % 6;
                const std::size_t detail = 3 + (i % 14);
                std::string svg;
                switch (chart_type) {
                    case 0: svg = render_bar_svg(i, r, detail); break;
                    case 1: svg = render_line_svg(i, r, detail + 2); break;
                    case 2: svg = render_scatter_svg(i, r, detail * 2); break;
                    case 3: svg = render_heatmap_svg(i, r, 3 + (i % 4)); break;
                    case 4: svg = render_box_svg(i, r, detail / 2 + 3); break;
                    default: svg = render_histogram_svg(i, r, detail + 2, stats); break;
                }
                if (svg.size() > MAX_SVG_BYTES) svg.resize(MAX_SVG_BYTES);

                std::snprintf(fname, sizeof(fname), "svg_%05zu.svg", i);
                std::ofstream ofs(svgs_dir + "/" + fname, std::ios::binary);
                ofs.write(svg.data(), static_cast<std::streamsize>(svg.size()));

                sizes[i] = svg.size();
                item_hashes[i] = hash_bytes(svg.data(), svg.size());
            }
        });
    }
    for (auto& th : threads) th.join();

    Fnv1a combined;
    std::unordered_set<std::uint64_t> uniq;
    uniq.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        uniq.insert(item_hashes[i]);
        combined.write_bytes(&item_hashes[i], sizeof(std::uint64_t));
    }

    std::sort(sizes.begin(), sizes.end());
    sum.total_svgs = count;
    sum.unique_hashes = uniq.size();
    sum.min_bytes = sizes.front();
    sum.med_bytes = sizes[sizes.size() / 2];
    sum.max_bytes = sizes.back();
    sum.chart_types = 6;
    sum.combined_fnv1a_hex = combined.hex();
    return sum;
}

} // namespace zunft
