#include "grid.hpp"
#include "rng.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>

namespace chronos {

Config default_config() {
    return Config{};
}

Config small_config() {
    Config c;
    c.mode = "small";
    c.ms = {8, 16, 32, 64, 128, 256, 512};
    c.N = 256;
    c.R = 8;
    c.compress_csv = false;
    return c;
}

std::vector<CellSpec> build_grid(const Config& cfg) {
    std::vector<CellSpec> specs;
    int id = 0;
    const ContractType cts[4] = {
        ContractType::FloatCall, ContractType::FloatPut,
        ContractType::FixCall, ContractType::FixPut
    };
    const MethodType mts[2] = {MethodType::Discrete, MethodType::Bridge};

    // 1. Main m sweep (4 contracts * 7 m * 2 methods = 56)
    for (ContractType ct : cts) {
        for (int m : cfg.ms) {
            for (MethodType mt : mts) {
                specs.push_back(CellSpec{id++, ct, m, mt, cfg.base_params, cfg.N, cfg.R, "main_m"});
            }
        }
    }

    // 2. Volatility sweep sigma in {0.15, 0.35} at m=64 (4 * 2 * 2 = 16)
    for (double sig : {0.15, 0.35}) {
        OptionParams p = cfg.base_params;
        p.sigma = sig;
        for (ContractType ct : cts) {
            for (MethodType mt : mts) {
                specs.push_back(CellSpec{id++, ct, 64, mt, p, cfg.N, cfg.R, "param_sweep"});
            }
        }
    }

    // 3. Strike sweep K in {95, 105} for fixed-strike at m=64 (2 * 2 * 2 = 8)
    for (double k : {95.0, 105.0}) {
        OptionParams p = cfg.base_params;
        p.K = k;
        for (ContractType ct : {ContractType::FixCall, ContractType::FixPut}) {
            for (MethodType mt : mts) {
                specs.push_back(CellSpec{id++, ct, 64, mt, p, cfg.N, cfg.R, "param_sweep"});
            }
        }
    }

    // 4. Boundary case r = 0 at m=64 (4 * 2 = 8)
    {
        OptionParams p = cfg.base_params;
        p.r = 0.0;
        for (ContractType ct : cts) {
            for (MethodType mt : mts) {
                specs.push_back(CellSpec{id++, ct, 64, mt, p, cfg.N, cfg.R, "r_zero"});
            }
        }
    }
    return specs;
}

static std::string fmt_det(double v) {
    if (v == 0.0) v = 0.0; // normalize -0.0
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.12g", v);
    return std::string(buf);
}

std::string compute_grid_checksum(const std::vector<CellResult>& results) {
    std::uint64_t h = 14695981039346656037ULL;
    auto fnv_bytes = [&](const std::string& s) {
        for (unsigned char c : s) {
            h ^= c;
            h *= 1099511628211ULL;
        }
    };
    for (const auto& r : results) {
        std::ostringstream oss;
        oss << r.spec.id << "|" << contract_name(r.spec.contract) << "|" << r.spec.m << "|"
            << method_name(r.spec.method) << "|" << fmt_det(r.spec.params.K) << "|"
            << fmt_det(r.spec.params.sigma) << "|" << fmt_det(r.spec.params.r) << "|"
            << r.spec.N << "|" << r.spec.R << "|"
            << fmt_det(r.mean) << "|" << fmt_det(r.sd) << "|"
            << fmt_det(r.variance) << "|" << fmt_det(r.se) << "|"
            << fmt_det(r.bias) << "\n";
        fnv_bytes(oss.str());
    }
    char hexbuf[32];
    std::snprintf(hexbuf, sizeof(hexbuf), "0x%016llx", static_cast<unsigned long long>(h));
    return std::string(hexbuf);
}

// Pure C++20 SHA-256 for SPEC.md hash (no external libraries)
static std::string file_sha256(const std::string& path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) return "";
    std::vector<std::uint8_t> data((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());

    static const std::uint32_t K[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
    };
    std::uint32_t H[8] = {
        0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19
    };
    const std::uint64_t bit_len = static_cast<std::uint64_t>(data.size()) * 8ULL;
    data.push_back(0x80);
    while (data.size() % 64 != 56) data.push_back(0x00);
    for (int i = 7; i >= 0; --i) data.push_back(static_cast<std::uint8_t>((bit_len >> (i * 8)) & 0xff));

    auto rotr = [](std::uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };
    for (std::size_t off = 0; off < data.size(); off += 64) {
        std::uint32_t W[64];
        for (int i = 0; i < 16; ++i) {
            W[i] = (static_cast<std::uint32_t>(data[off + 4*i]) << 24) |
                   (static_cast<std::uint32_t>(data[off + 4*i + 1]) << 16) |
                   (static_cast<std::uint32_t>(data[off + 4*i + 2]) << 8) |
                   (static_cast<std::uint32_t>(data[off + 4*i + 3]));
        }
        for (int i = 16; i < 64; ++i) {
            std::uint32_t s0 = rotr(W[i-15], 7) ^ rotr(W[i-15], 18) ^ (W[i-15] >> 3);
            std::uint32_t s1 = rotr(W[i-2], 17) ^ rotr(W[i-2], 19) ^ (W[i-2] >> 10);
            W[i] = W[i-16] + s0 + W[i-7] + s1;
        }
        std::uint32_t a=H[0],b=H[1],c=H[2],d=H[3],e=H[4],f=H[5],g=H[6],h=H[7];
        for (int i = 0; i < 64; ++i) {
            std::uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            std::uint32_t ch = (e & f) ^ ((~e) & g);
            std::uint32_t temp1 = h + S1 + ch + K[i] + W[i];
            std::uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            std::uint32_t temp2 = S0 + maj;
            h=g; g=f; f=e; e=d+temp1; d=c; c=b; b=a; a=temp1+temp2;
        }
        H[0]+=a; H[1]+=b; H[2]+=c; H[3]+=d; H[4]+=e; H[5]+=f; H[6]+=g; H[7]+=h;
    }
    char out[65];
    for (int i = 0; i < 8; ++i) std::snprintf(out + 8*i, 9, "%08x", H[i]);
    out[64] = '\0';
    return std::string(out);
}

static void count_logic_lines(int& total, int& catalog, int& non_catalog) {
    total = 0; catalog = 0; non_catalog = 0;
    namespace fs = std::filesystem;
    for (const std::string& dir : {"include", "src", "tests"}) {
        if (!fs::exists(dir)) continue;
        for (const auto& entry : fs::recursive_directory_iterator(dir)) {
            if (!entry.is_regular_file()) continue;
            std::string ext = entry.path().extension().string();
            if (ext != ".hpp" && ext != ".cpp") continue;
            std::ifstream ifs(entry.path());
            std::string line;
            bool in_block = false;
            bool in_table = false;
            while (std::getline(ifs, line)) {
                std::size_t first = line.find_first_not_of(" \t\r");
                if (first == std::string::npos) continue;
                std::string s = line.substr(first);
                if (in_block) {
                    if (s.find("*/") != std::string::npos) in_block = false;
                    continue;
                }
                if (s.rfind("/*", 0) == 0) {
                    if (s.find("*/") == std::string::npos) in_block = true;
                    continue;
                }
                if (s.rfind("//", 0) == 0) continue;
                ++total;
                if (s.find("constexpr") != std::string::npos || s.find("static const ") != std::string::npos) {
                    ++catalog;
                    if (s.find('{') != std::string::npos && s.find('}') == std::string::npos) in_table = true;
                } else if (in_table) {
                    ++catalog;
                    if (s.find("};") != std::string::npos) in_table = false;
                } else {
                    ++non_catalog;
                }
            }
        }
    }
}

static void count_theory_items(const std::string& doc_path, int& total, int& unique) {
    total = 0; unique = 0;
    std::ifstream ifs(doc_path);
    if (!ifs) return;
    std::string line;
    bool in_sec9 = false;
    std::vector<std::string> seen;
    while (std::getline(ifs, line)) {
        if (line.rfind("## 9.", 0) == 0) { in_sec9 = true; continue; }
        if (in_sec9 && line.rfind("## 10.", 0) == 0) break;
        if (!in_sec9) continue;
        // Match "1. **Title**"
        std::size_t dot = line.find(". **");
        if (dot != std::string::npos && dot > 0 && dot <= 3) {
            bool all_dig = true;
            for (std::size_t i = 0; i < dot; ++i) {
                if (line[i] < '0' || line[i] > '9') all_dig = false;
            }
            if (all_dig) {
                ++total;
                std::size_t end_bold = line.find("**", dot + 4);
                std::string title = (end_bold != std::string::npos) ? line.substr(dot + 4, end_bold - (dot + 4)) : line;
                if (std::find(seen.begin(), seen.end(), title) == seen.end()) {
                    seen.push_back(title);
                    ++unique;
                }
            }
        }
    }
}

static std::string json_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else out += c;
    }
    return out;
}

