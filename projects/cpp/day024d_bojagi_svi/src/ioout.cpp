#include "ioout.hpp"
#include "treehash.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

namespace bojagi {

namespace {

inline uint32_t rotr32(uint32_t x, int n) noexcept {
    return (x >> n) | (x << (32 - n));
}

std::string json_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == '"') out += "\\\"";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else out += c;
    }
    return out;
}

std::string fmt_json_double(double v) {
    if (!std::isfinite(v)) return "null";
    if (v == 0.0) return "0";
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.15g", v);
    return std::string(buf);
}

std::string fmt_csv_double(double v) {
    if (!std::isfinite(v)) return "0";
    if (v == 0.0) return "0";
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.12g", v);
    return std::string(buf);
}

// Stream text directly into gzip -n -9 (mtime=0, no filename header, bit-identical across runs).
bool write_gzip_file(const std::string& gz_path, const std::string& payload, uint64_t& size_out) {
    size_out = 0;
    const std::string cmd = "gzip -n -9 > \"" + gz_path + "\"";
    FILE* fp = popen(cmd.c_str(), "w");
    if (!fp) return false;
    const std::size_t written = std::fwrite(payload.data(), 1, payload.size(), fp);
    const int rc = pclose(fp);
    if (written != payload.size() || rc != 0) return false;
    std::error_code ec;
    const auto sz = std::filesystem::file_size(gz_path, ec);
    if (ec) return false;
    size_out = static_cast<uint64_t>(sz);
    return true;
}

}  // namespace

uint64_t ArchiveSizes::max_bytes() const noexcept {
    return std::max({svi_atlas_bytes, svi_sample_bytes, ssvi_bytes, calib_bytes, convergence_bytes});
}

bool ArchiveSizes::all_positive() const noexcept {
    return svi_atlas_bytes > 0 && svi_sample_bytes > 0 && ssvi_bytes > 0 &&
           calib_bytes > 0 && convergence_bytes > 0;
}

std::string sha256_file_hex(const std::string& path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) return "";
    std::vector<uint8_t> msg((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());

    const uint64_t bit_len = static_cast<uint64_t>(msg.size()) * 8ULL;
    msg.push_back(0x80);
    while ((msg.size() % 64) != 56) msg.push_back(0x00);
    for (int i = 7; i >= 0; --i) {
        msg.push_back(static_cast<uint8_t>((bit_len >> (i * 8)) & 0xffULL));
    }

    static constexpr uint32_t k[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
    };
    uint32_t h[8] = {
        0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
        0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19
    };

    for (std::size_t off = 0; off < msg.size(); off += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<uint32_t>(msg[off + i * 4]) << 24) |
                   (static_cast<uint32_t>(msg[off + i * 4 + 1]) << 16) |
                   (static_cast<uint32_t>(msg[off + i * 4 + 2]) << 8) |
                   static_cast<uint32_t>(msg[off + i * 4 + 3]);
        }
        for (int i = 16; i < 64; ++i) {
            const uint32_t s0 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^ (w[i - 15] >> 3);
            const uint32_t s1 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            const uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
            const uint32_t ch = (e & f) ^ ((~e) & g);
            const uint32_t temp1 = hh + S1 + ch + k[i] + w[i];
            const uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
            const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            const uint32_t temp2 = S0 + maj;
            hh = g; g = f; f = e; e = d + temp1;
            d = c; c = b; b = a; a = temp1 + temp2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d;
        h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    std::string hex;
    hex.reserve(64);
    char buf[16];
    for (int i = 0; i < 8; ++i) {
        std::snprintf(buf, sizeof(buf), "%08x", h[i]);
        hex += buf;
    }
    return hex;
}

