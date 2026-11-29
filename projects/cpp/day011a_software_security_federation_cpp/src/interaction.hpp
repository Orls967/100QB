#pragma once
#include "config.hpp"
#include "registry.hpp"
#include <array>
#include <cstdint>
#include <vector>

namespace fed {

enum class InteractionType : int {
    AdvisoryDigest = 0,
    AttestationSync = 1,
    CompatCheck = 2,
    PatchSignal = 3,
    QuarantineNotice = 4,
    RolloutAck = 5
};

const char* interaction_type_name(InteractionType t);

struct PairAudit {
    int covered_pairs = 0;
    int missing_pairs = 0;
    int self_pairs = 0;
};

class PairCoverageBitmap {
public:
    PairCoverageBitmap() { bits_.fill(0ULL); }
    inline void mark(int from, int to) {
        int idx = (from << 8) | to;
        bits_[static_cast<size_t>(idx >> 6)] |= (1ULL << (idx & 63));
    }
    PairAudit audit() const;
private:
    std::array<uint64_t, (NUM_ENTITIES * NUM_ENTITIES) / 64> bits_{};
};

struct InteractionEvent {
    uint64_t event_id;
    int step;
    int from_entity;
    int to_entity;
    InteractionType type;
    int64_t payload_fp;
    int64_t effect_delta_fp;
};

struct EntityRuntimeState {
    int64_t advisory_awareness_fp = 0;
    int64_t attestation_trust_fp = 8000;
    int64_t compat_score_fp = 9000;
    int64_t patch_signal_fp = 0;
    int64_t quarantine_pressure_fp = 0;
    int64_t exposure_fp = 0;
    int64_t patched_fp = 0;
    bool compromised = false;
    bool quarantined = false;
    bool rolled_back = false;
    int tx_count = 0;
    int rx_count = 0;
    uint64_t state_digest_u64 = 0;
};

void apply_directed_interaction(
    uint64_t event_id,
    int step,
    int from_entity,
    int to_entity,
    int policy_id,
    int interop_regime,
    bool vuln_active,
    const Registry& reg,
    std::array<EntityRuntimeState, NUM_ENTITIES>& states,
    PairCoverageBitmap& bitmap,
    uint64_t& interaction_digest_u64,
    std::vector<InteractionEvent>* trace_out);

} // namespace fed
