#include "report_svg.hpp"
#include "rng.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <unordered_set>

namespace catasto {

static std::string render_flow_svg(int idx, const ScenarioResult& r) {
    int total = std::max(1, static_cast<int>(std::llround(r.opened_cases_total)));
    int court = static_cast<int>(std::llround(r.court_case_unit));
    int med = std::max(0, total - court);
    int w_med = 60 + (med * 180) / total;
    int w_crt = 40 + (court * 180) / total;

    std::string s;
    s.reserve(900);
    s += "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n";
    s += "<rect width=\"640\" height=\"360\" fill=\"#f8fafc\"/>\n";
    s += "<text x=\"20\" y=\"28\" font-size=\"15\" font-family=\"monospace\" fill=\"#0f172a\">Catasto Dispute Flow #" +
         std::to_string(idx) + " (SC=" + std::to_string(r.coord.scenario_id) + ")</text>\n";
    s += "<polygon points=\"40,90 190,70 190,270 40,250\" fill=\"#3b82f6\" opacity=\"0.78\"/>\n";
    s += "<path d=\"M190,100 C290,100 300,70 420,70 L420," + std::to_string(70 + w_med / 2) +
         " C300," + std::to_string(70 + w_med / 2) + " 290,150 190,150 Z\" fill=\"#10b981\" opacity=\"0.75\"/>\n";
    s += "<path d=\"M190,170 C290,170 300,210 420,210 L420," + std::to_string(210 + w_crt / 2) +
         " C300," + std::to_string(210 + w_crt / 2) + " 290,240 190,240 Z\" fill=\"#ef4444\" opacity=\"0.75\"/>\n";
    s += "<text x=\"432\" y=\"98\" font-size=\"12\" font-family=\"monospace\" fill=\"#065f46\">Mediation=" +
         std::to_string(med) + "</text>\n";
    s += "<text x=\"432\" y=\"235\" font-size=\"12\" font-family=\"monospace\" fill=\"#991b1b\">Court=" +
         std::to_string(court) + "</text>\n";
    s += "</svg>\n";
    return s;
}

static std::string render_heatmap_svg(int idx, const ScenarioResult& r) {
    std::string s;
    s.reserve(1200);
    s += "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n";
    s += "<rect width=\"640\" height=\"360\" fill=\"#ffffff\"/>\n";
    s += "<text x=\"20\" y=\"26\" font-size=\"14\" font-family=\"monospace\" fill=\"#1e293b\">Overlap Heatmap #" +
         std::to_string(idx) + " (err=" + fmt_fixed(r.boundary_error_ratio, 4) + ")</text>\n";
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 5; ++col) {
            double v = std::min(1.0, r.overlap_area_ratio * (0.6 + 0.15 * row + 0.12 * col));
            int shade = std::max(25, std::min(235, 240 - static_cast<int>(v * 200.0)));
            char color[16];
            std::snprintf(color, sizeof(color), "#%02x%02x%02x", 240, shade, shade / 2 + 40);
            int x = 60 + col * 105;
            int y = 55 + row * 68;
            s += "<rect x=\"" + std::to_string(x) + "\" y=\"" + std::to_string(y) +
                 "\" width=\"95\" height=\"58\" rx=\"4\" fill=\"" + std::string(color) + "\" stroke=\"#334155\"/>\n";
        }
    }
    s += "<text x=\"60\" y=\"342\" font-size=\"11\" font-family=\"monospace\" fill=\"#475569\">Terrains: Rural/Urban/Forest/Coastal x DAT_0..4</text>\n";
    s += "</svg>\n";
    return s;
}

