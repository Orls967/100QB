#include "report_svg.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <thread>
#include <unordered_set>
#include "output.hpp"
#include "rng.hpp"

namespace gye {

namespace {

int format_svg(
    char* buf,
    std::size_t cap,
    std::size_t idx,
    const ScenarioResult& r,
    const AllStatsReport& stats) {
    const std::size_t chart_type = idx % 6;
    const std::size_t var_n = 5 + (idx % 6);
    int pos = 0;

    if (chart_type == 0) {
        // Bar chart (<rect>)
        pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos),
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"320\" viewBox=\"0 0 640 320\">\n"
            "<rect width=\"640\" height=\"320\" fill=\"#f8fafc\"/>\n"
            "<text x=\"16\" y=\"24\" font-family=\"sans-serif\" font-size=\"13\" fill=\"#0f172a\">Gye Bar #%zu sc=%zu D%zu P%zu</text>\n",
            idx, r.scenario_id, r.disruption, r.pol);
        const long long vals[6] = {
            r.claims_paid_fund_unit % 210 + 20,
            r.final_reserve_fund_unit % 200 + 25,
            r.reserve_depletion_unit % 190 + 15,
            r.reinsurance_premium_paid_fund_unit % 170 + 12,
            r.member_exit_unit % 180 + 18,
            r.basis_risk_gap_unit % 160 + 10
        };
        const int bw = static_cast<int>(560 / var_n);
        for (std::size_t b = 0; b < var_n; ++b) {
            const int h = std::max(10, std::min(220, static_cast<int>(vals[b % 6]) + static_cast<int>((idx + b * 7) % 25)));
            pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos),
                "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" fill=\"#2563eb\"/>\n",
                32 + static_cast<int>(b) * bw, 280 - h, std::max(6, bw - 4), h);
        }
        pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos), "</svg>\n");
    } else if (chart_type == 1) {
        // Line chart (<polyline>)
        pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos),
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"320\" viewBox=\"0 0 640 320\">\n"
            "<rect width=\"640\" height=\"320\" fill=\"#ffffff\"/>\n"
            "<text x=\"16\" y=\"24\" font-family=\"sans-serif\" font-size=\"13\" fill=\"#1e293b\">Gye Line #%zu sc=%zu solv=%.3f</text>\n"
            "<polyline fill=\"none\" stroke=\"#059669\" stroke-width=\"2\" points=\"",
            idx, r.scenario_id, r.solvency_ratio);
        const std::size_t n_pts = var_n + 4;
        for (std::size_t i = 0; i < n_pts; ++i) {
            const int x = 32 + static_cast<int>((560 * i) / (n_pts - 1));
            const int y = 260 - static_cast<int>((static_cast<std::size_t>(r.claims_paid_fund_unit) + i * 29 + idx * 13) % 200);
            pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos), "%s%d,%d", i > 0 ? " " : "", x, y);
        }
        pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos), "\"/>\n</svg>\n");
    } else if (chart_type == 2) {
        // Scatter chart (<circle>)
        pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos),
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"320\" viewBox=\"0 0 640 320\">\n"
            "<rect width=\"640\" height=\"320\" fill=\"#f1f5f9\"/>\n"
            "<text x=\"16\" y=\"24\" font-family=\"sans-serif\" font-size=\"13\" fill=\"#0f172a\">Gye Scatter #%zu sc=%zu</text>\n",
            idx, r.scenario_id);
        const std::size_t n_pts = var_n + 5;
        for (std::size_t i = 0; i < n_pts; ++i) {
            const std::uint64_t h = splitmix64_hash(idx * 1315423911ULL + i * 2654435761ULL + r.scenario_id);
            const int x = 40 + static_cast<int>(h % 560);
            const int y = 45 + static_cast<int>((h >> 16) % 230);
            pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos),
                "<circle cx=\"%d\" cy=\"%d\" r=\"3\" fill=\"#dc2626\"/>\n", x, y);
        }
        pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos), "</svg>\n");
    } else if (chart_type == 3) {
        // Heatmap (<rect> grid)
        pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos),
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"320\" viewBox=\"0 0 640 320\">\n"
            "<rect width=\"640\" height=\"320\" fill=\"#fafafa\"/>\n"
            "<text x=\"16\" y=\"24\" font-family=\"sans-serif\" font-size=\"13\" fill=\"#18181b\">Gye Heatmap #%zu sc=%zu</text>\n",
            idx, r.scenario_id);
        const std::size_t gn = 3 + (idx % 3);
        const int cw = static_cast<int>(540 / gn);
        const int ch = static_cast<int>(240 / gn);
        static constexpr const char* pal[4] = {"#dbeafe", "#60a5fa", "#2563eb", "#1e3a8a"};
        for (std::size_t row = 0; row < gn; ++row) {
            for (std::size_t col = 0; col < gn; ++col) {
                const std::size_t lvl = (idx + row * 5 + col * 9 + r.pol) % 4;
                pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos),
                    "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" fill=\"%s\"/>\n",
                    40 + static_cast<int>(col) * cw, 40 + static_cast<int>(row) * ch, cw - 2, ch - 2, pal[lvl]);
            }
        }
        pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos), "</svg>\n");
    } else if (chart_type == 4) {
        // Box/whisker plot (<line> + <rect>)
        pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos),
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"320\" viewBox=\"0 0 640 320\">\n"
            "<rect width=\"640\" height=\"320\" fill=\"#ffffff\"/>\n"
            "<text x=\"16\" y=\"24\" font-family=\"sans-serif\" font-size=\"13\" fill=\"#0f172a\">Gye Box #%zu D%zu P%zu</text>\n",
            idx, r.disruption, r.pol);
        const std::size_t nb = 4 + (idx % 4);
        const int step = static_cast<int>(560 / nb);
        for (std::size_t b = 0; b < nb; ++b) {
            const int cx = 40 + static_cast<int>(b) * step + step / 2;
            const int q1 = 95 + static_cast<int>((idx + b * 17 + r.scenario_id) % 75);
            pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos),
                "<line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" stroke=\"#0e7490\" stroke-width=\"1.5\"/>\n"
                "<rect x=\"%d\" y=\"%d\" width=\"20\" height=\"56\" fill=\"#a5f3fc\" stroke=\"#0e7490\" stroke-width=\"1.2\"/>\n",
                cx, q1 - 22, cx, q1 + 78, cx - 10, q1);
        }
        pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos), "</svg>\n");
    } else {
        // Radar/Polygon area chart (<polygon>)
        pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos),
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"320\" viewBox=\"0 0 640 320\">\n"
            "<rect width=\"640\" height=\"320\" fill=\"#f8fafc\"/>\n"
            "<text x=\"16\" y=\"24\" font-family=\"sans-serif\" font-size=\"13\" fill=\"#0f172a\">Gye HistPoly #%zu res=%.1f</text>\n"
            "<polygon fill=\"#93c5fd\" stroke=\"#1d4ed8\" stroke-width=\"1.5\" points=\"40,270 ",
            idx, stats.policy_crn[r.pol % NUM_POLICIES].final_reserve_fund_unit);
        const std::size_t n_bins = 6 + (idx % 5);
        for (std::size_t b = 0; b < n_bins; ++b) {
            const int x = 40 + static_cast<int>((560 * (b + 1)) / (n_bins + 1));
            const int y = 260 - static_cast<int>((idx * 19 + b * 31 + r.scenario_id) % 190);
            pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos), "%d,%d ", x, y);
        }
        pos += std::snprintf(buf + pos, cap - static_cast<std::size_t>(pos), "600,270\"/>\n</svg>\n");
    }
    return pos;
}

} // namespace

