#include "output.hpp"
#include "rng.hpp"
#include <array>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace allmend {

const char* scenarios_csv_header() {
    return "_scenario,disruption,graz_regime,grow_regime,capacity,rule,policy,"
           "init_forage_unit,regrown_forage_unit,grazed_forage_unit,trampled_lost_forage_unit,final_forage_unit,"
           "init_pending_herd_unit,scheduled_herd_unit,admitted_herd_unit,trespass_herd_unit,final_pending_herd_unit,"
           "init_free_slot_unit,opened_slot_unit,used_slot_unit,idle_lost_slot_unit,final_free_slot_unit,"
           "forage_depletion_peak_ratio,grazing_wait_tick,small_flock_wait_tick,trespass_wait_tick,"
           "no_show_idle_slot_unit,winter_idle_slot_unit,water_stress_ratio,commons_access_gap_ratio,"
           "median_recovery_tick,pair_coupling_score,expected_pairs,observed_pairs,missing_pairs,self_pairs\n";
}

void format_scenario_row(std::string& out, const ScenarioResult& r) {
    char idbuf[16];
    std::snprintf(idbuf, sizeof(idbuf), "sc_%05d,", r.spec.id);
    out.append(idbuf);
    append_i64(out, r.spec.disruption); out.push_back(',');
    append_i64(out, r.spec.graz_regime); out.push_back(',');
    append_i64(out, r.spec.grow_regime); out.push_back(',');
    append_i64(out, r.spec.capacity); out.push_back(',');
    append_i64(out, r.spec.rule); out.push_back(',');
    append_i64(out, r.spec.policy); out.push_back(',');

    const int64_t ints[15] = {
        r.init_forage_unit, r.regrown_forage_unit, r.grazed_forage_unit, r.trampled_lost_forage_unit, r.final_forage_unit,
        r.init_pending_herd_unit, r.scheduled_herd_unit, r.admitted_herd_unit, r.trespass_herd_unit, r.final_pending_herd_unit,
        r.init_free_slot_unit, r.opened_slot_unit, r.used_slot_unit, r.idle_lost_slot_unit, r.final_free_slot_unit
    };
    for (int64_t v : ints) {
        append_i64(out, v);
        out.push_back(',');
    }
    append_fixed(out, r.forage_depletion_peak_ratio, 6); out.push_back(',');
    append_fixed(out, r.grazing_wait_tick, 4); out.push_back(',');
    append_fixed(out, r.small_flock_wait_tick, 4); out.push_back(',');
    append_fixed(out, r.trespass_wait_tick, 4); out.push_back(',');
    append_i64(out, r.no_show_idle_slot_unit); out.push_back(',');
    append_i64(out, r.winter_idle_slot_unit); out.push_back(',');
    append_fixed(out, r.water_stress_ratio, 6); out.push_back(',');
    append_fixed(out, r.commons_access_gap_ratio, 6); out.push_back(',');
    append_fixed(out, r.median_recovery_tick, 2); out.push_back(',');
    append_fixed(out, r.pair_coupling_score, 6); out.push_back(',');
    append_i64(out, r.expected_pairs); out.push_back(',');
    append_i64(out, r.observed_pairs); out.push_back(',');
    append_i64(out, r.missing_pairs); out.push_back(',');
    append_i64(out, r.self_pairs); out.push_back('\n');
}

std::string write_scenarios_csv(const std::string& path, const std::vector<ScenarioResult>& results) {
    std::ofstream ofs(path, std::ios::binary);
    if (!ofs) throw std::runtime_error("cannot open " + path);
    std::string hdr = scenarios_csv_header();
    FNV1a h;
    h.write_str(hdr);
    ofs.write(hdr.data(), static_cast<std::streamsize>(hdr.size()));

    std::string row;
    row.reserve(512);
    for (const auto& r : results) {
        row.clear();
        format_scenario_row(row, r);
        h.write_str(row);
        ofs.write(row.data(), static_cast<std::streamsize>(row.size()));
    }
    return h.hex();
}

std::string hash_scenarios_csv(const std::vector<ScenarioResult>& results) {
    FNV1a h;
    std::string hdr = scenarios_csv_header();
    h.write_str(hdr);
    std::string row;
    row.reserve(512);
    for (const auto& r : results) {
        row.clear();
        format_scenario_row(row, r);
        h.write_str(row);
    }
    return h.hex();
}