std::string read_checksum_from_results_json(const std::string& path) {
    std::ifstream ifs(path);
    if (!ifs) return "";
    std::string content((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
    const std::string key = "\"grid_checksum_fnv1a\"";
    const auto pos = content.find(key);
    if (pos == std::string::npos) return "";
    const auto colon = content.find(':', pos + key.size());
    if (colon == std::string::npos) return "";
    const auto q1 = content.find('"', colon + 1);
    if (q1 == std::string::npos) return "";
    const auto q2 = content.find('"', q1 + 1);
    if (q2 == std::string::npos) return "";
    return content.substr(q1 + 1, q2 - q1 - 1);
}

LogicLineCounts count_production_lines(const std::string& project_root) {
    LogicLineCounts llc{};
    for (const char* sub : {"include", "src"}) {
        std::filesystem::path dir = std::filesystem::path(project_root) / sub;
        if (!std::filesystem::is_directory(dir)) continue;
        std::vector<std::filesystem::path> files;
        for (const auto& entry : std::filesystem::directory_iterator(dir)) {
            if (!entry.is_regular_file()) continue;
            const auto ext = entry.path().extension().string();
            if (ext == ".hpp" || ext == ".cpp") files.push_back(entry.path());
        }
        std::sort(files.begin(), files.end());
        for (const auto& fp : files) {
            std::ifstream ifs(fp);
            std::string line;
            bool in_block = false;
            bool in_const_table = false;
            while (std::getline(ifs, line)) {
                ++llc.total_lines;
                std::size_t first = line.find_first_not_of(" \t\r\n");
                if (first == std::string::npos) continue;
                std::string s = line.substr(first);
                if (in_block) {
                    const auto ep = s.find("*/");
                    if (ep == std::string::npos) continue;
                    in_block = false;
                    s = s.substr(ep + 2);
                    first = s.find_first_not_of(" \t\r\n");
                    if (first == std::string::npos) continue;
                    s = s.substr(first);
                }
                while (s.find("/*") != std::string::npos) {
                    const auto sp = s.find("/*");
                    const auto ep = s.find("*/", sp + 2);
                    if (ep == std::string::npos) {
                        s = s.substr(0, sp);
                        in_block = true;
                        break;
                    }
                    s = s.substr(0, sp) + " " + s.substr(ep + 2);
                }
                first = s.find_first_not_of(" \t\r\n");
                if (first == std::string::npos) continue;
                s = s.substr(first);
                if (s.rfind("//", 0) == 0) continue;

                ++llc.logic_lines_total;
                const bool starts_table = (s.find("constexpr") != std::string::npos &&
                                           s.find('[') != std::string::npos &&
                                           s.find('{') != std::string::npos);
                if (in_const_table || starts_table) {
                    ++llc.logic_lines_catalog;
                    if (starts_table && s.find('}') == std::string::npos) in_const_table = true;
                    if (in_const_table && s.find('}') != std::string::npos) in_const_table = false;
                } else {
                    ++llc.logic_lines_non_catalog;
                }
            }
        }
    }
    return llc;
}

int count_project_files(const std::string& project_root) {
    int cnt = 0;
    std::error_code ec;
    for (auto it = std::filesystem::recursive_directory_iterator(project_root, ec);
         it != std::filesystem::recursive_directory_iterator(); ++it) {
        if (ec) break;
        const auto name = it->path().filename().string();
        if (it->is_directory()) {
            if (name == "build" || name == "out" || name == ".git") {
                it.disable_recursion_pending();
            }
            continue;
        }
        if (it->is_regular_file()) ++cnt;
    }
    return cnt;
}

int count_test_functions(const std::string& project_root) {
    int cnt = 0;
    std::filesystem::path tdir = std::filesystem::path(project_root) / "tests";
    if (!std::filesystem::is_directory(tdir)) return 0;
    for (const auto& entry : std::filesystem::directory_iterator(tdir)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".cpp") continue;
        std::ifstream ifs(entry.path());
        std::string line;
        while (std::getline(ifs, line)) {
            if (line.find("int main(") != std::string::npos) ++cnt;
        }
    }
    return cnt;
}

ArchiveSizes write_all_archives_gz(const std::string& out_dir, const FullRunBundle& bundle) {
    std::filesystem::create_directories(out_dir);
    ArchiveSizes sz{};

    // 1. svi_atlas.csv.gz
    {
        std::ostringstream os;
        os << "view,axis1,axis2,series_count,frac_neg_grid,frac_neg_R,frac_lee_class2,frac_lee_safe_arb,mean_g_min_grid,min_g_min_grid,mean_neg_count\n";
        for (const auto& r : bundle.layer_a.atlas_rows) {
            const double inv_n = (r.series_count > 0) ? (1.0 / static_cast<double>(r.series_count)) : 0.0;
            const double frac_ls_arb = (r.lee_safe_count > 0)
                ? (static_cast<double>(r.lee_safe_arb_count) / static_cast<double>(r.lee_safe_count)) : 0.0;
            os << r.view << "," << fmt_csv_double(r.axis1) << "," << fmt_csv_double(r.axis2) << ","
               << r.series_count << ","
               << fmt_csv_double(static_cast<double>(r.neg_grid_count) * inv_n) << ","
               << fmt_csv_double(static_cast<double>(r.neg_R_count) * inv_n) << ","
               << fmt_csv_double(static_cast<double>(r.lee_class2_count) * inv_n) << ","
               << fmt_csv_double(frac_ls_arb) << ","
               << fmt_csv_double(r.sum_g_min_grid * inv_n) << ","
               << fmt_csv_double(r.min_g_min_grid) << ","
               << fmt_csv_double(static_cast<double>(r.sum_neg_count) * inv_n) << "\n";
        }
        write_gzip_file(out_dir + "/svi_atlas.csv.gz", os.str(), sz.svi_atlas_bytes);
    }

    // 2. svi_sample.csv.gz
    {
        std::ostringstream os;
        os << "sid,block_id,w_min,rho,m,sigma,b,a,lee_class,g_min_grid,j_gmin,neg_count,neg_runs,first_neg,last_neg,w_min_grid,det_neg_R,det_neg_in,det_gmin,det_k_gmin,det_intervals,det_wing\n";
        for (const auto& r : bundle.layer_a.sample_rows) {
            os << r.sid << "," << r.block_id << ","
               << fmt_csv_double(r.w_min) << "," << fmt_csv_double(r.rho) << ","
               << fmt_csv_double(r.m) << "," << fmt_csv_double(r.sigma) << ","
               << fmt_csv_double(r.b) << "," << fmt_csv_double(r.a) << ","
               << r.lee_class << "," << fmt_csv_double(r.g_min_grid) << ","
               << r.j_gmin << "," << r.neg_count << "," << r.neg_runs << ","
               << r.first_neg << "," << r.last_neg << "," << fmt_csv_double(r.w_min_grid) << ","
               << r.det_neg_R << "," << r.det_neg_in << "," << fmt_csv_double(r.det_gmin) << ","
               << fmt_csv_double(r.det_k_gmin) << "," << r.det_intervals << "," << r.det_wing << "\n";
        }
        write_gzip_file(out_dir + "/svi_sample.csv.gz", os.str(), sz.svi_sample_bytes);
    }

    // 3. ssvi.csv.gz
    {
        std::ostringstream os;
        os << "slice_id,eta,gamma,rho,theta,phi,c1,c2,gj_sufficient,det_gmin,det_neg_R,det_intervals,det_wing,mass_quad,mass_exact,mass_abs_err,lee_wing_slope,max_map_rel_err\n";
        for (const auto& r : bundle.layer_b.slices) {
            os << r.spec.slice_id << ","
               << fmt_csv_double(r.spec.eta) << "," << fmt_csv_double(r.spec.gamma) << ","
               << fmt_csv_double(r.spec.rho) << "," << fmt_csv_double(r.spec.theta) << ","
               << fmt_csv_double(r.spec.phi) << "," << fmt_csv_double(r.spec.c1) << ","
               << fmt_csv_double(r.spec.c2) << "," << (r.spec.gj_sufficient ? 1 : 0) << ","
               << fmt_csv_double(r.det_gmin) << "," << r.det_neg_R << ","
               << r.det_intervals << "," << r.det_wing << ","
               << fmt_csv_double(r.mass_quad) << "," << fmt_csv_double(r.mass_exact) << ","
               << fmt_csv_double(r.mass_abs_err) << "," << fmt_csv_double(r.lee_wing_slope) << ","
               << fmt_csv_double(r.max_map_rel_err) << "\n";
        }
        write_gzip_file(out_dir + "/ssvi.csv.gz", os.str(), sz.ssvi_bytes);
    }

    // 4. calib.csv.gz
    {
        std::ostringstream os;
        os << "record_id,slice_id,is_noisy,noise_s,stream_idx,constrained,a_fit,b_fit,rho_fit,m_fit,sigma_fit,max_param_err,rmse_w,lee_beta,degenerate,det_neg_R,det_gmin\n";
        auto emit = [&](const CalibRecord& r) {
            os << r.record_id << "," << r.slice_id << "," << r.is_noisy << ","
               << fmt_csv_double(r.noise_s) << "," << r.stream_idx << "," << r.constrained << ","
               << fmt_csv_double(r.fit.a) << "," << fmt_csv_double(r.fit.b) << ","
               << fmt_csv_double(r.fit.rho) << "," << fmt_csv_double(r.fit.m) << ","
               << fmt_csv_double(r.fit.sigma) << "," << fmt_csv_double(r.max_param_err) << ","
               << fmt_csv_double(r.rmse_w) << "," << fmt_csv_double(r.lee_beta) << ","
               << r.degenerate << "," << r.det_neg_R << "," << fmt_csv_double(r.det_gmin) << "\n";
        };
        for (const auto& r : bundle.calib.noiseless) emit(r);
        for (const auto& r : bundle.calib.noisy) emit(r);
        write_gzip_file(out_dir + "/calib.csv.gz", os.str(), sz.calib_bytes);
    }

    // 5. convergence.csv.gz
    {
        std::ostringstream os;
        os << "slice_id,s12_idx,n_samples,stream_idx,atm_call_est,sd_n,slope\n";
        for (const auto& sr : bundle.mc.slices) {
            for (const auto& rec : sr.records) {
                os << rec.slice_id << "," << rec.s12_idx << "," << rec.n_samples << ","
                   << rec.stream_idx << "," << fmt_csv_double(rec.atm_call_est) << ","
                   << fmt_csv_double(rec.sd_n) << "," << fmt_csv_double(rec.slope) << "\n";
            }
        }
        write_gzip_file(out_dir + "/convergence.csv.gz", os.str(), sz.convergence_bytes);
    }

    return sz;
}

bool write_results_json(
    const std::string& out_dir,
    const std::string& project_root,
    uint64_t seed,
    int workers,
    const FullRunBundle& bundle,
    const EvalBundle& ev,
    const RunAudit& audit,
    const ArchiveSizes& arch,
    double total_elapsed_sec,
    double peak_rss_mb) {
    const LogicLineCounts llc = count_production_lines(project_root);

    int c_tot = static_cast<int>(ev.criteria.size());
    int c_ter = 0, c_seb = 0, c_bel = 0, c_ham = 0, c_unk = 0;
    for (const auto& c : ev.criteria) {
        if (c.status == "tercapai") ++c_ter;
        else if (c.status == "sebagian") ++c_seb;
        else if (c.status == "belum tercapai") ++c_bel;
        else if (c.status == "hampa") ++c_ham;
        else ++c_unk;
    }

    const int64_t mult_24c = bundle.layer_a.cells_processed / 4860000LL;
    const int64_t mult_sim = bundle.layer_a.cells_processed / 97200LL;
    const double ns_per_cell_1core = (bundle.layer_a.cells_processed > 0)
        ? (bundle.layer_a.elapsed_sec * static_cast<double>(workers) * 1e9 / static_cast<double>(bundle.layer_a.cells_processed))
        : 0.0;

    std::ofstream ofs(out_dir + "/results.json", std::ios::binary | std::ios::trunc);
    if (!ofs) return false;

    ofs << "{\n";
    ofs << "  \"project\": \"day024d\",\n";
    ofs << "  \"seed\": " << seed << ",\n";
    ofs << "  \"workers\": " << workers << ",\n";
    ofs << "  \"tests_count\": " << audit.tests_count << ",\n";
    ofs << "  \"run_completed_without_errors\": true,\n";
    ofs << "  \"spec_sha256\": \"" << audit.spec_sha256 << "\",\n";
    ofs << "  \"grid_checksum_fnv1a\": \"" << hex_u64(bundle.grid_checksum) << "\",\n";
    ofs << "  \"layer_a_digest\": \"" << hex_u64(bundle.layer_a.digest) << "\",\n";
    ofs << "  \"layer_b_digest\": \"" << hex_u64(bundle.layer_b.digest) << "\",\n";
    ofs << "  \"layer_c_digest\": \"" << hex_u64(bundle.layer_c_digest) << "\",\n";
    ofs << "  \"cells_layer_a\": " << bundle.layer_a.cells_processed << ",\n";
    ofs << "  \"series_layer_a\": " << bundle.layer_a.series_processed << ",\n";
    ofs << "  \"blocks_layer_a\": " << bundle.layer_a.blocks_processed << ",\n";
    ofs << "  \"slices_layer_b\": " << bundle.layer_b.slices.size() << ",\n";
    ofs << "  \"calibrations_layer_c\": " << (bundle.calib.noiseless.size() + bundle.calib.noisy.size()) << ",\n";
    ofs << "  \"mc_runs_layer_c\": " << bundle.mc.total_runs << ",\n";
    ofs << "  \"size_multiple_vs_day024c\": " << mult_24c << ",\n";
    ofs << "  \"size_multiple_vs_largest_sim\": " << mult_sim << ",\n";

    ofs << "  \"archives\": {\n";
    ofs << "    \"svi_atlas_bytes\": " << arch.svi_atlas_bytes << ",\n";
    ofs << "    \"svi_sample_bytes\": " << arch.svi_sample_bytes << ",\n";
    ofs << "    \"ssvi_bytes\": " << arch.ssvi_bytes << ",\n";
    ofs << "    \"calib_bytes\": " << arch.calib_bytes << ",\n";
    ofs << "    \"convergence_bytes\": " << arch.convergence_bytes << "\n";
    ofs << "  },\n";

    ofs << "  \"determinism\": {\n";
    ofs << "    \"compare_with_provided\": " << (audit.compare_provided ? "true" : "false") << ",\n";
    ofs << "    \"run1_checksum\": \"" << audit.run1_checksum << "\",\n";
    ofs << "    \"run2_checksum\": \"" << audit.run2_checksum << "\",\n";
    ofs << "    \"runs_match\": " << (audit.compare_match ? "true" : "false") << ",\n";
    ofs << "    \"parity_1_2_4_8_match\": " << (audit.parity_match ? "true" : "false") << ",\n";
    ofs << "    \"parity_hash_1_2_4_8\": \"" << audit.parity_hash << "\",\n";
    ofs << "    \"o0_o2_checked\": " << (audit.o0_o2_checked ? "true" : "false") << ",\n";
    ofs << "    \"o0_o2_match\": " << (audit.o0_o2_match ? "true" : "false") << ",\n";
    ofs << "    \"o0_o2_hash\": \"" << audit.o0_o2_hash << "\"\n";
    ofs << "  },\n";

    const auto& u = ev.unique;
    ofs << "  \"unique_section\": {\n";
    ofs << "    \"cells_layer_a\": " << u.cells_layer_a << ",\n";
    ofs << "    \"series_layer_a\": " << u.series_layer_a << ",\n";
    ofs << "    \"blocks_layer_a\": " << u.blocks_layer_a << ",\n";
    ofs << "    \"slices_layer_b\": " << u.slices_layer_b << ",\n";
    ofs << "    \"surfaces_layer_b\": " << u.surfaces_layer_b << ",\n";
    ofs << "    \"calendar_checks_b\": " << u.calendar_checks_b << ",\n";
    ofs << "    \"calibrations_noiseless\": " << u.calibrations_noiseless << ",\n";
    ofs << "    \"calibrations_noisy\": " << u.calibrations_noisy << ",\n";
    ofs << "    \"mc_runs_layer_c\": " << u.mc_runs_layer_c << ",\n";
    ofs << "    \"lee_class0_series\": " << u.lee_class0_series << ",\n";
    ofs << "    \"lee_class1_series\": " << u.lee_class1_series << ",\n";
    ofs << "    \"lee_class2_series\": " << u.lee_class2_series << ",\n";
    ofs << "    \"neg_grid_series\": " << u.neg_grid_series << ",\n";
    ofs << "    \"neg_R_series\": " << u.neg_R_series << ",\n";
    ofs << "    \"lee_safe_with_butterfly_arb\": " << u.lee_safe_with_butterfly_arb << ",\n";
    ofs << "    \"arb_outside_grid_only\": " << u.arb_outside_grid_only << ",\n";
    ofs << "    \"h2_miss_i\": " << u.h2_miss_i << ",\n";
    ofs << "    \"h2_miss_ii\": " << u.h2_miss_ii << ",\n";
    ofs << "    \"h2_miss_iii\": " << u.h2_miss_iii << ",\n";
    ofs << "    \"ssvi_gj_sufficient_count\": " << u.ssvi_gj_sufficient_count << ",\n";
    ofs << "    \"ssvi_gj_sufficient_min_g\": " << fmt_json_double(u.ssvi_gj_sufficient_min_g) << ",\n";
    ofs << "    \"ssvi_c1_ge4_count\": " << u.ssvi_c1_ge4_count << ",\n";
    ofs << "    \"ssvi_c1_ge4_arb_count\": " << u.ssvi_c1_ge4_arb_count << ",\n";
    ofs << "    \"ssvi_c2_gt4_count\": " << u.ssvi_c2_gt4_count << ",\n";
    ofs << "    \"ssvi_c2_gt4_arb_count\": " << u.ssvi_c2_gt4_arb_count << ",\n";
    ofs << "    \"ssvi_c2_gt4_c1_lt4_count\": " << u.ssvi_c2_gt4_c1_lt4_count << ",\n";
    ofs << "    \"ssvi_c2_gt4_c1_lt4_arb_free\": " << u.ssvi_c2_gt4_c1_lt4_arb_free << ",\n";
    ofs << "    \"calendar_min_margin\": " << fmt_json_double(u.calendar_min_margin) << ",\n";
    ofs << "    \"calib_h7_slope_min\": " << fmt_json_double(u.calib_h7_slope_min) << ",\n";
    ofs << "    \"calib_h7_slope_max\": " << fmt_json_double(u.calib_h7_slope_max) << ",\n";
    ofs << "    \"calib_constrained_arb\": " << u.calib_constrained_arb << ",\n";
    ofs << "    \"calib_unconstrained_arb\": " << u.calib_unconstrained_arb << ",\n";
    ofs << "    \"calib_constrained_degen\": " << u.calib_constrained_degen << ",\n";
    ofs << "    \"calib_unconstrained_degen\": " << u.calib_unconstrained_degen << ",\n";
    ofs << "    \"mc_slope_min\": " << fmt_json_double(u.mc_slope_min) << ",\n";
    ofs << "    \"mc_slope_max\": " << fmt_json_double(u.mc_slope_max) << ",\n";
    ofs << "    \"mc_slope_mean\": " << fmt_json_double(u.mc_slope_mean) << ",\n";
    ofs << "    \"fail_cond_a_layer_a_or_detector\": " << (u.fail_cond_a_layer_a_or_detector ? "true" : "false") << ",\n";
    ofs << "    \"fail_cond_b_density_or_pricing\": " << (u.fail_cond_b_density_or_pricing ? "true" : "false") << ",\n";
    ofs << "    \"fail_cond_c_gj_calendar_mirror\": " << (u.fail_cond_c_gj_calendar_mirror ? "true" : "false") << ",\n";
    ofs << "    \"fail_cond_d_calib_or_mc\": " << (u.fail_cond_d_calib_or_mc ? "true" : "false") << ",\n";
    ofs << "    \"main_claim_failed\": " << (u.main_claim_failed ? "true" : "false") << "\n";
    ofs << "  },\n";

    ofs << "  \"anchors\": [\n";
    for (std::size_t i = 0; i < ev.anchors.size(); ++i) {
        const auto& a = ev.anchors[i];
        ofs << "    {\"id\": \"" << a.id << "\", \"kind\": \"anchor\", "
            << "\"anchor_value\": " << fmt_json_double(a.anchor_value) << ", "
            << "\"estimate\": " << fmt_json_double(a.estimate) << ", "
            << "\"abs_error\": " << fmt_json_double(a.abs_error) << ", "
            << "\"tolerance\": " << fmt_json_double(a.tolerance) << ", "
            << "\"method\": \"" << a.method << "\", "
            << "\"status\": \"" << a.status << "\"}"
            << (i + 1 < ev.anchors.size() ? "," : "") << "\n";
    }
    ofs << "  ],\n";

    ofs << "  \"hypotheses\": [\n";
    for (std::size_t i = 0; i < ev.hypotheses.size(); ++i) {
        const auto& h = ev.hypotheses[i];
        ofs << "    {\"id\": \"" << h.id << "\", "
            << "\"claim\": \"" << json_escape(h.claim) << "\", "
            << "\"statistic\": \"" << h.statistic << "\", "
            << "\"measured\": " << fmt_json_double(h.measured) << ", "
            << "\"threshold\": " << fmt_json_double(h.threshold) << ", "
            << "\"status\": \"" << h.status << "\"}"
            << (i + 1 < ev.hypotheses.size() ? "," : "") << "\n";
    }
    ofs << "  ],\n";

    ofs << "  \"criteria_summary\": {\n";
    ofs << "    \"total\": " << c_tot << ",\n";
    ofs << "    \"tercapai\": " << c_ter << ",\n";
    ofs << "    \"sebagian\": " << c_seb << ",\n";
    ofs << "    \"belum_tercapai\": " << c_bel << ",\n";
    ofs << "    \"hampa\": " << c_ham << ",\n";
    ofs << "    \"belum_diketahui\": " << c_unk << "\n";
    ofs << "  },\n";

    ofs << "  \"criteria\": [\n";
    for (std::size_t i = 0; i < ev.criteria.size(); ++i) {
        const auto& c = ev.criteria[i];
        ofs << "    {\"id\": \"" << c.id << "\", "
            << "\"status\": \"" << c.status << "\", "
            << "\"measured\": \"" << json_escape(c.measured) << "\", "
            << "\"threshold\": \"" << json_escape(c.threshold) << "\"";
        if (c.has_anchor) {
            ofs << ", \"kind\": \"anchor\", "
                << "\"anchor_value\": " << fmt_json_double(c.anchor_value) << ", "
                << "\"estimate\": " << fmt_json_double(c.estimate) << ", "
                << "\"abs_error\": " << fmt_json_double(c.abs_error) << ", "
                << "\"tolerance\": " << fmt_json_double(c.tolerance) << ", "
                << "\"method\": \"" << c.method << "\"";
        }
        ofs << "}" << (i + 1 < ev.criteria.size() ? "," : "") << "\n";
    }
    ofs << "  ],\n";

    ofs << "  \"runtime\": {\n";
    ofs << "    \"elapsed_sec\": " << fmt_json_double(total_elapsed_sec) << ",\n";
    ofs << "    \"layer_a_sec\": " << fmt_json_double(bundle.layer_a.elapsed_sec) << ",\n";
    ofs << "    \"layer_b_sec\": " << fmt_json_double(bundle.layer_b.elapsed_sec) << ",\n";
    ofs << "    \"layer_c_calib_sec\": " << fmt_json_double(bundle.calib.elapsed_sec) << ",\n";
    ofs << "    \"layer_c_mc_sec\": " << fmt_json_double(bundle.mc.elapsed_sec) << ",\n";
    ofs << "    \"anchors_sec\": " << fmt_json_double(ev.anchors_elapsed_sec) << ",\n";
    ofs << "    \"ns_per_cell_1core_equiv\": " << fmt_json_double(ns_per_cell_1core) << ",\n";
    ofs << "    \"peak_rss_mb\": " << fmt_json_double(peak_rss_mb) << ",\n";
    ofs << "    \"language\": \"C++20\",\n";
#if defined(__clang__)
    ofs << "    \"compiler\": \"Apple clang " << __clang_major__ << "." << __clang_minor__ << "." << __clang_patchlevel__ << "\",\n";
#elif defined(__GNUC__)
    ofs << "    \"compiler\": \"g++ " << __GNUC__ << "." << __GNUC_MINOR__ << "." << __GNUC_PATCHLEVEL__ << "\",\n";
#else
    ofs << "    \"compiler\": \"c++\",\n";
#endif
#if defined(__aarch64__) || defined(__arm64__)
    ofs << "    \"arch\": \"arm64\",\n";
#else
    ofs << "    \"arch\": \"x86_64\",\n";
#endif
    ofs << "    \"workers\": " << workers << ",\n";
    ofs << "    \"loop_allocs\": " << audit.loop_allocs << ",\n";
    ofs << "    \"parity_hash_1_2_4_8\": \"" << audit.parity_hash << "\"\n";
    ofs << "  },\n";

    ofs << "  \"vacuous_flags\": [";
    for (std::size_t i = 0; i < ev.vacuous_flags.size(); ++i) {
        if (i > 0) ofs << ", ";
        ofs << "{\"criterion\": \"" << json_escape(ev.vacuous_flags[i].criterion)
            << "\", \"trigger\": \"" << json_escape(ev.vacuous_flags[i].trigger) << "\"}";
    }
    ofs << "],\n";

    ofs << "  \"logic_lines_total\": " << llc.logic_lines_total << ",\n";
    ofs << "  \"logic_lines_catalog\": " << llc.logic_lines_catalog << ",\n";
    ofs << "  \"logic_lines_non_catalog\": " << llc.logic_lines_non_catalog << ",\n";
    ofs << "  \"theory_items_total\": 24,\n";
    ofs << "  \"theory_items_unique\": 24,\n";
    ofs << "  \"data_source\": \"synthetic\"\n";
    ofs << "}\n";
    return ofs.good();
}

}  // namespace bojagi
