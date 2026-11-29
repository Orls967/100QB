#include "io.hpp"
#include "rng.hpp"
#include "svg.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace fed {

RunContext::RunContext(
    std::string out_dir_,
    bool small_,
    int workers_,
    int effective_lines_,
    std::string lang_,
    std::string toolchain_,
    std::string arch_,
    int cpus_)
    : out_dir(std::move(out_dir_)),
      small(small_),
      workers(workers_),
      effective_lines(effective_lines_),
      lang(std::move(lang_)),
      toolchain(std::move(toolchain_)),
      arch(std::move(arch_)),
      cpus(cpus_),
      csv_hash(FNV_OFFSET),
      svg_hash(FNV_OFFSET) {}

void RunContext::ensure_dirs() {
    fs::create_directories(out_dir);
    fs::create_directories(out_dir + "/scenarios");
    fs::create_directories(out_dir + "/traces");
    fs::create_directories(out_dir + "/figures");
    fs::create_directories(out_dir + "/ecosystems");
}

void RunContext::write_csv(const std::string& rel_path, const std::string& content, bool track_det) {
    fs::path p = fs::path(out_dir) / rel_path;
    fs::create_directories(p.parent_path());
    std::ofstream ofs(p, std::ios::binary);
    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    csv_count += 1;
    csv_bytes += content.size();
    if (track_det) {
        csv_hash = fnv1a_str(rel_path, csv_hash);
        csv_hash = fnv1a_str(content, csv_hash);
    }
}

void RunContext::write_svg(const std::string& rel_path, const std::string& title, const std::string& category, const std::string& xml) {
    if (!validate_svg_xml(xml)) {
        bad_svg_count += 1;
    }
    if (xml.size() > max_svg_bytes) {
        max_svg_bytes = xml.size();
    }
    fs::path p = fs::path(out_dir) / rel_path;
    fs::create_directories(p.parent_path());
    std::ofstream ofs(p, std::ios::binary);
    ofs.write(xml.data(), static_cast<std::streamsize>(xml.size()));
    svg_bytes += xml.size();
    svg_hash = fnv1a_str(rel_path, svg_hash);
    svg_hash = fnv1a_str(xml, svg_hash);
    svg_catalog.push_back({rel_path, title, category, xml.size()});
}

void RunContext::write_text(const std::string& rel_path, const std::string& content) {
    fs::path p = fs::path(out_dir) / rel_path;
    fs::create_directories(p.parent_path());
    std::ofstream ofs(p, std::ios::binary);
    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    other_files += 1;
}

void RunContext::add_stage(const std::string& id, const std::string& name, double elapsed_sec, int files) {
    stages.push_back({id, name, elapsed_sec, files});
}

std::string RunContext::combined_csv_hash_hex() const { return hex_u64(csv_hash); }
std::string RunContext::combined_svg_hash_hex() const { return hex_u64(svg_hash); }

std::string RunContext::worker_parity_hex(const std::array<uint64_t, 3>& wh) const {
    if (wh[0] == wh[1] && wh[1] == wh[2]) return hex_u64(wh[0]);
    return "MISMATCH";
}

void RunContext::write_results_json(const SharedMetrics11a& m) {
    std::ostringstream os;
    int total_files = csv_count + static_cast<int>(svg_catalog.size()) + other_files + 1; // +1 results.json
    os << "{\n"
       << "  \"project\": \"day011a_software_security_federation_cpp\",\n"
       << "  \"language\": \"" << lang << "\",\n"
       << "  \"toolchain\": \"" << toolchain << "\",\n"
       << "  \"arch\": \"" << arch << "\",\n"
       << "  \"cpus\": " << cpus << ",\n"
       << "  \"workers\": " << workers << ",\n"
       << "  \"scale\": \"" << (small ? "small" : "full") << "\",\n"
       << "  \"entities\": " << NUM_ENTITIES << ",\n"
       << "  \"roles\": " << NUM_ROLES << ",\n"
       << "  \"ecosystems\": " << NUM_ECOSYSTEMS << ",\n"
       << "  \"steps_per_scenario\": " << NUM_STEPS << ",\n"
       << "  \"directed_pairs_per_scenario\": " << DIRECTED_PAIRS << ",\n"
       << "  \"scenarios\": " << m.total_scenarios << ",\n"
       << "  \"all_pairs_failures\": " << m.all_pairs_failures << ",\n"
       << "  \"det_csv_fnv1a\": \"" << combined_csv_hash_hex() << "\",\n"
       << "  \"det_svg_fnv1a\": \"" << combined_svg_hash_hex() << "\",\n"
       << "  \"worker_parity_hex\": \"" << worker_parity_hex(m.worker_hashes) << "\",\n"
       << "  \"vacuous_flags\": [";
    for (size_t i = 0; i < vacuous_flags.size(); ++i) {
        if (i > 0) os << ", ";
        os << "\"" << vacuous_flags[i] << "\"";
    }
    os << "],\n  \"criteria\": {\n";
    for (size_t i = 0; i < criteria.size(); ++i) {
        os << "    \"" << criteria[i].id << "\": {\"status\": \"" << criteria[i].status << "\"}"
           << (i + 1 < criteria.size() ? "," : "") << "\n";
    }
    os << "  },\n"
       << "  \"code_metrics\": {\n"
       << "    \"effective_lines\": " << effective_lines << ",\n"
       << "    \"stages_completed\": " << stages.size() << ",\n"
       << "    \"csv_files\": " << csv_count << ",\n"
       << "    \"csv_total_bytes\": " << csv_bytes << ",\n"
       << "    \"svg_files\": " << svg_catalog.size() << ",\n"
       << "    \"svg_total_bytes\": " << svg_bytes << ",\n"
       << "    \"max_svg_bytes\": " << max_svg_bytes << ",\n"
       << "    \"total_output_files\": " << total_files << ",\n"
       << "    \"total_elapsed_sec\": " << total_elapsed_sec << "\n"
       << "  },\n  \"stages\": [\n";
    for (size_t i = 0; i < stages.size(); ++i) {
        os << "    {\"id\": \"" << stages[i].id << "\", \"name\": \"" << stages[i].name
           << "\", \"elapsed_sec\": " << stages[i].elapsed_sec << ", \"files\": " << stages[i].files << "}"
           << (i + 1 < stages.size() ? "," : "") << "\n";
    }
    os << "  ]\n}\n";
    fs::path p = fs::path(out_dir) / "results.json";
    std::ofstream ofs(p, std::ios::binary);
    std::string s = os.str();
    ofs.write(s.data(), static_cast<std::streamsize>(s.size()));
}

int count_effective_cpp_lines() {
    int count = 0;
    for (const char* dir : {"src", "tests"}) {
        if (!fs::exists(dir)) continue;
        for (const auto& entry : fs::directory_iterator(dir)) {
            if (!entry.is_regular_file()) continue;
            auto ext = entry.path().extension().string();
            if (ext != ".cpp" && ext != ".hpp") continue;
            std::ifstream ifs(entry.path());
            std::string line;
            while (std::getline(ifs, line)) {
                size_t first = line.find_first_not_of(" \t\r\n");
                if (first == std::string::npos) continue;
                if (line.compare(first, 2, "//") == 0) continue;
                count += 1;
            }
        }
    }
    return count;
}

} // namespace fed
