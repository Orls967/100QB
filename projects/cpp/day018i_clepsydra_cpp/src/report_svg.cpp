#include "report_svg.hpp"
#include "rng.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <thread>

namespace clepsydra {

static void render_svg(
    std::size_t idx,
    const std::vector<ScenarioRow>& rows,
    const std::vector<EcosystemBenchmark>& eco_profiles,
    std::string& buf) {

    buf.clear();
    const std::size_t ctype = idx % 6;
    const auto& r = rows[idx % std::max<std::size_t>(1, rows.size())];
    const auto& eco = eco_profiles[idx % eco_profiles.size()];

    char hdr[192];
    const int hn = std::snprintf(
        hdr, sizeof(hdr),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"240\" height=\"120\" viewBox=\"0 0 240 120\"><title>CL_%zu_%s</title>",
        idx, eco.name);
    buf.append(hdr, static_cast<std::size_t>(hn));

    char body[384];
    int bn = 0;
    switch (ctype) {
        case 0: {
            const int h1 = 15 + static_cast<int>((static_cast<std::size_t>(r.desalinated_water_unit) + idx) % 65);
            const int h2 = 15 + static_cast<int>((static_cast<std::size_t>(r.recycled_water_unit) + idx * 3) % 65);
            const int h3 = 15 + static_cast<int>((static_cast<std::size_t>(r.unmet_demand_unit) + idx * 7) % 65);
            bn = std::snprintf(
                body, sizeof(body),
                "<rect x=\"20\" y=\"%d\" width=\"40\" height=\"%d\" fill=\"#2b6cb0\"/><rect x=\"85\" y=\"%d\" width=\"40\" height=\"%d\" fill=\"#319795\"/><rect x=\"150\" y=\"%d\" width=\"40\" height=\"%d\" fill=\"#e53e3e\"/>",
                100 - h1, h1, 100 - h2, h2, 100 - h3, h3);
            break;
        }
        case 1: {
            const int y1 = 20 + static_cast<int>((idx * 11 + static_cast<std::size_t>(r.consumed_energy_unit)) % 70);
            const int y2 = 20 + static_cast<int>((idx * 17 + static_cast<std::size_t>(r.treatment_energy_unit)) % 70);
            const int y3 = 20 + static_cast<int>((idx * 23 + static_cast<std::size_t>(r.energy_cost_unit)) % 70);
            bn = std::snprintf(
                body, sizeof(body),
                "<polyline fill=\"none\" stroke=\"#1a365d\" stroke-width=\"2\" points=\"20,%d 110,%d 210,%d\"/><circle cx=\"20\" cy=\"%d\" r=\"3\" fill=\"#dd6b20\"/><circle cx=\"110\" cy=\"%d\" r=\"3\" fill=\"#dd6b20\"/><circle cx=\"210\" cy=\"%d\" r=\"3\" fill=\"#dd6b20\"/>",
                y1, y2, y3, y1, y2, y3);
            break;
        }
        case 2: {
            const int d1 = 25 + static_cast<int>((static_cast<std::size_t>(r.brine_discharge_unit) + idx) % 60);
            bn = std::snprintf(
                body, sizeof(body),
                "<path d=\"M15,95 L80,%d L160,%d L225,95 Z\" fill=\"#63b3ed\" stroke=\"#2c5282\"/><rect x=\"15\" y=\"96\" width=\"210\" height=\"6\" fill=\"#4a5568\"/>",
                d1, 110 - d1);
            break;
        }
        case 3: {
            const int p1 = 20 + static_cast<int>((static_cast<std::size_t>(r.delivered_water_unit) + idx * 5) % 65);
            const int p2 = 20 + static_cast<int>((static_cast<std::size_t>(r.peak_demand_unit) + idx) % 65);
            bn = std::snprintf(
                body, sizeof(body),
                "<polygon points=\"25,100 95,%d 165,%d 215,100\" fill=\"#48bb78\" opacity=\"0.8\"/><line x1=\"20\" y1=\"100\" x2=\"220\" y2=\"100\" stroke=\"#2d3748\"/>",
                p1, p2);
            break;
        }
        case 4: {
            const int cx1 = 40 + static_cast<int>((idx * 13) % 150);
            const int cy1 = 25 + static_cast<int>((static_cast<std::size_t>(r.storage_utilization_ratio * 100.0) + idx) % 65);
            bn = std::snprintf(
                body, sizeof(body),
                "<line x1=\"20\" y1=\"100\" x2=\"220\" y2=\"100\" stroke=\"#718096\"/><circle cx=\"%d\" cy=\"%d\" r=\"7\" fill=\"#805ad5\"/><circle cx=\"%d\" cy=\"%d\" r=\"5\" fill=\"#38b2ac\"/>",
                cx1, cy1, 220 - (cx1 % 160), 105 - (cy1 % 60));
            break;
        }
        default: {
            const int rx = 25 + static_cast<int>(idx % 35);
            bn = std::snprintf(
                body, sizeof(body),
                "<ellipse cx=\"120\" cy=\"58\" rx=\"%d\" ry=\"26\" fill=\"#edf2f7\" stroke=\"#3182ce\"/><text x=\"65\" y=\"62\" font-size=\"10\" fill=\"#1a202c\">%s #%zu</text>",
                rx, eco.name, idx);
            break;
        }
    }
    buf.append(body, static_cast<std::size_t>(bn));
    buf.append("</svg>\n");
}

SvgReportSummary generate_all_svgs(
    const std::string& out_dir,
    std::size_t target_count,
    std::size_t workers,
    const std::vector<ScenarioRow>& rows,
    const std::vector<EcosystemBenchmark>& eco_profiles) {

    const std::size_t w = std::max<std::size_t>(1, std::min(workers, std::max<std::size_t>(1, target_count)));
    const std::size_t chunk = (target_count + w - 1) / w;

    struct WorkerSvgRes {
        std::vector<std::uint64_t> hashes;
        std::vector<std::size_t> sizes;
    };
    std::vector<WorkerSvgRes> wres(w);
    std::vector<std::thread> threads;
    threads.reserve(w);

    for (std::size_t wi = 0; wi < w; ++wi) {
        threads.emplace_back([&, wi]() {
            const std::size_t start = wi * chunk;
            const std::size_t end = std::min(target_count, (wi + 1) * chunk);
            if (start >= end) return;
            wres[wi].hashes.reserve(end - start);
            wres[wi].sizes.reserve(end - start);
            std::string buf;
            buf.reserve(512);
            for (std::size_t idx = start; idx < end; ++idx) {
                render_svg(idx, rows, eco_profiles, buf);
                Fnv1a h;
                h.update_str(buf);
                wres[wi].hashes.push_back(h.state);
                wres[wi].sizes.push_back(buf.size());

                char fpath[256];
                std::snprintf(fpath, sizeof(fpath), "%s/svgs/fig_%05zu.svg", out_dir.c_str(), idx);
                std::ofstream ofs(fpath, std::ios::binary);
                ofs.write(buf.data(), static_cast<std::streamsize>(buf.size()));
            }
        });
    }
    for (auto& t : threads) t.join();

    std::vector<std::uint64_t> all_h;
    std::vector<std::size_t> all_s;
    all_h.reserve(target_count);
    all_s.reserve(target_count);
    Fnv1a det_h;
    for (const auto& wr : wres) {
        for (std::uint64_t hv : wr.hashes) {
            det_h.update_u64(hv);
            all_h.push_back(hv);
        }
        all_s.insert(all_s.end(), wr.sizes.begin(), wr.sizes.end());
    }

    std::sort(all_s.begin(), all_s.end());
    std::sort(all_h.begin(), all_h.end());
    all_h.erase(std::unique(all_h.begin(), all_h.end()), all_h.end());

    SvgReportSummary sum;
    sum.count = target_count;
    sum.chart_types = 6;
    sum.min_bytes = all_s.empty() ? 0 : all_s.front();
    sum.med_bytes = all_s.empty() ? 0 : all_s[all_s.size() / 2];
    sum.max_bytes = all_s.empty() ? 0 : all_s.back();
    sum.unique_hashes = all_h.size();
    sum.det_svg_fnv1a = det_h.hex();
    return sum;
}

} // namespace clepsydra
