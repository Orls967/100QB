#include "model.hpp"
#include "rng.hpp"
#include <algorithm>
#include <array>

namespace fed {

ScenarioResult simulate_scenario(
    const ScenarioParams& params,
    const Registry& reg,
    const DepGraph& graph,
    std::vector<InteractionEvent>* trace_out) {

    ScenarioResult res;
    res.sc_num = params.sc_num;
    res.scenario_id = params.scenario_id;
    res.vuln_class = params.vuln_class;
    res.impact_level = params.impact_level;
    res.disc_policy = params.disc_policy;
    res.patch_cap = params.patch_cap;
    res.interop_regime = params.interop_regime;
    res.lag_profile = params.lag_profile;
    res.policy_id = params.policy_id;

    const auto& vspec = vuln_class_specs()[params.vuln_class];
    const auto& pol = policy_specs()[params.policy_id];
    const bool vuln_active = !vspec.zero_control;

    SplitMix64 rng(params.seed ^ (static_cast<uint64_t>(params.sc_num + 1) * 0x9e3779b97f4a7c15ULL));

    std::array<EntityRuntimeState, NUM_ENTITIES> states{};
    for (int i = 0; i < NUM_ENTITIES; ++i) {
        states[i].attestation_trust_fp = reg.entities[i].trust_score_fp;
        states[i].compat_score_fp = 9000;
        states[i].state_digest_u64 = FNV_OFFSET ^ static_cast<uint64_t>(i);
    }

    // Seed initial compromise on 1..5 upstream SourceForge/Registry/Build nodes if vuln_active
    int initial_seeds = 0;
    if (vuln_active) {
        initial_seeds = 1 + (params.impact_level / 2);
        for (int s = 0; s < initial_seeds; ++s) {
            int node = (params.vuln_class * 11 + s * 17) % 74; // E0/E1 upstream
            states[node].compromised = true;
            states[node].exposure_fp = FP_SCALE;
        }
    }

    // Factor tables (fixed-point FP_SCALE = 10000)
    static constexpr std::array<int64_t, NUM_IMPACT_LEVELS> impact_mult{5500, 7500, 10000, 12800, 15500};
    static constexpr std::array<int64_t, NUM_DISC_POLICIES> disc_lag_mult{7000, 9000, 10500, 12500};
    static constexpr std::array<int64_t, NUM_PATCH_CAPS> patch_cap_mult{6500, 9000, 11500, 14500};
    static constexpr std::array<int64_t, NUM_INTEROP_REGIMES> interop_mult{7200, 8800, 10400, 12000};
    static constexpr std::array<int64_t, NUM_LAG_PROFILES> lag_steps{2, 5, 9, 14, 20, 28, 38, 50};

    int64_t imp = impact_mult[params.impact_level];
    int64_t pcap = patch_cap_mult[params.patch_cap];
    int64_t iop = interop_mult[params.interop_regime];
    int64_t base_lag = lag_steps[params.lag_profile];

    int detect_step = vuln_active ? static_cast<int>(fp_clamp(
        (base_lag * 6000 + fp_mul(vspec.stealth_fp, 8000)) / FP_SCALE -
        static_cast<int>(pol.disclosure_accel_fp / 1200), 2, 110)) : 0;
    int disclosure_step = vuln_active ? static_cast<int>(fp_clamp(
        detect_step + static_cast<int>((4 * disc_lag_mult[params.disc_policy]) / FP_SCALE) + 1,
        detect_step + 1, 125)) : 0;
    int patch_ready_step = vuln_active ? static_cast<int>(fp_clamp(
        disclosure_step + static_cast<int>(fp_div(vspec.patch_complexity_fp * 14, pcap)) + 2,
        disclosure_step + 2, 138)) : 0;
    int yank_step = vuln_active ? static_cast<int>(fp_clamp(
        disclosure_step + 2 + static_cast<int>(base_lag / 5) - static_cast<int>(pol.quarantine_strength_fp / 1500),
        disclosure_step + 1, 140)) : 0;
    int prod_rollout_step = vuln_active ? static_cast<int>(fp_clamp(
        patch_ready_step + 2 + static_cast<int>(base_lag / 6) - static_cast<int>(pol.rollout_sync_fp / 1800),
        patch_ready_step + 1, 143)) : 0;

    PairCoverageBitmap bitmap;
    uint64_t event_id = 1;
    uint64_t interaction_digest = FNV_OFFSET;

    // Accumulators across 144 steps
    int64_t sum_prod_exposure = 0;
    int64_t sum_downtime = 0;
    int64_t sum_role_load = 0;
    int held_artifacts = 0;
    int images_revoked = 0;
    int rollbacks = 0;
    int false_positives = 0;
    int true_positives = 0;

    // 144-step simulation loop; all 65,280 directed pairs are partitioned across steps 0..143
    for (int t = 0; t < NUM_STEPS; ++t) {
        // 1) Process scheduled all-pairs directed interactions for step t
        for (int pair_idx = t; pair_idx < DIRECTED_PAIRS; pair_idx += NUM_STEPS) {
            int from = pair_idx / (NUM_ENTITIES - 1);
            int rem = pair_idx % (NUM_ENTITIES - 1);
            int to = (rem >= from) ? (rem + 1) : rem;
            apply_directed_interaction(
                event_id++, t, from, to, params.policy_id, params.interop_regime,
                vuln_active, reg, states, bitmap, interaction_digest, trace_out);
        }

        if (!vuln_active) {
            continue;
        }

        // 2) Transitive dependency spread prior to containment/patch
        if (t < prod_rollout_step) {
            int64_t spread_prob = fp_mul(vspec.fanout_fp, imp) / 8;
            if (t >= yank_step) {
                spread_prob = fp_mul(spread_prob, FP_SCALE - fp_clamp(pol.quarantine_strength_fp + pol.dep_clamp_fp, 0, 8500));
            }
            for (const auto& edge : graph.edges) {
                if (states[edge.from].compromised && !states[edge.to].compromised && !states[edge.to].quarantined) {
                    int64_t r = rng.next_fp_unit();
                    int64_t p = fp_mul(spread_prob, edge.weight_fp);
                    if (r < p) {
                        states[edge.to].compromised = true;
                        states[edge.to].exposure_fp = FP_SCALE;
                    }
                }
            }
        }

        // 3) Ecosystem-specific step responses
        if (t >= detect_step) {
            int fp_chance = static_cast<int>(pol.false_positive_risk_fp / 10);
            if (static_cast<int>(rng.next_fp_unit()) < fp_chance) {
                false_positives += 1;
            } else {
                true_positives += 1;
            }
        }

        if (t >= disclosure_step) {
            for (int i = 0; i < NUM_ENTITIES; ++i) {
                states[i].advisory_awareness_fp = fp_clamp(
                    states[i].advisory_awareness_fp + fp_mul(400, iop) / 10, 0, FP_SCALE);
            }
        }

        if (t >= yank_step) {
            // E1 Registry yank + E2 Build Foundry hold + E4 Image Harbor revocation
            for (int i = 0; i < NUM_ENTITIES; ++i) {
                int eco = reg.entities[i].ecosystem_id;
                if (states[i].compromised && !states[i].quarantined) {
                    int64_t hold_p = (pol.quarantine_strength_fp + pol.build_gate_fp) / 12;
                    if (rng.next_fp_unit() < hold_p) {
                        states[i].quarantined = true;
                        if (eco == 2 || eco == 1) held_artifacts += 1;
                        if (eco == 4) images_revoked += 1;
                    }
                }
            }
        }

        if (t >= patch_ready_step) {
            for (int i = 0; i < NUM_ENTITIES; ++i) {
                if (states[i].compromised && states[i].patched_fp < FP_SCALE) {
                    int64_t rate = fp_mul(pcap, reg.entities[i].patch_skill_fp) / 18;
                    if (t >= prod_rollout_step) {
                        rate = fp_mul(rate, 12000 + pol.rollout_sync_fp / 2);
                    }
                    states[i].patched_fp = fp_clamp(states[i].patched_fp + rate, 0, FP_SCALE);
                    states[i].exposure_fp = FP_SCALE - states[i].patched_fp;
                    if (states[i].patched_fp >= FP_SCALE && rng.next_fp_unit() < (400 - pol.recovery_balance_fp / 20)) {
                        states[i].rolled_back = true;
                        rollbacks += 1;
                        states[i].patched_fp = 6500;
                    }
                }
            }
        }

        // 4) Production Frontline (E6) exposure & downtime accounting
        int e6_exposed = 0;
        int e6_down = 0;
        for (int i = 0; i < NUM_ENTITIES; ++i) {
            if (reg.entities[i].ecosystem_id == 6) {
                if (states[i].compromised && states[i].exposure_fp > 1000) {
                    e6_exposed += 1;
                }
                if (states[i].quarantined || states[i].rolled_back) {
                    e6_down += 1;
                }
            }
        }
        sum_prod_exposure += static_cast<int64_t>(e6_exposed) * FP_SCALE / 36;
        sum_downtime += static_cast<int64_t>(e6_down) * FP_SCALE / 36;
        sum_role_load += static_cast<int64_t>(e6_exposed + held_artifacts) * 25;
    }

    PairAudit pa = bitmap.audit();
    res.directed_pairs_covered = pa.covered_pairs;
    res.missing_pairs = pa.missing_pairs;
    res.self_pairs = pa.self_pairs;
    res.total_interactions = event_id - 1;
    res.interaction_digest_u64 = interaction_digest;

    if (!vuln_active) {
        return res;
    }

    int affected = 0;
    int trans_vuln = 0;
    int e6_patched = 0;
    int64_t e3_adopt_sum = 0;
    for (int i = 0; i < NUM_ENTITIES; ++i) {
        if (states[i].compromised) affected += 1;
        if (states[i].compromised && states[i].exposure_fp > 2000) trans_vuln += 1;
        if (reg.entities[i].ecosystem_id == 3) {
            e3_adopt_sum += states[i].compromised ? states[i].patched_fp : FP_SCALE;
        }
        if (reg.entities[i].ecosystem_id == 6 && (!states[i].compromised || states[i].patched_fp >= 8000)) {
            e6_patched += 1;
        }
    }

    res.affected_entities = affected;
    res.transitive_vuln_deps = trans_vuln;
    res.blocked_artifacts = held_artifacts + images_revoked;
    res.exposure_duration_fp = sum_prod_exposure / NUM_STEPS;
    res.disclosure_time_fp = static_cast<int64_t>(disclosure_step) * FP_SCALE;
    res.patch_avail_time_fp = static_cast<int64_t>(patch_ready_step) * FP_SCALE;
    res.patch_prod_time_fp = static_cast<int64_t>(prod_rollout_step) * FP_SCALE;
    int total_alerts = true_positives + false_positives;
    res.false_positive_rate_fp = (total_alerts > 0)
        ? fp_div(static_cast<int64_t>(false_positives) * FP_SCALE, static_cast<int64_t>(total_alerts) * FP_SCALE)
        : 0;
    res.downtime_fp = sum_downtime / NUM_STEPS;
    res.availability_fp = fp_clamp(FP_SCALE - res.downtime_fp, 0, FP_SCALE);
    res.cost_fp = pol.base_cost_fp + static_cast<int64_t>(affected) * 180 + static_cast<int64_t>(rollbacks) * 420;
    res.max_role_load_fp = fp_clamp(sum_role_load / NUM_STEPS + static_cast<int64_t>(pol.base_cost_fp / 2), 0, 50000);

    // 7 Ecosystem-specific benchmark metrics
    res.e0_patch_avail_step_fp = res.patch_avail_time_fp;
    res.e1_yank_update_step_fp = static_cast<int64_t>(yank_step) * FP_SCALE;
    res.e2_held_artifacts_fp = static_cast<int64_t>(held_artifacts) * FP_SCALE;
    res.e3_transitive_exposed_fp = static_cast<int64_t>(trans_vuln) * FP_SCALE;
    res.e4_images_revoked_fp = static_cast<int64_t>(images_revoked) * FP_SCALE;
    res.e5_detect_step_fp = static_cast<int64_t>(detect_step) * FP_SCALE;
    res.e6_prod_exposure_fp = res.exposure_duration_fp;

    res.e2_repro_build_rate_fp = fp_clamp(7500 + pol.build_gate_fp / 2, 0, FP_SCALE);
    res.e3_safe_adopt_rate_fp = e3_adopt_sum / 37;
    res.e4_sig_valid_rate_fp = fp_clamp(8200 + (pol.build_gate_fp + pol.quarantine_strength_fp) / 5, 0, FP_SCALE);
    res.e5_precision_fp = FP_SCALE - res.false_positive_rate_fp;
    res.e6_patch_rate_fp = fp_div(static_cast<int64_t>(e6_patched) * FP_SCALE, 36 * FP_SCALE);

    return res;
}

} // namespace fed