static std::string render_queue_curve_svg(int idx, const ScenarioResult& r) {
    std::string s;
    s.reserve(1100);
    s += "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n";
    s += "<rect width=\"640\" height=\"360\" fill=\"#f1f5f9\"/>\n";
    s += "<text x=\"20\" y=\"26\" font-size=\"14\" font-family=\"monospace\" fill=\"#0f172a\">Court Queue Curve #" +
         std::to_string(idx) + " (peak=" + fmt_fixed(r.dispute_open_peak_unit, 0) + ")</text>\n";
    s += "<line x1=\"50\" y1=\"310\" x2=\"600\" y2=\"310\" stroke=\"#64748b\" stroke-width=\"2\"/>\n";
    s += "<line x1=\"50\" y1=\"50\" x2=\"50\" y2=\"310\" stroke=\"#64748b\" stroke-width=\"2\"/>\n";
    std::string pts;
    std::string circles;
    double peak = std::max(1.0, r.dispute_open_peak_unit);
    for (int k = 0; k < 12; ++k) {
        int x = 60 + k * 48;
        double wave = std::sin(0.55 * k + 0.1 * (idx % 17)) * 0.25 + 0.65;
        int y = 300 - static_cast<int>(std::min(230.0, (peak * wave * 12.0) / std::max(1.0, peak * 0.06)));
        y = std::max(60, std::min(300, y));
        if (k > 0) pts += " ";
        pts += std::to_string(x) + "," + std::to_string(y);
        circles += "<circle cx=\"" + std::to_string(x) + "\" cy=\"" + std::to_string(y) + "\" r=\"3.5\" fill=\"#2563eb\"/>\n";
    }
    s += "<polyline fill=\"none\" stroke=\"#1d4ed8\" stroke-width=\"2.5\" points=\"" + pts + "\"/>\n";
    s += circles;
    s += "</svg>\n";
    return s;
}

static std::string render_terrain_bars_svg(int idx, const ScenarioResult& r) {
    std::string s;
    s.reserve(950);
    s += "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n";
    s += "<rect width=\"640\" height=\"360\" fill=\"#fffbeb\"/>\n";
    s += "<text x=\"20\" y=\"26\" font-size=\"14\" font-family=\"monospace\" fill=\"#78350f\">Terrain Boundary Error #" +
         std::to_string(idx) + " (POL=" + std::to_string(r.coord.policy) + ")</text>\n";
    int h_open = std::max(15, std::min(240, static_cast<int>(r.open_terrain_error_ratio * 900.0)));
    int h_fc = std::max(15, std::min(240, static_cast<int>(r.forest_coastal_error_ratio * 900.0)));
    s += "<rect x=\"140\" y=\"" + std::to_string(300 - h_open) + "\" width=\"120\" height=\"" + std::to_string(h_open) + "\" fill=\"#0ea5e9\"/>\n";
    s += "<rect x=\"360\" y=\"" + std::to_string(300 - h_fc) + "\" width=\"120\" height=\"" + std::to_string(h_fc) + "\" fill=\"#d97706\"/>\n";
    s += "<line x1=\"80\" y1=\"300\" x2=\"560\" y2=\"300\" stroke=\"#451a03\" stroke-width=\"2\"/>\n";
    s += "<text x=\"150\" y=\"322\" font-size=\"12\" font-family=\"monospace\">Open (" + fmt_fixed(r.open_terrain_error_ratio, 4) + ")</text>\n";
    s += "<text x=\"355\" y=\"322\" font-size=\"12\" font-family=\"monospace\">Forest/Coast (" + fmt_fixed(r.forest_coastal_error_ratio, 4) + ")</text>\n";
    s += "</svg>\n";
    return s;
}

static std::string render_policy_budget_svg(int idx, const std::vector<PolicyCRNSummary>& pols) {
    std::string s;
    s.reserve(1300);
    s += "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n";
    s += "<rect width=\"640\" height=\"360\" fill=\"#f0fdf4\"/>\n";
    s += "<text x=\"20\" y=\"26\" font-size=\"14\" font-family=\"monospace\" fill=\"#14532d\">Policy Survey Cost &amp; Deficit #" +
         std::to_string(idx) + "</text>\n";
    double max_v = 1.0;
    for (const auto& p : pols) {
        if (p.mean_survey_cost_unit > max_v) max_v = p.mean_survey_cost_unit;
    }
    for (std::size_t i = 0; i < pols.size(); ++i) {
        int h = std::max(12, static_cast<int>((pols[i].mean_survey_cost_unit / max_v) * 210.0));
        int x = 55 + static_cast<int>(i) * 62;
        s += "<rect x=\"" + std::to_string(x) + "\" y=\"" + std::to_string(295 - h) +
             "\" width=\"42\" height=\"" + std::to_string(h) + "\" fill=\"#16a34a\"/>\n";
        s += "<text x=\"" + std::to_string(x + 6) + "\" y=\"315\" font-size=\"10\" font-family=\"monospace\">P" +
             std::to_string(i) + "</text>\n";
    }
    s += "</svg>\n";
    return s;
}