void write_samples(const std::string& dir, const std::vector<ScenarioResult>& results) {
    std::filesystem::create_directories(dir);
    std::string hdr = scenarios_csv_header();
    auto pos_h = hdr.find(',');
    std::string hdr_rest = hdr.substr(pos_h + 1);
    size_t limit = std::min<size_t>(60, results.size());
    std::string row;
    row.reserve(512);
    for (size_t i = 0; i < limit; ++i) {
        char fname[32];
        std::snprintf(fname, sizeof(fname), "sc_%05zu.csv", i);
        row.clear();
        format_scenario_row(row, results[i]);
        auto pos_r = row.find(',');
        std::ofstream ofs(std::filesystem::path(dir) / fname, std::ios::binary);
        ofs << hdr_rest << row.substr(pos_r + 1);
    }
}

void write_traces(const std::string& path, const std::vector<TraceRecord>& traces) {
    std::filesystem::create_directories(std::filesystem::path(path).parent_path());
    std::ofstream ofs(path, std::ios::binary);
    ofs << "scenario_id,tick,src_ent,dst_ent,route_kind,grazed_forage,trampled_forage,admitted_herds,trespass_herds\n";
    std::string row;
    row.reserve(128);
    for (const auto& tr : traces) {
        row.clear();
        append_i64(row, tr.scenario_id); row.push_back(',');
        append_i64(row, tr.tick); row.push_back(',');
        append_i64(row, tr.src_ent); row.push_back(',');
        append_i64(row, tr.dst_ent); row.push_back(',');
        append_i64(row, tr.route_kind); row.push_back(',');
        append_i64(row, tr.grazed_forage); row.push_back(',');
        append_i64(row, tr.trampled_forage); row.push_back(',');
        append_i64(row, tr.admitted_herds); row.push_back(',');
        append_i64(row, tr.trespass_herds); row.push_back('\n');
        ofs.write(row.data(), static_cast<std::streamsize>(row.size()));
    }
}

void write_stages(const std::string& dir, const std::vector<StageArtifact>& stages) {
    std::filesystem::create_directories(dir);
    std::ofstream ofs(std::filesystem::path(dir) / "stages_manifest.csv", std::ios::binary);
    ofs << "stage_id,group,title,artifact,status\n";
    for (const auto& s : stages) {
        ofs << s.id << "," << s.group << "," << s.title << "," << s.artifact << "," << s.status << "\n";
    }
}

int write_manifest(const std::string& dir, int n_sc, int n_svg, int n_stg, int n_tr, int n_smp) {
    int total = n_sc + n_svg + n_stg + n_tr + n_smp;
    std::ofstream ofs(std::filesystem::path(dir) / "manifest_summary.json");
    ofs << "{\n"
        << "  \"scenarios\": " << n_sc << ",\n"
        << "  \"svgs\": " << n_svg << ",\n"
        << "  \"stages\": " << n_stg << ",\n"
        << "  \"traces\": " << n_tr << ",\n"
        << "  \"samples\": " << n_smp << ",\n"
        << "  \"logical_manifest_entries\": " << total << "\n"
        << "}\n";
    return total;
}

std::string sha256_file(const std::string& path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) return "";
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());

    static const uint32_t k[64] = {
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
        0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19
    };

    uint64_t bitlen = static_cast<uint64_t>(data.size()) * 8ULL;
    data.push_back(0x80);
    while ((data.size() % 64) != 56) data.push_back(0x00);
    for (int i = 7; i >= 0; --i) data.push_back(static_cast<uint8_t>((bitlen >> (i * 8)) & 0xFFU));

    auto rotr = [](uint32_t x, int n) -> uint32_t { return (x >> n) | (x << (32 - n)); };
    for (size_t off = 0; off < data.size(); off += 64) {
        uint32_t w[64]{};
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<uint32_t>(data[off + i * 4]) << 24) |
                   (static_cast<uint32_t>(data[off + i * 4 + 1]) << 16) |
                   (static_cast<uint32_t>(data[off + i * 4 + 2]) << 8) |
                   static_cast<uint32_t>(data[off + i * 4 + 3]);
        }
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            uint32_t ch = (e & f) ^ ((~e) & g);
            uint32_t temp1 = hh + S1 + ch + k[i] + w[i];
            uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t temp2 = S0 + maj;
            hh = g; g = f; f = e; e = d + temp1;
            d = c; c = b; b = a; a = temp1 + temp2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d;
        h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    char hex[65];
    for (int i = 0; i < 8; ++i) std::snprintf(hex + i * 8, 9, "%08x", h[i]);
    return std::string(hex, 64);
}

} // namespace allmend
