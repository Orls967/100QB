#include "grid.hpp"
#include "svi_detect.hpp"
#include "treehash.hpp"

#include <array>

namespace bojagi {

uint64_t compute_layer_c_digest(const CalibSuiteResult& calib, const MCConvResult& mc) noexcept {
    uint64_t h = fnv1a64_init();
    char buf[256];

    auto hash_calib = [&](const CalibRecord& r) noexcept {
        char* p = buf;
        p = append_i64(p, r.record_id); *p++ = '|';
        p = append_i64(p, r.slice_id); *p++ = '|';
        p = append_i64(p, r.is_noisy); *p++ = '|';
        p = append_i64(p, r.stream_idx); *p++ = '|';
        p = append_i64(p, r.constrained); *p++ = '|';
        p = append_hex_double(p, r.fit.a); *p++ = '|';
        p = append_hex_double(p, r.fit.b); *p++ = '|';
        p = append_hex_double(p, r.fit.rho); *p++ = '|';
        p = append_hex_double(p, r.fit.m); *p++ = '|';
        p = append_hex_double(p, r.fit.sigma); *p++ = '|';
        p = append_hex_double(p, r.rmse_w); *p++ = '|';
        p = append_i64(p, r.degenerate); *p++ = '|';
        p = append_i64(p, r.det_neg_R); *p++ = '\n';
        const uint64_t d = fnv1a64_update(fnv1a64_init(), buf, static_cast<std::size_t>(p - buf));
        h = fnv1a64_update_u64_be(h, d);
    };

    for (const auto& r : calib.noiseless) hash_calib(r);
    for (const auto& r : calib.noisy) hash_calib(r);

    for (const auto& sr : mc.slices) {
        uint64_t hs = fnv1a64_init();
        for (const auto& rec : sr.records) {
            char* p = buf;
            p = append_i64(p, rec.slice_id); *p++ = '|';
            p = append_i64(p, rec.n_samples); *p++ = '|';
            p = append_i64(p, rec.stream_idx); *p++ = '|';
            p = append_hex_double(p, rec.atm_call_est); *p++ = '\n';
            hs = fnv1a64_update(hs, buf, static_cast<std::size_t>(p - buf));
        }
        char* p = buf;
        p = append_i64(p, sr.slice_id); *p++ = '|';
        p = append_hex_double(p, sr.sd_n[0]); *p++ = '|';
        p = append_hex_double(p, sr.sd_n[1]); *p++ = '|';
        p = append_hex_double(p, sr.sd_n[2]); *p++ = '|';
        p = append_hex_double(p, sr.slope); *p++ = '\n';
        hs = fnv1a64_update(hs, buf, static_cast<std::size_t>(p - buf));
        h = fnv1a64_update_u64_be(h, hs);
    }
    return h;
}

FullRunBundle run_bojagi_bundle(
    bool full_mode,
    uint64_t seed,
    int workers,
    const std::vector<int>* layer_a_block_order,
    const std::string& dump_series_path) {
    init_layer_a_tables();
    init_detector_tables();
    const double* k_tab = get_k_table();

    FullRunBundle out;
    const LayerAConfig cfg_a = build_layer_a_config(full_mode);
    out.layer_a = run_layer_a(cfg_a, workers, layer_a_block_order, dump_series_path);

    const std::vector<SSVISliceSpec> full_b_specs = build_layer_b_specs(true);
    select_ssvi_subsets(full_b_specs, out.s_free, out.s12, out.s64);

    const std::vector<SSVISliceSpec> run_b_specs = full_mode ? full_b_specs : build_layer_b_specs(false);
    const int simpson_n = full_mode ? 200000 : 2000;
    out.layer_b = run_layer_b(run_b_specs, k_tab, kNK, simpson_n, workers);

    std::vector<SSVISliceSpec> c_s64;
    std::vector<SSVISliceSpec> c_s12;
    int cal_streams = 16;
    std::array<int, 3> mc_sizes = {16384, 65536, 262144};
    int mc_streams = 16;
    int cdf_nodes = 32768;

    if (full_mode) {
        c_s64 = out.s64;
        c_s12 = out.s12;
    } else {
        // Small mode: 2 slices (first and last of S12), 2 streams noisy, small MC.
        c_s64 = {out.s12.front(), out.s12.back()};
        c_s12 = {out.s12.front(), out.s12.back()};
        cal_streams = 2;
        mc_sizes = {512, 2048, 8192};
        mc_streams = 4;
        cdf_nodes = 4096;
    }

    out.calib = run_calibration_suite(c_s64, c_s12, seed, cal_streams, k_tab[0], k_tab[kNK - 1], workers);
    out.mc = run_mc_convergence(c_s12, seed, mc_sizes, mc_streams, cdf_nodes, workers);

    out.layer_c_digest = compute_layer_c_digest(out.calib, out.mc);
    out.grid_checksum = combine_three_be(out.layer_a.digest, out.layer_b.digest, out.layer_c_digest);
    return out;
}

uint64_t run_mini_checksum(uint64_t seed, int workers, const std::vector<int>* block_order) {
    FullRunBundle b = run_bojagi_bundle(false, seed, workers, block_order, "");
    return b.grid_checksum;
}

bool check_worker_parity_1248(uint64_t seed, uint64_t& hash_out) {
    const uint64_t h1 = run_mini_checksum(seed, 1, nullptr);
    const uint64_t h2 = run_mini_checksum(seed, 2, nullptr);
    const uint64_t h4 = run_mini_checksum(seed, 4, nullptr);
    const uint64_t h8 = run_mini_checksum(seed, 8, nullptr);
    hash_out = h1;
    return (h1 == h2) && (h2 == h4) && (h4 == h8);
}

}  // namespace bojagi