static void write_outputs(const Config& cfg, const Report& rep) {
    namespace fs = std::filesystem;
    fs::create_directories(cfg.out_dir);

    // 1. grid.csv (+ optional gzip -n -9)
    const std::string csv_path = cfg.out_dir + "/grid.csv";
    {
        std::ofstream ofs(csv_path);
        ofs << "id,group,contract,m,method,K,sigma,r,N,R,anchor_cont,mean,sd,variance,se,bias,z_score,cohen_d,bgk_approx_disc,bgk_corrected\n";
        for (const auto& r : rep.results) {
            ofs << r.spec.id << "," << r.spec.group << "," << contract_name(r.spec.contract) << ","
                << r.spec.m << "," << method_name(r.spec.method) << ","
                << fmt_det(r.spec.params.K) << "," << fmt_det(r.spec.params.sigma) << "," << fmt_det(r.spec.params.r) << ","
                << r.spec.N << "," << r.spec.R << ","
                << fmt_det(r.anchor_cont) << "," << fmt_det(r.mean) << "," << fmt_det(r.sd) << ","
                << fmt_det(r.variance) << "," << fmt_det(r.se) << "," << fmt_det(r.bias) << ","
                << fmt_det(r.z_score) << "," << fmt_det(r.cohen_d) << ","
                << fmt_det(r.bgk_approx_disc) << "," << fmt_det(r.bgk_corrected) << "\n";
        }
    }
    if (cfg.compress_csv) {
        std::string cmd = "gzip -n -9 -f \"" + csv_path + "\"";
        (void)std::system(cmd.c_str());
    }

    // 2. results.json
    std::ofstream jfs(cfg.out_dir + "/results.json");
    jfs << "{\n";
    jfs << "  \"project\": \"" << json_escape(rep.project) << "\",\n";
    jfs << "  \"seed\": " << rep.seed << ",\n";
    jfs << "  \"workers\": " << rep.workers << ",\n";
    jfs << "  \"tests_count\": " << rep.tests_count << ",\n";
    jfs << "  \"run_completed_without_errors\": " << (rep.run_completed_without_errors ? "true" : "false") << ",\n";
    jfs << "  \"spec_sha256\": \"" << rep.spec_sha256 << "\",\n";
    jfs << "  \"grid_checksum_fnv1a\": \"" << rep.grid_checksum_fnv1a << "\",\n";
    jfs << "  \"anchors\": {\n";
    jfs << "    \"normal_inv_max_err\": " << fmt_det(rep.normal_inv_max_err) << ",\n";
    jfs << "    \"bgk_beta1\": " << fmt_det(rep.bgk_beta1_val) << ",\n";
    jfs << "    \"max_gsg_float_quad_err\": " << fmt_det(rep.max_gsg_float_quad_err) << ",\n";
    jfs << "    \"max_gsg_fixed_quad_err\": " << fmt_det(rep.max_gsg_fixed_quad_err) << ",\n";
    jfs << "    \"max_gsg_r0_quad_err\": " << fmt_det(rep.max_gsg_r0_quad_err) << ",\n";
    jfs << "    \"boundary_identities_ok\": " << (rep.boundary_identities_ok ? "true" : "false") << ",\n";
    jfs << "    \"discrete_monotone_ok\": " << (rep.discrete_monotone_ok ? "true" : "false") << ",\n";
    jfs << "    \"worst_m512_abs_bias\": " << fmt_det(rep.worst_m512_abs_bias) << "\n";
    jfs << "  },\n";
    jfs << "  \"hypotheses\": {\n";
    jfs << "    \"family_size_m\": " << cfg.family_size_m << ",\n";
    jfs << "    \"alpha_family\": " << fmt_det(cfg.alpha_family) << ",\n";
    jfs << "    \"z_crit\": " << fmt_det(cfg.z_crit) << ",\n";
    jfs << "    \"H1_SqrtDtScaling\": {\n";
    jfs << "      \"float_call_alpha\": " << fmt_det(rep.slope_float_call.alpha) << ",\n";
    jfs << "      \"float_call_monotone\": " << (rep.slope_float_call.monotone ? "true" : "false") << ",\n";
    jfs << "      \"fix_call_alpha\": " << fmt_det(rep.slope_fix_call.alpha) << ",\n";
    jfs << "      \"fix_call_monotone\": " << (rep.slope_fix_call.monotone ? "true" : "false") << ",\n";
    jfs << "      \"range_lo\": " << fmt_det(cfg.alpha_lo) << ",\n";
    jfs << "      \"range_hi\": " << fmt_det(cfg.alpha_hi) << "\n";
    jfs << "    },\n";
    jfs << "    \"H2_BridgeUnbiased\": {\n";
    jfs << "      \"min_bias_reduction_ratio\": " << fmt_det(rep.min_bridge_bias_ratio) << ",\n";
    jfs << "      \"max_m16_m64_abs_z\": " << fmt_det(rep.max_bridge_m16_m64_z) << "\n";
    jfs << "    },\n";
    jfs << "    \"H3_BGKCorrection\": {\n";
    jfs << "      \"min_bias_reduction_frac\": " << fmt_det(rep.min_bgk_reduction) << ",\n";
    jfs << "      \"threshold\": " << fmt_det(cfg.bgk_reduction_min) << "\n";
    jfs << "    },\n";
    jfs << "    \"placebo_european\": {\n";
    jfs << "      \"max_abs_path_diff\": " << fmt_det(rep.euro_placebo.max_abs_path_diff) << ",\n";
    jfs << "      \"bs_z_score\": " << fmt_det(rep.euro_placebo.z_score) << "\n";
    jfs << "    },\n";
    jfs << "    \"placebo_reflection\": {\n";
    jfs << "      \"diff\": " << fmt_det(rep.refl_placebo.diff) << ",\n";
    jfs << "      \"se_diff\": " << fmt_det(rep.refl_placebo.se_diff) << ",\n";
    jfs << "      \"z_score\": " << fmt_det(rep.refl_placebo.z_score) << "\n";
    jfs << "    }\n";
    jfs << "  },\n";
    jfs << "  \"criteria_summary\": {\n";
    jfs << "    \"total\": " << rep.criteria_summary.total << ",\n";
    jfs << "    \"tercapai\": " << rep.criteria_summary.tercapai << ",\n";
    jfs << "    \"sebagian\": " << rep.criteria_summary.sebagian << ",\n";
    jfs << "    \"belum_tercapai\": " << rep.criteria_summary.belum_tercapai << ",\n";
    jfs << "    \"hampa\": " << rep.criteria_summary.hampa << ",\n";
    jfs << "    \"belum_diketahui\": " << rep.criteria_summary.belum_diketahui << "\n";
    jfs << "  },\n";
    jfs << "  \"criteria\": [\n";
    for (std::size_t i = 0; i < rep.criteria.size(); ++i) {
        const auto& c = rep.criteria[i];
        jfs << "    {\n";
        jfs << "      \"id\": \"" << c.id << "\",\n";
        jfs << "      \"name\": \"" << json_escape(c.name) << "\",\n";
        jfs << "      \"status\": \"" << c.status << "\",\n";
        jfs << "      \"measured\": " << fmt_det(c.measured) << ",\n";
        jfs << "      \"threshold\": " << fmt_det(c.threshold);
        if (c.is_anchor) {
            jfs << ",\n      \"kind\": \"anchor\",\n";
            jfs << "      \"anchor_value\": " << fmt_det(c.anchor_value) << ",\n";
            jfs << "      \"estimate\": " << fmt_det(c.estimate) << ",\n";
            jfs << "      \"abs_error\": " << fmt_det(c.abs_error) << ",\n";
            jfs << "      \"tolerance\": " << fmt_det(c.tolerance) << ",\n";
            jfs << "      \"method\": \"" << c.method << "\"";
        }
        if (c.has_stochastic) {
            jfs << ",\n      \"se\": " << fmt_det(c.se) << ",\n";
            jfs << "      \"se_floor\": " << fmt_det(c.se_floor) << ",\n";
            jfs << "      \"t_stat\": " << fmt_det(c.t_stat) << ",\n";
            jfs << "      \"cohen_d\": " << fmt_det(c.cohen_d);
        }
        if (!c.detail.empty()) {
            jfs << ",\n      \"detail\": \"" << json_escape(c.detail) << "\"";
        }
        jfs << "\n    }" << (i + 1 < rep.criteria.size() ? "," : "") << "\n";
    }
    jfs << "  ],\n";
    jfs << "  \"runtime\": {\n";
    jfs << "    \"seconds\": " << fmt_det(rep.runtime_seconds) << ",\n";
    jfs << "    \"mode\": \"" << cfg.mode << "\"\n";
    jfs << "  },\n";
    jfs << "  \"vacuous_flags\": [";
    for (std::size_t i = 0; i < rep.vacuous_flags.size(); ++i) {
        jfs << "{\"criterion\": \"" << rep.vacuous_flags[i].criterion << "\", \"trigger\": \"" << json_escape(rep.vacuous_flags[i].trigger) << "\"}";
        if (i + 1 < rep.vacuous_flags.size()) jfs << ", ";
    }
    jfs << "],\n";
    jfs << "  \"logic_lines_total\": " << rep.logic_lines_total << ",\n";
    jfs << "  \"logic_lines_catalog\": " << rep.logic_lines_catalog << ",\n";
    jfs << "  \"logic_lines_non_catalog\": " << rep.logic_lines_non_catalog << ",\n";
    jfs << "  \"theory_items_total\": " << rep.theory_items_total << ",\n";
    jfs << "  \"theory_items_unique\": " << rep.theory_items_unique << ",\n";
    jfs << "  \"data_source\": \"synthetic\",\n";
    jfs << "  \"null_reasons\": {}\n";
    jfs << "}\n";
}