static std::string render_eco_dist_svg(int idx, const std::vector<double>& eco_scores) {
    std::string s;
    s.reserve(1300);
    s += "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n";
    s += "<rect width=\"640\" height=\"360\" fill=\"#faf5ff\"/>\n";
    s += "<text x=\"20\" y=\"26\" font-size=\"14\" font-family=\"monospace\" fill=\"#4c1d95\">30 Ecosystem Benchmarks #" +
         std::to_string(idx) + "</text>\n";
    double max_s = 1.0;
    for (double v : eco_scores) {
        if (v > max_s) max_s = v;
    }
    std::string d = "M 40,290";
    for (std::size_t e = 0; e < eco_scores.size(); ++e) {
        int x = 40 + static_cast<int>(e) * 19;
        int y = 290 - static_cast<int>((eco_scores[e] / max_s) * 210.0);
        d += " L " + std::to_string(x) + "," + std::to_string(y);
    }
    d += " L 591,290 Z";
    s += "<path d=\"" + d + "\" fill=\"#8b5cf6\" opacity=\"0.45\" stroke=\"#5b21b6\" stroke-width=\"2\"/>\n";
    s += "</svg>\n";
    return s;
}

SvgBatchStats generate_svg_suite(
    const std::string& svgs_dir,
    const std::vector<ScenarioResult>& results,
    const std::vector<PolicyCRNSummary>& pols,
    const std::vector<double>& eco_scores,
    int target_count) {
    std::filesystem::create_directories(svgs_dir);

    SvgBatchStats stats{};
    stats.chart_types = 6;

    std::vector<int> sizes;
    sizes.reserve(target_count);
    std::unordered_set<uint64_t> seen_hashes;
    seen_hashes.reserve(target_count * 2);

    uint64_t agg_hash = fnv1a64_init();
    int n_res = static_cast<int>(results.size());

    for (int i = 0; i < target_count; ++i) {
        const ScenarioResult& r = results[i % n_res];
        int kind = i % 6;
        std::string content;
        switch (kind) {
            case 0: content = render_flow_svg(i, r); break;
            case 1: content = render_heatmap_svg(i, r); break;
            case 2: content = render_queue_curve_svg(i, r); break;
            case 3: content = render_terrain_bars_svg(i, r); break;
            case 4: content = render_policy_budget_svg(i, pols); break;
            default: content = render_eco_dist_svg(i, eco_scores); break;
        }

        uint64_t fh = fnv1a64_update_str(fnv1a64_init(), content);
        seen_hashes.insert(fh);
        agg_hash = fnv1a64_update_str(agg_hash, content);

        char fname[32];
        std::snprintf(fname, sizeof(fname), "fig_%05d.svg", i);
        std::string path = svgs_dir + "/" + fname;
        std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
        ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
        sizes.push_back(static_cast<int>(content.size()));
    }

    std::sort(sizes.begin(), sizes.end());
    stats.svg_count = target_count;
    stats.unique_hashes = static_cast<int>(seen_hashes.size());
    stats.min_bytes = sizes.empty() ? 0 : sizes.front();
    stats.med_bytes = sizes.empty() ? 0 : sizes[sizes.size() / 2];
    stats.max_bytes = sizes.empty() ? 0 : sizes.back();
    stats.det_svg_fnv1a = agg_hash;
    return stats;
}

}  // namespace catasto
