#include "interaction.hpp"
#include "rng.hpp"
#include "role_interaction_rules.hpp"

namespace fed {

const char* interaction_type_name(InteractionType t) {
    switch (t) {
        case InteractionType::AdvisoryDigest: return "ADVISORY_DIGEST";
        case InteractionType::AttestationSync: return "ATTESTATION_SYNC";
        case InteractionType::CompatCheck: return "COMPAT_CHECK";
        case InteractionType::PatchSignal: return "PATCH_SIGNAL";
        case InteractionType::QuarantineNotice: return "QUARANTINE_NOTICE";
        case InteractionType::RolloutAck: return "ROLLOUT_ACK";
    }
    return "UNKNOWN";
}

PairAudit PairCoverageBitmap::audit() const {
    PairAudit res;
    for (int i = 0; i < NUM_ENTITIES; ++i) {
        int base = i << 8;
        for (int w = 0; w < 4; ++w) {
            uint64_t word = bits_[static_cast<size_t>((base >> 6) + w)];
            int self_bit = (i >> 6 == w) ? (i & 63) : -1;
            if (self_bit >= 0 && ((word >> self_bit) & 1ULL)) {
                res.self_pairs += 1;
                word &= ~(1ULL << self_bit);
            }
            res.covered_pairs += __builtin_popcountll(word);
        }
    }
    res.missing_pairs = DIRECTED_PAIRS - res.covered_pairs;
    return res;
}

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
    std::vector<InteractionEvent>* trace_out) {

    bitmap.mark(from_entity, to_entity);

    const auto& src_spec = reg.entities[from_entity];
    const auto& dst_spec = reg.entities[to_entity];
    const auto& src_role = reg.roles[src_spec.role_id];
    const auto& dst_role = reg.roles[dst_spec.role_id];
    const auto& pol = policy_specs()[policy_id];
    auto& src = states[from_entity];
    auto& dst = states[to_entity];

    // Interop regime multiplier: 0.65, 0.82, 0.96, 1.12
    static constexpr std::array<int64_t, NUM_INTEROP_REGIMES> interop_mult{6500, 8200, 9600, 11200};
    int64_t imult = interop_mult[interop_regime];
    int64_t cross_eco = (src_spec.ecosystem_id == dst_spec.ecosystem_id) ? 10500 : imult;

    const auto& rule = lookup_role_group_rule(src_role.group_id, dst_role.group_id);
    int type_idx = (static_cast<int>(rule.preferred_type) + step) % 6;
    auto itype = static_cast<InteractionType>(type_idx);

    int64_t payload = 0;
    int64_t delta = 0;
    if (!vuln_active) {
        // Healthy baseline digest / attestation / compat handshake
        payload = fp_mul(src.attestation_trust_fp, cross_eco);
        delta = (payload - dst.attestation_trust_fp) / 64;
        dst.attestation_trust_fp = fp_clamp(dst.attestation_trust_fp + delta, 5000, 10000);
        dst.compat_score_fp = fp_clamp(dst.compat_score_fp + ((src.compat_score_fp - dst.compat_score_fp) / 64), 6000, 10000);
    } else {
        switch (itype) {
            case InteractionType::AdvisoryDigest: {
                payload = fp_mul(src.advisory_awareness_fp + src_role.disclosure_w_fp / 8, cross_eco);
                int64_t gain = fp_mul(payload, 1400 + pol.disclosure_accel_fp / 4) / 32;
                delta = gain;
                dst.advisory_awareness_fp = fp_clamp(dst.advisory_awareness_fp + gain, 0, FP_SCALE);
                break;
            }
            case InteractionType::AttestationSync: {
                payload = fp_mul(src.attestation_trust_fp, fp_mul(src_role.validation_w_fp, cross_eco));
                delta = (payload / 16 - dst.attestation_trust_fp / 16) + (pol.build_gate_fp / 128);
                dst.attestation_trust_fp = fp_clamp(dst.attestation_trust_fp + delta, 2000, FP_SCALE);
                break;
            }
            case InteractionType::CompatCheck: {
                payload = fp_mul(src.compat_score_fp, dst_role.validation_w_fp);
                delta = (src_role.patch_w_fp - dst_role.deploy_w_fp) / 128 + (pol.dep_clamp_fp / 128);
                dst.compat_score_fp = fp_clamp(dst.compat_score_fp + delta, 3000, FP_SCALE);
                break;
            }
            case InteractionType::PatchSignal: {
                payload = fp_mul(src.patch_signal_fp + src_role.patch_w_fp / 10, cross_eco);
                delta = fp_mul(payload, 1200 + pol.reach_priority_fp / 4) / 32;
                dst.patch_signal_fp = fp_clamp(dst.patch_signal_fp + delta, 0, FP_SCALE);
                break;
            }
            case InteractionType::QuarantineNotice: {
                payload = fp_mul(src_role.block_w_fp, cross_eco);
                delta = (src.quarantined ? 450 : 120) + (pol.quarantine_strength_fp / 16);
                dst.quarantine_pressure_fp = fp_clamp(dst.quarantine_pressure_fp + delta, 0, FP_SCALE);
                break;
            }
            case InteractionType::RolloutAck: {
                payload = fp_mul(src.patched_fp, cross_eco);
                delta = fp_mul(payload, 1000 + pol.rollout_sync_fp / 4) / 32;
                dst.patched_fp = fp_clamp(dst.patched_fp + delta / 4, 0, FP_SCALE);
                break;
            }
        }
    }

    src.tx_count += 1;
    dst.rx_count += 1;
    uint64_t mix = (event_id * 0x9e3779b97f4a7c15ULL) ^
                   (static_cast<uint64_t>(from_entity) << 16) ^
                   (static_cast<uint64_t>(to_entity) << 8) ^
                   static_cast<uint64_t>(type_idx) ^
                   static_cast<uint64_t>(delta & 0xFFFF);
    dst.state_digest_u64 ^= mix;
    dst.state_digest_u64 *= FNV_PRIME;
    interaction_digest_u64 ^= dst.state_digest_u64;
    interaction_digest_u64 *= FNV_PRIME;

    if (trace_out != nullptr) {
        trace_out->push_back({event_id, step, from_entity, to_entity, itype, payload, delta});
    }
}

} // namespace fed
