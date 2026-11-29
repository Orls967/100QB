#include "vuln_profiles.hpp"
#include "rng.hpp"
#include <algorithm>
#include <cstdio>
#include <sstream>

namespace fed {

const std::array<VulnVectorProfile, NUM_VULN_CLASSES>& vuln_vector_profiles() {
    static const std::array<VulnVectorProfile, NUM_VULN_CLASSES> profiles{{
        {0, "V0_ZERO_CONTROL", 0, 0, 0, 0, 0, 0, {0, 0, 0, 0, 0, 0, 0}},
        {1, "V1_TYPOSQUAT_HOOK", 8200, 9000, 6500, 7400, 8800, 4200, {6800, 9600, 8400, 7900, 6200, 5800, 7200}},
        {2, "V2_PROTO_POLLUTION", 7600, 8400, 7200, 5800, 7600, 6900, {6200, 6500, 6800, 9800, 7400, 6100, 7900}},
        {3, "V3_DESERIALIZE_RCE", 6900, 9500, 9200, 9600, 9800, 8800, {7400, 7200, 8600, 9100, 8900, 7500, 9600}},
        {4, "V4_MAINTAINER_HIJACK", 5800, 7200, 9600, 8200, 9900, 7400, {9800, 9400, 8200, 8600, 7800, 6800, 8100}},
        {5, "V5_BUILD_TAMPER", 5200, 6800, 9400, 7900, 9900, 7200, {7200, 8100, 9900, 8400, 9200, 6400, 8600}},
        {6, "V6_CRYPTO_DOWNGRADE", 6400, 8800, 7800, 9400, 8400, 5600, {7100, 7900, 7600, 7400, 8800, 7200, 8400}},
        {7, "V7_WORMABLE_BASE_IMG", 8800, 9800, 9800, 9500, 9600, 9800, {7600, 8200, 8800, 9200, 9900, 7800, 9900}}
    }};
    return profiles;
}

int64_t compute_effective_exploit_pressure(
    int vuln_class,
    int impact_level,
    int ecosystem_id,
    int step,
    int detect_step) {

    if (vuln_class <= 0 || vuln_class >= NUM_VULN_CLASSES) return 0;
    const auto& vp = vuln_vector_profiles()[vuln_class];
    int eco = std::max(0, std::min(NUM_ECOSYSTEMS - 1, ecosystem_id));
    int64_t base = fp_mul(vp.integrity_impact_fp + vp.availability_impact_fp, 5000);
    int64_t sus = vp.eco_susceptibility_fp[eco];
    int64_t imp_scale = 6000 + static_cast<int64_t>(impact_level) * 2000;
    int64_t raw = fp_mul(fp_mul(base, sus), imp_scale);
    if (step >= detect_step && detect_step > 0) {
        int decay = std::min(5000, (step - detect_step) * 80);
        raw = fp_mul(raw, FP_SCALE - decay);
    }
    return fp_clamp(raw, 0, 20000);
}

std::vector<VulnClassBenchmark> summarize_vuln_classes(
    const std::vector<ScenarioResult>& results) {

    const auto& vspecs = vuln_class_specs();
    std::vector<VulnClassBenchmark> out(NUM_VULN_CLASSES);
    for (int v = 0; v < NUM_VULN_CLASSES; ++v) {
        out[v].vuln_class = v;
        out[v].code = vspecs[v].code;
    }

    for (const auto& r : results) {
        auto& b = out[r.vuln_class];
        b.count += 1;
        b.mean_exposure += static_cast<double>(r.exposure_duration_fp) / FP_SCALE;
        b.mean_disclosure += static_cast<double>(r.disclosure_time_fp) / FP_SCALE;
        b.mean_patch_avail += static_cast<double>(r.patch_avail_time_fp) / FP_SCALE;
        b.mean_affected += static_cast<double>(r.affected_entities);
        b.mean_trans_vuln += static_cast<double>(r.transitive_vuln_deps);
        b.mean_downtime += static_cast<double>(r.downtime_fp) / FP_SCALE;
        b.mean_cost += static_cast<double>(r.cost_fp) / FP_SCALE;
    }

    for (auto& b : out) {
        double c = std::max(1, b.count);
        b.mean_exposure /= c;
        b.mean_disclosure /= c;
        b.mean_patch_avail /= c;
        b.mean_affected /= c;
        b.mean_trans_vuln /= c;
        b.mean_downtime /= c;
        b.mean_cost /= c;
    }
    return out;
}

std::string format_vuln_class_benchmarks_csv(
    const std::vector<VulnClassBenchmark>& rows) {

    std::ostringstream os;
    os << "vuln_class,code,count,mean_exposure,mean_disclosure,mean_patch_avail,mean_affected,mean_trans_vuln,mean_downtime,mean_cost\n";
    for (const auto& b : rows) {
        char buf[256];
        std::snprintf(buf, sizeof(buf),
                      "%d,%s,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
                      b.vuln_class, b.code.c_str(), b.count,
                      b.mean_exposure, b.mean_disclosure, b.mean_patch_avail,
                      b.mean_affected, b.mean_trans_vuln, b.mean_downtime, b.mean_cost);
        os << buf;
    }
    return os.str();
}

} // namespace fed
