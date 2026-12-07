#include "report_svg.hpp"
#include "rng.hpp"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace agora {

static constexpr const char* kChartTypes[6] = {
    "bar_chart",
    "line_series",
    "scatter_plot",
    "heatmap_grid",
    "radar_profile",
    "waterfall_balance",
};

static void RenderBar(std::size_t idx, const PolicyCrnSummary& pol, const EcosystemBenchmark& eco, std::string& buf) {
    char tmp[512];
    buf.append("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420\" height=\"240\" viewBox=\"0 0 420 240\">\n");
    buf.append("<rect width=\"420\" height=\"240\" fill=\"#f8fafc\"/>\n");
    std::snprintf(tmp, sizeof(tmp), "<text x=\"16\" y=\"24\" font-size=\"13\" font-family=\"monospace\" fill=\"#0f172a\">Agora #%05zu [bar_chart] %s / %s</text>\n", idx, pol.policy_name, eco.name);
    buf.append(tmp);
    const double vals[5] = {
        pol.mean_purchasing / 150.0,
        pol.mean_allocated_slots / 350.0,
        pol.mean_permit_compliance * 110.0,
        pol.mean_slot_utilization * 110.0,
        pol.mean_fee_revenue / 3000.0,
    };
    const char* cols[5] = {"#0284c7", "#dc2626", "#d97706", "#059669", "#7c3aed"};
    for (int k = 0; k < 5; ++k) {
        const double h = std::clamp(vals[k], 8.0, 140.0);
        const int x = 36 + k * 74;
        const double y = 195.0 - h;
        std::snprintf(tmp, sizeof(tmp), "<rect x=\"%d\" y=\"%.1f\" width=\"44\" height=\"%.1f\" fill=\"%s\"/>\n", x, y, h, cols[k]);
        buf.append(tmp);
    }
    buf.append("<line x1=\"24\" y1=\"196\" x2=\"396\" y2=\"196\" stroke=\"#334155\" stroke-width=\"1.5\"/>\n</svg>\n");
}

static void RenderLine(std::size_t idx, const PolicyCrnSummary& pol, const ScenarioRow& row, std::string& buf) {
    char tmp[512];
    buf.append("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420\" height=\"240\" viewBox=\"0 0 420 240\">\n");
    buf.append("<rect width=\"420\" height=\"240\" fill=\"#ffffff\"/>\n");
    std::snprintf(tmp, sizeof(tmp), "<text x=\"16\" y=\"24\" font-size=\"13\" font-family=\"monospace\" fill=\"#1e293b\">Agora #%05zu [line_series] sc=%zu %s</text>\n", idx, row.scenario_id, pol.policy_name);
    buf.append(tmp);
    buf.append("<polyline fill=\"none\" stroke=\"#0369a1\" stroke-width=\"2.5\" points=\"");
    for (int s = 0; s < 10; ++s) {
        const int x = 30 + s * 38;
        const double ph = static_cast<double>((idx + static_cast<std::size_t>(s) * 7) % 19);
        const double y = 175.0 - std::clamp(row.slot_utilization_ratio * 85.0 + ph * 3.1, 10.0, 130.0);
        std::snprintf(tmp, sizeof(tmp), "%s%d,%.1f", (s > 0 ? " " : ""), x, y);
        buf.append(tmp);
    }
    buf.append("\"/>\n<line x1=\"24\" y1=\"185\" x2=\"396\" y2=\"185\" stroke=\"#475569\" stroke-width=\"1\"/>\n</svg>\n");
}

static void RenderScatter(std::size_t idx, const ScenarioRow& row, const EcosystemBenchmark& eco, std::string& buf) {
    char tmp[512];
    buf.append("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420\" height=\"240\" viewBox=\"0 0 420 240\">\n");
    buf.append("<rect width=\"420\" height=\"240\" fill=\"#f1f5f9\"/>\n");
    std::snprintf(tmp, sizeof(tmp), "<text x=\"16\" y=\"24\" font-size=\"13\" font-family=\"monospace\" fill=\"#0f172a\">Agora #%05zu [scatter_plot] %s fee=%.1f</text>\n", idx, eco.name, row.fee_revenue_unit);
    buf.append(tmp);
    for (int k = 0; k < 12; ++k) {
        const double cx = 42.0 + static_cast<double>((idx * 13 + static_cast<std::size_t>(k) * 29) % 340);
        const double cy = 48.0 + static_cast<double>((idx * 7 + static_cast<std::size_t>(k) * 23) % 150);
        std::snprintf(tmp, sizeof(tmp), "<circle cx=\"%.1f\" cy=\"%.1f\" r=\"4.5\" fill=\"#0d9488\" opacity=\"0.82\"/>\n", cx, cy);
        buf.append(tmp);
    }
    buf.append("</svg>\n");
}

static void RenderHeatmap(std::size_t idx, const ScenarioRow& row, const EcosystemBenchmark& eco, std::string& buf) {
    char tmp[512];
    buf.append("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420\" height=\"240\" viewBox=\"0 0 420 240\">\n");
    buf.append("<rect width=\"420\" height=\"240\" fill=\"#fafaf9\"/>\n");
    std::snprintf(tmp, sizeof(tmp), "<text x=\"16\" y=\"24\" font-size=\"13\" font-family=\"monospace\" fill=\"#1c1917\">Agora #%05zu [heatmap_grid] %s</text>\n", idx, eco.name);
    buf.append(tmp);
    const char* pal[5] = {"#dbeafe", "#93c5fd", "#3b82f6", "#1d4ed8", "#1e3a8a"};
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 8; ++c) {
            const std::size_t lvl = (idx + static_cast<std::size_t>(r) * 3 + static_cast<std::size_t>(c) * 5 + (row.scenario_id % 7)) % 5;
            std::snprintf(tmp, sizeof(tmp), "<rect x=\"%d\" y=\"%d\" width=\"40\" height=\"34\" fill=\"%s\"/>\n", 32 + c * 44, 46 + r * 38, pal[lvl]);
            buf.append(tmp);
        }
    }
    buf.append("</svg>\n");
}

