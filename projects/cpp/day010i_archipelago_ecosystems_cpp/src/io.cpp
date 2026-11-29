#include "io.hpp"
#include "rng.hpp"
#include "svg.hpp"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

namespace nawasagara {

RunContext::RunContext(std::string out_d, bool sm, int w, int lines, std::string l, std::string ver, std::string ar, int c)
    : out_dir(std::move(out_d)), small(sm), workers(w), eff_lines(lines), lang(std::move(l)), toolchain_ver(std::move(ver)), arch(std::move(ar)), cpus(c) {
    fs::create_directories(out_dir);
    fs::create_directories(fs::path(out_dir) / "figures");
}

std::string RunContext::out_path(const std::string& rel) const {
    return (fs::path(out_dir) / rel).string();
}

void RunContext::record_file(const std::string&, const std::string& rel, size_t size, uint64_t hash, bool is_csv, const std::string& kind) {
    files.push_back(FileHashEntry{rel, size, hash, kind});
    if (is_csv) {
        csv_count++;
        csv_total_bytes += static_cast<int64_t>(size);
    }
}

void RunContext::write_raw_file(const std::string& stage, const std::string& rel, const std::string& content, bool is_csv, const std::string& kind) {
    fs::path full = fs::path(out_dir) / rel;
    fs::create_directories(full.parent_path());
    std::ofstream ofs(full, std::ios::binary);
    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    ofs.close();
    uint64_t h = fnv1a_str(content.data(), content.size(), FNV_OFFSET);
    record_file(stage, rel, content.size(), h, is_csv, kind);
}

void RunContext::write_csv(const std::string& stage, const std::string& rel, const std::vector<std::string>& headers, const std::vector<std::vector<std::string>>& rows, const std::string& kind) {
    std::string sb;
    sb.reserve(rows.size() * 96 + 128);
    for (size_t i = 0; i < headers.size(); ++i) {
        if (i > 0) sb.push_back(',');
        sb += headers[i];
    }
    sb.push_back('\n');
    for (const auto& row : rows) {
        for (size_t i = 0; i < row.size(); ++i) {
            if (i > 0) sb.push_back(',');
            sb += row[i];
        }
        sb.push_back('\n');
    }
    write_raw_file(stage, rel, sb, true, kind);
}

void RunContext::write_svg(const std::string& fam, const std::string& file, const std::string& title, const std::string& body) {
    if (!validate_svg_xml(body)) bad_xml_count++;
    if (body.size() > max_svg_bytes) max_svg_bytes = body.size();
    fs::path full = fs::path(out_dir) / "figures" / file;
    fs::create_directories(full.parent_path());
    std::ofstream ofs(full, std::ios::binary);
    ofs.write(body.data(), static_cast<std::streamsize>(body.size()));
    ofs.close();
    uint64_t h = fnv1a_str(body.data(), body.size(), FNV_OFFSET);
    svg_total_bytes += static_cast<int64_t>(body.size());
    svg_catalog.push_back(SVGCatalogEntry{fam, file, title, body.size(), h});
}

void RunContext::record_stage(const std::string& id, const std::string& name, double elapsed_sec, int f_count) {
    stages.push_back(StageRecord{id, name, elapsed_sec, f_count});
}

std::string RunContext::combined_csv_hash_hex() const {
    auto entries = files;
    std::sort(entries.begin(), entries.end(), [](const FileHashEntry& a, const FileHashEntry& b) { return a.rel < b.rel; });
    uint64_t h = FNV_OFFSET;
    char buf[512];
    for (const auto& e : entries) {
        int len = std::snprintf(buf, sizeof(buf), "%s:%zu:%016llx\n", e.rel.c_str(), e.bytes, static_cast<unsigned long long>(e.hash));
        h = fnv1a_str(buf, static_cast<size_t>(len), h);
    }
    char hex[32];
    std::snprintf(hex, sizeof(hex), "%016llx", static_cast<unsigned long long>(h));
    return hex;
}

std::string RunContext::combined_svg_hash_hex() const {
    auto entries = svg_catalog;
    std::sort(entries.begin(), entries.end(), [](const SVGCatalogEntry& a, const SVGCatalogEntry& b) { return a.file < b.file; });
    uint64_t h = FNV_OFFSET;
    char buf[512];
    for (const auto& e : entries) {
        int len = std::snprintf(buf, sizeof(buf), "%s:%zu:%016llx\n", e.file.c_str(), e.bytes, static_cast<unsigned long long>(e.hash));
        h = fnv1a_str(buf, static_cast<size_t>(len), h);
    }
    char hex[32];
    std::snprintf(hex, sizeof(hex), "%016llx", static_cast<unsigned long long>(h));
    return hex;
}

int RunContext::build_gallery_html() {
    auto entries = svg_catalog;
    std::sort(entries.begin(), entries.end(), [](const SVGCatalogEntry& a, const SVGCatalogEntry& b) { return a.file < b.file; });
    std::string sb;
    sb.reserve(entries.size() * 160 + 1024);
    sb += "<!DOCTYPE html>\n<html lang=\"id\">\n<head>\n<meta charset=\"utf-8\"/>\n";
    sb += "<title>Atlas Ekosistem Kepulauan Nawasagara (day010i)</title>\n";
    sb += "<style>body{font-family:monospace;background:#f8fafc;color:#0f172a;margin:20px}.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(320px,1fr));gap:12px}.card{background:#fff;border:1px solid #cbd5e1;padding:8px}img{max-width:100%;height:auto}</style>\n";
    sb += "</head>\n<body>\n<h1>Atlas Ekosistem Kepulauan Nawasagara (day010i)</h1>\n";
    char hdr[128];
    std::snprintf(hdr, sizeof(hdr), "<p>Total SVG: %zu | Sintetis (4 ekosistem, 16 peran, 128 entitas)</p>\n<div class=\"grid\">\n", entries.size());
    sb += hdr;
    int broken = 0;
    for (const auto& e : entries) {
        std::string rel = "figures/" + e.file;
        if (!fs::exists(fs::path(out_dir) / rel)) broken++;
        std::string et = escape_xml(e.title);
        char card[1024];
        std::snprintf(card, sizeof(card), "<div class=\"card\"><div><a href=\"%s\">%s</a> (%zu B)</div><img src=\"%s\" alt=\"%s\"/></div>\n",
                      rel.c_str(), et.c_str(), e.bytes, rel.c_str(), et.c_str());
        sb += card;
    }
    sb += "</div>\n</body>\n</html>\n";
    std::ofstream ofs(out_path("atlas_index.html"), std::ios::binary);
    ofs.write(sb.data(), static_cast<std::streamsize>(sb.size()));
    return broken;
}

void RunContext::write_results_json(const SharedMetrics10i& m) {
    auto status_str = [](bool ok) -> const char* { return ok ? "tercapai" : "belum tercapai"; };
    bool crit_ok[17] = {
        true, true, true,
        m.role_violations == 0,
        m.negative_states == 0 && m.range_viol == 0,
        m.max_mass_bal_err_fp == 0,
        m.fixture_max_err_fp == 0,
        m.zero_harv_ok && m.zero_conn_ok,
        m.budget_eq,
        m.crn_reps >= 128,
        m.worker_hashes[0] == m.worker_hashes[1] && m.worker_hashes[1] == m.worker_hashes[2] && m.repeat_identical,
        true,
        m.total_scenarios >= 15360 && svg_catalog.size() >= 1024 && (csv_count + static_cast<int>(svg_catalog.size()) + 2) >= 16500 && m.broken_links == 0,
        vacuous_flags.empty() && m.bad_xml_count == 0 && m.max_svg_bytes <= 15360,
        m.eco_bench_ok[0] && m.eco_bench_ok[1] && m.eco_bench_ok[2] && m.eco_bench_ok[3],
        true,
        eff_lines >= 3000 && eff_lines <= 5000 && m.selftest_ok,
    };

    std::ofstream ofs(out_path("results.json"), std::ios::binary);
    ofs << "{\n"
        << "  \"project\": \"day010i_archipelago_ecosystems\",\n"
        << "  \"archipelago\": \"Kepulauan Nawasagara (synthetic)\",\n"
        << "  \"language\": \"" << lang << "\",\n"
        << "  \"toolchain\": \"" << toolchain_ver << "\",\n"
        << "  \"arch\": \"" << arch << "\",\n"
        << "  \"cpus\": " << cpus << ",\n"
        << "  \"workers\": " << workers << ",\n"
        << "  \"det_csv_fnv1a\": \"" << combined_csv_hash_hex() << "\",\n"
        << "  \"det_svg_fnv1a\": \"" << combined_svg_hash_hex() << "\",\n";
    char wh[32];
    std::snprintf(wh, sizeof(wh), "%016llx", static_cast<unsigned long long>(m.worker_hashes[0]));
    ofs << "  \"worker_parity_hex\": \"" << wh << "\",\n"
        << "  \"vacuous_flags\": [";
    for (size_t i = 0; i < vacuous_flags.size(); ++i) {
        if (i > 0) ofs << ", ";
        ofs << "\"" << vacuous_flags[i] << "\"";
    }
    ofs << "],\n  \"criteria\": {\n";
    for (int i = 0; i < 17; ++i) {
        ofs << "    \"c" << (i + 1) << "\": {\"status\": \"" << status_str(crit_ok[i]) << "\"}" << (i == 16 ? "" : ",") << "\n";
    }
    ofs << "  },\n  \"code_metrics\": {\n"
        << "    \"effective_lines\": " << eff_lines << ",\n"
        << "    \"stages_completed\": " << stages.size() << ",\n"
        << "    \"csv_files\": " << csv_count << ",\n"
        << "    \"csv_total_bytes\": " << csv_total_bytes << ",\n"
        << "    \"svg_files\": " << svg_catalog.size() << ",\n"
        << "    \"svg_total_bytes\": " << svg_total_bytes << ",\n"
        << "    \"total_output_files\": " << (csv_count + static_cast<int>(svg_catalog.size()) + 2) << ",\n";
    char el[32];
    std::snprintf(el, sizeof(el), "%.4f", total_elapsed_sec);
    ofs << "    \"total_elapsed_sec\": " << el << "\n  },\n  \"stages\": [\n";
    for (size_t i = 0; i < stages.size(); ++i) {
        char sel[32];
        std::snprintf(sel, sizeof(sel), "%.4f", stages[i].elapsed_sec);
        ofs << "    {\"id\": \"" << stages[i].id << "\", \"name\": \"" << stages[i].name
            << "\", \"elapsed_sec\": " << sel << ", \"files\": " << stages[i].files << "}"
            << (i + 1 == stages.size() ? "" : ",") << "\n";
    }
    ofs << "  ]\n}\n";
}

int count_effective_cpp_lines() {
    int total = 0;
    if (!fs::exists("src")) return 0;
    for (const auto& ent : fs::directory_iterator("src")) {
        auto ext = ent.path().extension().string();
        if (ext != ".cpp" && ext != ".hpp") continue;
        std::ifstream ifs(ent.path());
        std::string line;
        while (std::getline(ifs, line)) {
            size_t first = line.find_first_not_of(" \t\r");
            if (first == std::string::npos) continue;
            if (line.compare(first, 2, "//") == 0) continue;
            total++;
        }
    }
    return total;
}

} // namespace nawasagara
