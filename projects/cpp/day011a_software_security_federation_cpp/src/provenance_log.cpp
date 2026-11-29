#include "provenance_log.hpp"
#include "rng.hpp"
#include <algorithm>
#include <cstdio>
#include <sstream>

namespace fed {

std::vector<ProvenanceAttestation> build_provenance_attestations(
    const std::vector<ScenarioResult>& results) {

    std::vector<ProvenanceAttestation> out;
    size_t n = std::min<size_t>(results.size(), 64);
    out.reserve(n);
    for (size_t i = 0; i < n; ++i) {
        const auto& r = results[i];
        char abuf[32];
        std::snprintf(abuf, sizeof(abuf), "ART-%05d", r.sc_num);
        ProvenanceAttestation pa;
        pa.artifact_id = abuf;
        pa.builder_entity = 74 + (r.sc_num % 37);
        pa.repro_score_fp = r.e2_repro_build_rate_fp;
        pa.hermetic_ok = (r.e2_repro_build_rate_fp >= 7000);
        pa.signature_valid = (r.e4_sig_valid_rate_fp >= 8000);
        pa.digest_u64 = r.interaction_digest_u64 ^ static_cast<uint64_t>(r.sc_num);
        out.push_back(std::move(pa));
    }
    return out;
}

std::string format_provenance_attestations_csv(
    const std::vector<ProvenanceAttestation>& rows) {

    std::ostringstream os;
    os << "artifact_id,builder_entity,repro_score,hermetic_ok,signature_valid,digest_hex\n";
    for (const auto& p : rows) {
        os << p.artifact_id << "," << p.builder_entity << "," << fmt_fp4(p.repro_score_fp) << ","
           << (p.hermetic_ok ? "true" : "false") << "," << (p.signature_valid ? "true" : "false")
           << "," << hex_u64(p.digest_u64) << "\n";
    }
    return os.str();
}

} // namespace fed