SvgReportSummary generate_svg_suite(
    const std::string& svg_dir,
    const std::vector<ScenarioResult>& results,
    const AllStatsReport& stats,
    std::size_t workers,
    std::size_t target_count) {
    ensure_dir(svg_dir);
    SvgReportSummary sum;
    if (results.empty() || target_count == 0) return sum;

    const std::size_t nw = std::max<std::size_t>(1, std::min(workers, target_count));
    const std::size_t per_part = (target_count + 5) / 6; // 41000 per part for 246000

    std::vector<std::vector<std::uint64_t>> part_hashes(nw);
    std::vector<std::vector<std::size_t>> part_sizes(nw);
    std::vector<std::thread> threads;
    threads.reserve(nw);

    for (std::size_t w = 0; w < nw; ++w) {
        const std::size_t begin = (w * target_count) / nw;
        const std::size_t end = ((w + 1) * target_count) / nw;
        part_hashes[w].reserve(end - begin);
        part_sizes[w].reserve(end - begin);

        threads.emplace_back([&, w, begin, end]() {
            char buf[8192];
            char fpath[512];
            for (std::size_t idx = begin; idx < end; ++idx) {
                const std::size_t part = (idx / per_part) + 1;
                const ScenarioResult& r = results[idx % results.size()];
                const int len = format_svg(buf, sizeof(buf), idx, r, stats);
                const std::size_t slen = static_cast<std::size_t>(len);

                Fnv1a h;
                h.write_bytes(buf, slen);
                part_hashes[w].push_back(h.digest());
                part_sizes[w].push_back(slen);

                std::snprintf(fpath, sizeof(fpath), "%s/p%zu_%06zu.svg", svg_dir.c_str(), part, idx);
                FILE* fp = std::fopen(fpath, "wb");
                if (fp) {
                    std::fwrite(buf, 1, slen, fp);
                    std::fclose(fp);
                }
            }
        });
    }
    for (auto& th : threads) th.join();

    std::unordered_set<std::uint64_t> uniq;
    uniq.reserve(target_count);
    std::vector<std::size_t> all_sizes;
    all_sizes.reserve(target_count);

    Fnv1a comb;
    for (std::size_t w = 0; w < nw; ++w) {
        for (std::size_t k = 0; k < part_hashes[w].size(); ++k) {
            uniq.insert(part_hashes[w][k]);
            comb.write_u64(part_hashes[w][k]);
            all_sizes.push_back(part_sizes[w][k]);
        }
    }
    std::sort(all_sizes.begin(), all_sizes.end());

    sum.total_svgs = target_count;
    sum.unique_hashes = uniq.size();
    sum.svg_chart_types = 6;
    sum.min_bytes = all_sizes.front();
    sum.med_bytes = all_sizes[all_sizes.size() / 2];
    sum.max_bytes = all_sizes.back();
    char hex[17];
    comb.hex(hex);
    sum.combined_fnv1a_hex = std::string(hex);

    // Record 24 representative sample paths across 6 chart types & 6 parts
    for (std::size_t k = 0; k < 24; ++k) {
        const std::size_t idx = (k * target_count) / 24;
        const std::size_t part = (idx / per_part) + 1;
        char rel[64];
        std::snprintf(rel, sizeof(rel), "p%zu_%06zu.svg", part, idx);
        sum.sample_paths.emplace_back(rel);
    }
    return sum;
}

} // namespace gye