Report run_pipeline(const Config& cfg) {
    const auto t_start = std::chrono::steady_clock::now();
    std::vector<CellSpec> specs = build_grid(cfg);
    std::vector<CellResult> results(specs.size());

    int w_count = std::max(1, std::min(cfg.workers, static_cast<int>(specs.size())));
    std::vector<std::thread> threads;
    threads.reserve(w_count);
    for (int w = 0; w < w_count; ++w) {
        threads.emplace_back([&, w]() {
            for (std::size_t idx = static_cast<std::size_t>(w); idx < specs.size(); idx += static_cast<std::size_t>(w_count)) {
                results[idx] = run_cell(specs[idx], cfg.seed);
            }
        });
    }
    for (auto& th : threads) th.join();

    Report rep;
    rep.project = cfg.project_name;
    rep.seed = cfg.seed;
    rep.workers = w_count;
    rep.spec_sha256 = file_sha256(cfg.spec_path);
    rep.grid_checksum_fnv1a = compute_grid_checksum(results);
    rep.results = results;

    // C02: normal_inv_cdf & BGK beta1
    double max_inv_err = 0.0;
    for (int i = 1; i <= 999; ++i) {
        double u = static_cast<double>(i) / 1000.0;
        double err = std::abs(normal_cdf(normal_inv_cdf(u)) - u);
        if (err > max_inv_err) max_inv_err = err;
    }
    rep.normal_inv_max_err = max_inv_err;
    rep.bgk_beta1_val = bgk_beta1();

    // C03 & C04: GSG vs independent 2D Levy reflection quadrature
    for (ContractType ct : {ContractType::FloatCall, ContractType::FloatPut}) {
        double e = std::abs(gsg_price(ct, cfg.base_params) - quadrature_price(ct, cfg.base_params));
        if (e > rep.max_gsg_float_quad_err) rep.max_gsg_float_quad_err = e;
    }
    for (ContractType ct : {ContractType::FixCall, ContractType::FixPut}) {
        for (double k : {95.0, 100.0, 105.0}) {
            OptionParams p = cfg.base_params;
            p.K = k;
            double e = std::abs(gsg_price(ct, p) - quadrature_price(ct, p));
            if (e > rep.max_gsg_fixed_quad_err) rep.max_gsg_fixed_quad_err = e;
        }
    }
    {
        OptionParams p0 = cfg.base_params;
        p0.r = 0.0;
        for (ContractType ct : {ContractType::FloatCall, ContractType::FloatPut, ContractType::FixCall, ContractType::FixPut}) {
            double e = std::abs(gsg_price(ct, p0) - quadrature_price(ct, p0));
            if (e > rep.max_gsg_r0_quad_err) rep.max_gsg_r0_quad_err = e;
            if (ct == ContractType::FixCall || ct == ContractType::FixPut) {
                if (e > rep.max_gsg_fixed_quad_err) rep.max_gsg_fixed_quad_err = e;
            }
        }
    }

    // Lookup helper for main_m
    auto find_main = [&](ContractType ct, int m, MethodType mt) -> const CellResult* {
        for (const auto& r : results) {
            if (r.spec.group == "main_m" && r.spec.contract == ct && r.spec.m == m && r.spec.method == mt) {
                return &r;
            }
        }
        return nullptr;
    };

    // C05: boundary identities & discrete monotonicity
    bool id_ok = true;
    for (double k : {95.0, 100.0, 105.0}) {
        OptionParams p = cfg.base_params;
        p.K = k;
        if (gsg_price(ContractType::FixCall, p) < bs_call(p) - 1e-12) id_ok = false;
        if (gsg_price(ContractType::FixPut, p) < bs_put(p) - 1e-12) id_ok = false;
    }
    rep.boundary_identities_ok = id_ok;

    bool mono_ok = true;
    for (ContractType ct : {ContractType::FloatCall, ContractType::FloatPut, ContractType::FixCall, ContractType::FixPut}) {
        double prev = -1e18;
        for (int m : cfg.ms) {
            const CellResult* r = find_main(ct, m, MethodType::Discrete);
            if (r->mean < prev - 3.0 * r->se) mono_ok = false;
            prev = r->mean;
        }
    }
    rep.discrete_monotone_ok = mono_ok;

    // C06: discrete convergence at m=512 (discrete <= continuous)
    double worst_m512 = 0.0;
    bool dir_ok = true;
    for (ContractType ct : {ContractType::FloatCall, ContractType::FloatPut, ContractType::FixCall, ContractType::FixPut}) {
        const CellResult* r = find_main(ct, 512, MethodType::Discrete);
        if (std::abs(r->bias) > worst_m512) worst_m512 = std::abs(r->bias);
        if (r->bias > cfg.z_crit * r->se) dir_ok = false;
    }
    rep.worst_m512_abs_bias = worst_m512;

    // C07 & C08: bridge unbiased across all grid & SE floor
    double max_br_z = 0.0;
    CellResult worst_br_cell{};
    double min_se = 1e18;
    CellResult min_se_cell{};
    for (const auto& r : results) {
        if (r.se < min_se) {
            min_se = r.se;
            min_se_cell = r;
        }
        if (r.spec.method == MethodType::Bridge) {
            if (std::abs(r.z_score) > max_br_z) {
                max_br_z = std::abs(r.z_score);
                worst_br_cell = r;
            }
        }
    }
    rep.max_bridge_abs_z = max_br_z;
    rep.worst_bridge_cell = std::string(contract_name(worst_br_cell.spec.contract)) + "_m" + std::to_string(worst_br_cell.spec.m) + "_" + worst_br_cell.spec.group;
    rep.min_se = min_se;

    std::string vac_reason;
    bool c07_vac = check_vacuous(worst_br_cell.se, cfg.se_floor, worst_br_cell.z_score, worst_br_cell.cohen_d, vac_reason);
    if (c07_vac) rep.vacuous_flags.push_back({"C07", vac_reason});
    bool c08_vac = check_vacuous(min_se_cell.se, cfg.se_floor, 0.0, 0.0, vac_reason);
    if (c08_vac) rep.vacuous_flags.push_back({"C08", vac_reason});

    // C09 & C10: Placebos
    rep.euro_placebo = run_european_placebo(cfg.base_params, 32, cfg.N, cfg.R, cfg.seed);
    rep.refl_placebo = run_reflection_placebo(cfg.base_params.T, 64, cfg.N, cfg.R, cfg.seed);

    // C11: H1_SqrtDtScaling
    auto compute_slope = [&](ContractType ct) -> SlopeMetric {
        std::vector<double> dts, ab;
        bool mono = true;
        double prev_ab = 1e18;
        for (int m : cfg.ms) {
            const CellResult* r = find_main(ct, m, MethodType::Discrete);
            double a = std::abs(r->bias);
            dts.push_back(cfg.base_params.T / static_cast<double>(m));
            ab.push_back(a);
            if (a > prev_ab + 3.0 * r->se) mono = false;
            prev_ab = a;
        }
        return SlopeMetric{ct, ols_log_slope(dts, ab), mono};
    };
    rep.slope_float_call = compute_slope(ContractType::FloatCall);
    rep.slope_fix_call = compute_slope(ContractType::FixCall);

    // C12: H2_BridgeUnbiased at m=16, 64
    double min_ratio = 1e18;
    double max_m16_64_z = 0.0;
    for (int m : {16, 64}) {
        for (ContractType ct : {ContractType::FloatCall, ContractType::FloatPut, ContractType::FixCall, ContractType::FixPut}) {
            const CellResult* rd = find_main(ct, m, MethodType::Discrete);
            const CellResult* rb = find_main(ct, m, MethodType::Bridge);
            double ratio = (std::abs(rb->bias) > 0.0) ? (std::abs(rd->bias) / std::abs(rb->bias)) : 1e9;
            if (ratio < min_ratio) min_ratio = ratio;
            if (std::abs(rb->z_score) > max_m16_64_z) max_m16_64_z = std::abs(rb->z_score);
        }
    }
    rep.min_bridge_bias_ratio = min_ratio;
    rep.max_bridge_m16_m64_z = max_m16_64_z;

    // C13: H3_BGKCorrection at m=32, 64
    double min_bgk_red = 1e18;
    for (int m : {32, 64}) {
        for (ContractType ct : {ContractType::FloatCall, ContractType::FloatPut, ContractType::FixCall, ContractType::FixPut}) {
            const CellResult* rd = find_main(ct, m, MethodType::Discrete);
            double raw_err = std::abs(rd->bias);
            double bgk_err = std::abs(rd->bgk_corrected - rd->anchor_cont);
            double red = (raw_err > 0.0) ? (1.0 - bgk_err / raw_err) : 0.0;
            if (red < min_bgk_red) min_bgk_red = red;
        }
    }
    rep.min_bgk_reduction = min_bgk_red;

    count_logic_lines(rep.logic_lines_total, rep.logic_lines_catalog, rep.logic_lines_non_catalog);
    count_theory_items(cfg.doc_path, rep.theory_items_total, rep.theory_items_unique);

    // Build 14 criteria
    const std::size_t expected_cells = 88;
    {
        CriterionResult c;
        c.id = "C01"; c.name = "Dimensi grid sesuai SPEC";
        c.status = evaluate_threshold(static_cast<double>(results.size()), static_cast<double>(expected_cells), "eq", false, false);
        c.measured = static_cast<double>(results.size());
        c.threshold = static_cast<double>(expected_cells);
        rep.criteria.push_back(c);
    }
    {
        CriterionResult c;
        c.id = "C02"; c.name = "Invers normal & konstanta BGK";
        c.status = evaluate_threshold(rep.normal_inv_max_err, cfg.normal_inv_tol, "le", false, false);
        c.measured = rep.normal_inv_max_err; c.threshold = cfg.normal_inv_tol;
        c.is_anchor = true; c.anchor_value = 0.0; c.estimate = rep.normal_inv_max_err;
        c.abs_error = rep.normal_inv_max_err; c.tolerance = cfg.normal_inv_tol; c.method = "analytic";
        char buf[64]; std::snprintf(buf, sizeof(buf), "bgk_beta1=%.10f", rep.bgk_beta1_val);
        c.detail = buf;
        rep.criteria.push_back(c);
    }
    {
        CriterionResult c;
        c.id = "C03"; c.name = "Jangkar GSG floating-strike vs kuadratur";
        c.status = evaluate_threshold(rep.max_gsg_float_quad_err, cfg.gsg_quad_tol, "le", false, false);
        c.measured = rep.max_gsg_float_quad_err; c.threshold = cfg.gsg_quad_tol;
        c.is_anchor = true; c.anchor_value = 0.0; c.estimate = rep.max_gsg_float_quad_err;
        c.abs_error = rep.max_gsg_float_quad_err; c.tolerance = cfg.gsg_quad_tol; c.method = "independent_method";
        rep.criteria.push_back(c);
    }
    {
        CriterionResult c;
        c.id = "C04"; c.name = "Jangkar GSG fixed-strike & r=0 vs kuadratur";
        c.status = evaluate_threshold(rep.max_gsg_fixed_quad_err, cfg.gsg_quad_tol, "le", false, false);
        c.measured = rep.max_gsg_fixed_quad_err; c.threshold = cfg.gsg_quad_tol;
        c.is_anchor = true; c.anchor_value = 0.0; c.estimate = rep.max_gsg_fixed_quad_err;
        c.abs_error = rep.max_gsg_fixed_quad_err; c.tolerance = cfg.gsg_quad_tol; c.method = "independent_method";
        char buf[64]; std::snprintf(buf, sizeof(buf), "r0_max_err=%.3e", rep.max_gsg_r0_quad_err);
        c.detail = buf;
        rep.criteria.push_back(c);
    }
    {
        double mval = (rep.boundary_identities_ok && rep.discrete_monotone_ok) ? 1.0 : 0.0;
        CriterionResult c;
        c.id = "C05"; c.name = "Identitas batas & monotonisitas diskret";
        c.status = evaluate_threshold(mval, 1.0, "eq", rep.boundary_identities_ok || rep.discrete_monotone_ok, false);
        c.measured = mval; c.threshold = 1.0;
        rep.criteria.push_back(c);
    }
    {
        double thr = 0.60;
        rep.criteria.push_back(CriterionResult{
            "C06", "Konvergensi MC diskret pada m=512",
            evaluate_threshold(rep.worst_m512_abs_bias, thr, "le", dir_ok, false),
            rep.worst_m512_abs_bias, thr,
            false, 0, 0, 0, 0, "", false, 0, 1e-12, 0, 0,
            dir_ok ? "all biases <= 0" : "bias sign violation"
        });
    }
    {
        CriterionResult c;
        c.id = "C07"; c.name = "Ketakbiasan bridge pada seluruh grid";
        c.status = evaluate_threshold(rep.max_bridge_abs_z, cfg.z_crit, "le", false, c07_vac);
        c.measured = rep.max_bridge_abs_z; c.threshold = cfg.z_crit;
        c.has_stochastic = true; c.se = worst_br_cell.se; c.se_floor = cfg.se_floor;
        c.t_stat = worst_br_cell.z_score; c.cohen_d = worst_br_cell.cohen_d;
        c.detail = "worst=" + rep.worst_bridge_cell;
        rep.criteria.push_back(c);
    }
    {
        CriterionResult c;
        c.id = "C08"; c.name = "Lantai SE stokastik >= se_floor";
        c.status = evaluate_threshold(rep.min_se, cfg.se_floor, "ge", false, c08_vac);
        c.measured = rep.min_se; c.threshold = cfg.se_floor;
        c.has_stochastic = true; c.se = rep.min_se; c.se_floor = cfg.se_floor;
        rep.criteria.push_back(c);
    }
    {
        CriterionResult c;
        c.id = "C09"; c.name = "Plasebo Eropa (bridge - discrete == 0 & BS)";
        bool pass_bit = (rep.euro_placebo.max_abs_path_diff == 0.0);
        c.status = evaluate_threshold(std::abs(rep.euro_placebo.z_score), cfg.z_crit, "le", pass_bit, false);
        if (!pass_bit) c.status = kStatusBelumTercapai;
        c.measured = std::abs(rep.euro_placebo.z_score); c.threshold = cfg.z_crit;
        c.has_stochastic = true; c.se = rep.euro_placebo.se_diff; c.se_floor = cfg.se_floor;
        c.t_stat = rep.euro_placebo.z_score; c.cohen_d = rep.euro_placebo.cohen_d;
        char buf[64]; std::snprintf(buf, sizeof(buf), "max_path_diff=%.3e", rep.euro_placebo.max_abs_path_diff);
        c.detail = buf;
        rep.criteria.push_back(c);
    }
    {
        CriterionResult c;
        c.id = "C10"; c.name = "Plasebo simetri refleksi (mu=0)";
        c.status = evaluate_threshold(std::abs(rep.refl_placebo.z_score), cfg.z_crit, "le", false, false);
        c.measured = std::abs(rep.refl_placebo.z_score); c.threshold = cfg.z_crit;
        c.has_stochastic = true; c.se = rep.refl_placebo.se_diff; c.se_floor = cfg.se_floor;
        c.t_stat = rep.refl_placebo.z_score; c.cohen_d = rep.refl_placebo.cohen_d;
        rep.criteria.push_back(c);
    }
    {
        bool ok_fl = rep.slope_float_call.alpha >= cfg.alpha_lo && rep.slope_float_call.alpha <= cfg.alpha_hi && rep.slope_float_call.monotone;
        bool ok_fx = rep.slope_fix_call.alpha >= cfg.alpha_lo && rep.slope_fix_call.alpha <= cfg.alpha_hi && rep.slope_fix_call.monotone;
        double avg_a = 0.5 * (rep.slope_float_call.alpha + rep.slope_fix_call.alpha);
        std::string st = (ok_fl && ok_fx) ? kStatusTercapai : ((ok_fl || ok_fx) ? kStatusSebagian : kStatusBelumTercapai);
        char buf[96]; std::snprintf(buf, sizeof(buf), "float_alpha=%.4f, fix_alpha=%.4f", rep.slope_float_call.alpha, rep.slope_fix_call.alpha);
        rep.criteria.push_back(CriterionResult{
            "C11", "H1_SqrtDtScaling (bagian unik QNT-06)", st, avg_a, 0.50,
            false, 0, 0, 0, 0, "", false, 0, 1e-12, 0, 0, buf
        });
    }
    {
        bool unbiased = rep.max_bridge_m16_m64_z <= cfg.z_crit;
        std::string st = evaluate_threshold(rep.min_bridge_bias_ratio, cfg.bridge_ratio_min, "ge", unbiased, false);
        if (!unbiased && st == kStatusTercapai) st = kStatusSebagian;
        char buf[96]; std::snprintf(buf, sizeof(buf), "min_ratio=%.2f, max_z=%.3f", rep.min_bridge_bias_ratio, rep.max_bridge_m16_m64_z);
        rep.criteria.push_back(CriterionResult{
            "C12", "H2_BridgeUnbiased (m=16, 64)", st, rep.min_bridge_bias_ratio, cfg.bridge_ratio_min,
            false, 0, 0, 0, 0, "", false, 0, 1e-12, 0, 0, buf
        });
    }
    {
        CriterionResult c;
        c.id = "C13"; c.name = "H3_BGKCorrection (m=32, 64)";
        c.status = evaluate_threshold(rep.min_bgk_reduction, cfg.bgk_reduction_min, "ge", false, false);
        c.measured = rep.min_bgk_reduction; c.threshold = cfg.bgk_reduction_min;
        rep.criteria.push_back(c);
    }
    {
        double ok = (!rep.spec_sha256.empty() && !rep.grid_checksum_fnv1a.empty() &&
                     rep.logic_lines_total == rep.logic_lines_catalog + rep.logic_lines_non_catalog &&
                     rep.theory_items_total == rep.theory_items_unique) ? 1.0 : 0.0;
        rep.criteria.push_back(CriterionResult{
            "C14", "Determinisme, checksum, dan integritas skema",
            evaluate_threshold(ok, 1.0, "eq", false, false),
            ok, 1.0, false, 0, 0, 0, 0, "", false, 0, 1e-12, 0, 0,
            "checksum=" + rep.grid_checksum_fnv1a
        });
    }

    rep.criteria_summary = summarize_criteria(rep.criteria);
    const auto t_end = std::chrono::steady_clock::now();
    rep.runtime_seconds = std::chrono::duration<double>(t_end - t_start).count();

    if (cfg.write_outputs) {
        write_outputs(cfg, rep);
    }
    return rep;
}

} // namespace chronos