static void RenderRadar(std::size_t idx, const PolicyCrnSummary& pol, const EcosystemBenchmark& eco, std::string& buf) {
    char tmp[512];
    buf.append("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420\" height=\"240\" viewBox=\"0 0 420 240\">\n");
    buf.append("<rect width=\"420\" height=\"240\" fill=\"#f8fafc\"/>\n");
    std::snprintf(tmp, sizeof(tmp), "<text x=\"16\" y=\"24\" font-size=\"13\" font-family=\"monospace\" fill=\"#0f172a\">Agora #%05zu [radar_profile] %s</text>\n", idx, eco.name);
    buf.append(tmp);
    buf.append("<circle cx=\"210\" cy=\"130\" r=\"70\" fill=\"none\" stroke=\"#cbd5e1\" stroke-width=\"1\"/>\n");
    buf.append("<circle cx=\"210\" cy=\"130\" r=\"40\" fill=\"none\" stroke=\"#cbd5e1\" stroke-width=\"1\"/>\n");
    const double r1 = 30.0 + std::clamp(pol.mean_permit_compliance * 45.0, 5.0, 45.0);
    const double r2 = 25.0 + std::clamp(eco.traffic_mult * 25.0, 5.0, 45.0);
    const double r3 = 25.0 + std::clamp(eco.turnover_mult * 25.0, 5.0, 45.0);
    std::snprintf(tmp, sizeof(tmp), "<polygon points=\"210,%.1f %.1f,130 210,%.1f %.1f,130\" fill=\"#38bdf8\" fill-opacity=\"0.45\" stroke=\"#0284c7\" stroke-width=\"2\"/>\n", 130.0 - r1, 210.0 + r2, 130.0 + r3, 210.0 - r2);
    buf.append(tmp);
    buf.append("</svg>\n");
}

static void RenderWaterfall(std::size_t idx, const ScenarioRow& row, std::string& buf) {
    char tmp[512];
    buf.append("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420\" height=\"240\" viewBox=\"0 0 420 240\">\n");
    buf.append("<rect width=\"420\" height=\"240\" fill=\"#fffbeb\"/>\n");
    std::snprintf(tmp, sizeof(tmp), "<text x=\"16\" y=\"24\" font-size=\"13\" font-family=\"monospace\" fill=\"#451a03\">Agora #%05zu [waterfall_balance] sc=%zu</text>\n", idx, row.scenario_id);
    buf.append(tmp);
    const int xs[4] = {45, 125, 205, 285};
    const int ys[4] = {50, 70, 95, 110};
    const int hs[4] = {120, 50, 45, 60};
    const char* cols[4] = {"#059669", "#0284c7", "#d97706", "#4f46e5"};
    for (int k = 0; k < 4; ++k) {
        std::snprintf(tmp, sizeof(tmp), "<rect x=\"%d\" y=\"%d\" width=\"52\" height=\"%d\" fill=\"%s\"/>\n", xs[k], ys[k], hs[k], cols[k]);
        buf.append(tmp);
    }
    buf.append("<line x1=\"24\" y1=\"190\" x2=\"396\" y2=\"190\" stroke=\"#78350f\" stroke-width=\"1.5\"/>\n</svg>\n");
}

std::pair<std::vector<std::string>, std::string> GenerateSvgs(
    const std::string& out_dir,
    const std::vector<ScenarioRow>& rows,
    const std::vector<PolicyCrnSummary>& policies,
    const std::vector<EcosystemBenchmark>& ecos,
    std::size_t target_count
) {
    const std::string svgs_dir = out_dir + "/svgs";
    std::filesystem::create_directories(svgs_dir);

    std::vector<std::string> names;
    names.reserve(target_count);
    std::string buf;
    buf.reserve(2048);
    Fnv1a svg_hasher;
    char fname[64];

    for (std::size_t idx = 0; idx < target_count; ++idx) {
        std::snprintf(fname, sizeof(fname), "fig_%05zu.svg", idx);
        const std::string name(fname);
        const auto& pol = policies[idx % policies.size()];
        const auto& eco = ecos[idx % ecos.size()];
        const auto& row = rows[idx % rows.size()];

        buf.clear();
        switch (idx % 6) {
            case 0: RenderBar(idx, pol, eco, buf); break;
            case 1: RenderLine(idx, pol, row, buf); break;
            case 2: RenderScatter(idx, row, eco, buf); break;
            case 3: RenderHeatmap(idx, row, eco, buf); break;
            case 4: RenderRadar(idx, pol, eco, buf); break;
            default: RenderWaterfall(idx, row, buf); break;
        }
        (void)kChartTypes[idx % 6];

        svg_hasher.UpdateString(buf);
        std::ofstream out(svgs_dir + "/" + name, std::ios::binary);
        out.write(buf.data(), static_cast<std::streamsize>(buf.size()));
        names.push_back(name);
    }
    return {names, svg_hasher.Hex()};
}

} // namespace agora
