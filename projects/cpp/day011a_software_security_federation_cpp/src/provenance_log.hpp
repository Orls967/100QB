#pragma once
#include "config.hpp"
#include "model.hpp"
#include <string>
#include <vector>

namespace fed {

struct ProvenanceAttestation {
    std::string artifact_id;
    int builder_entity;
    int64_t repro_score_fp;
    bool hermetic_ok;
    bool signature_valid;
    uint64_t digest_u64;
};

std::vector<ProvenanceAttestation> build_provenance_attestations(
    const std::vector<ScenarioResult>& results);

std::string format_provenance_attestations_csv(
    const std::vector<ProvenanceAttestation>& rows);

} // namespace fed
