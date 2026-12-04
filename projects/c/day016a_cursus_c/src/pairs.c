#include "pairs.h"
#include <string.h>

static const char *GATE_NAMES[CR_GATE_COUNT] = {
    "candidate_routed",
    "wrong_stage",
    "no_route",
    "capacity_full",
    "missed_handoff"
};

int cr_verify_graph_invariants(const cr_graph_t *g) {
    for (int32_t i = 0; i < CR_NUM_CLUSTERS; ++i) {
        if (g->dist_su[i][i] != 6) return 0;
        for (int32_t j = 0; j < CR_NUM_CLUSTERS; ++j) {
            if (g->dist_su[i][j] != g->dist_su[j][i]) return 0;
            if (g->dist_su[i][j] < 6 || g->dist_su[i][j] > 96) return 0;
        }
    }
    for (int32_t h1 = 0; h1 < CR_NUM_HUBS; ++h1) {
        if (!g->adj[h1][h1] || g->leg_cap[h1][h1] <= 0) return 0;
        for (int32_t h2 = 0; h2 < CR_NUM_HUBS; ++h2) {
            if (g->adj[h1][h2] != g->adj[h2][h1]) return 0;
            if (g->adj[h1][h2] && g->leg_cap[h1][h2] <= 0) return 0;
        }
    }
    return 1;
}

const char *cr_gate_name(cr_pair_gate_t gate) {
    if (gate < 0 || gate >= CR_GATE_COUNT) return "unknown";
    return GATE_NAMES[gate];
}

void cr_graph_init(cr_graph_t *g) {
    memset(g, 0, sizeof(*g));
    for (int32_t i = 0; i < CR_NUM_CLUSTERS; ++i) {
        for (int32_t j = 0; j < CR_NUM_CLUSTERS; ++j) {
            if (i == j) {
                g->dist_su[i][j] = 6;
            } else {
                int32_t d = (i > j) ? (i - j) : (j - i);
                int32_t remote = (i >= 8 || j >= 8) ? 24 : 0;
                g->dist_su[i][j] = 10 + d * 6 + remote;
                if (g->dist_su[i][j] > 96) g->dist_su[i][j] = 96;
            }
        }
    }
    for (int32_t h1 = 0; h1 < CR_NUM_HUBS; ++h1) {
        for (int32_t h2 = 0; h2 < CR_NUM_HUBS; ++h2) {
            int32_t diff = (h1 > h2) ? (h1 - h2) : (h2 - h1);
            g->adj[h1][h2] = (diff <= 2 || (h1 == 0 && h2 == 5) || (h1 == 5 && h2 == 0)) ? 1 : 0;
            g->leg_cap[h1][h2] = g->adj[h1][h2] ? (28 - diff * 3) : 0;
        }
    }
}

void cr_eval_all_pairs(const cr_registry_t *reg,
                       const cr_graph_t *g,
                       cr_pair_scratch_t *scratch,
                       int32_t relay_period_q10,
                       int32_t cap_mult_q10,
                       int32_t dis_profile,
                       int32_t rule_id,
                       int32_t pol_id,
                       int32_t hole_u,
                       int32_t hole_v,
                       int32_t sens_hub_edge,
                       cr_pairs_result_t *out) {
    memset(scratch->bitmap, 0, sizeof(scratch->bitmap));
    memset(out, 0, sizeof(*out));
    out->expected_pairs = CR_DIRECTED_PAIRS;

    int32_t effective_cap_q10 = cap_mult_q10;
    if (pol_id == 1) effective_cap_q10 = (effective_cap_q10 * 9) / 10;
    if (pol_id == 6) effective_cap_q10 = (effective_cap_q10 * 12) / 10;
    if (pol_id == 8) effective_cap_q10 = (effective_cap_q10 * 95) / 100;

    int32_t dis_cut_hub = (dis_profile == 3 || dis_profile == 8 || dis_profile == 9) ? (dis_profile % CR_NUM_HUBS) : -1;
    uint64_t h = 14695981039346656037ULL;

    for (int32_t u = 0; u < CR_NUM_ENTITIES; ++u) {
        const cr_entity_t *eu = &reg->entities[u];
        cr_flow_stage_t su = eu->stage;
        int32_t hu = eu->hub_idx;
        int32_t cu = eu->cluster_idx;
        int32_t cap_u = (eu->capacity * effective_cap_q10) / 10;
        uint64_t row_base = (uint64_t)u * CR_NUM_ENTITIES;

        for (int32_t v = 0; v < CR_NUM_ENTITIES; ++v) {
            if (u == v) {
                out->self_pairs++;
                continue;
            }
            if (!(u == hole_u && v == hole_v)) {
                uint64_t bit_idx = row_base + (uint64_t)v;
                scratch->bitmap[bit_idx >> 6] |= (1ULL << (bit_idx & 63U));
            }
            out->observed_pairs++;

            const cr_entity_t *ev = &reg->entities[v];
            cr_flow_stage_t sv = ev->stage;
            int32_t hv = ev->hub_idx;
            int32_t cv = ev->cluster_idx;

            int valid_stage = ((su == CR_STAGE_ORIGIN && sv == CR_STAGE_CONSOLIDATION) ||
                               (su == CR_STAGE_CONSOLIDATION && sv == CR_STAGE_RELAY) ||
                               (su == CR_STAGE_RELAY && sv == CR_STAGE_HANDOFF) ||
                               (su == CR_STAGE_CONSOLIDATION && sv == CR_STAGE_HANDOFF && hu == hv) ||
                               (su == CR_STAGE_ORIGIN && sv == CR_STAGE_RELAY && hu == hv));

            cr_pair_gate_t gate;
            if (!valid_stage) {
                gate = CR_GATE_WRONG_STAGE;
            } else {
                uint8_t has_edge = g->adj[hu][hv];
                if (sens_hub_edge && hu == 0 && hv == 2) has_edge = 0;
                if (pol_id == 5 && !has_edge && ((hu + hv) % 2 == 0)) has_edge = 1;
                if (!has_edge || (dis_cut_hub >= 0 && hu == dis_cut_hub && hv != hu)) {
                    gate = CR_GATE_NO_ROUTE;
                } else {
                    int32_t cap_v = (ev->capacity * effective_cap_q10) / 10;
                    int32_t min_cap = (cap_u < cap_v) ? cap_u : cap_v;
                    int32_t dist = g->dist_su[cu][cv];
                    int32_t load_req = 12 + (dist >> 3) + (rule_id == 2 ? 1 : 0);
                    if (min_cap < load_req) {
                        gate = CR_GATE_CAP_FULL;
                    } else {
                        int32_t transit_q10 = (dist * 10) / 16;
                        int32_t slot_diff = (ev->relay_slot - eu->relay_slot + 6) % 6;
                        int32_t arrival_q10 = transit_q10 + slot_diff * 4;
                        int32_t eff_rel_q10 = (pol_id == 1 || pol_id == 8) ? (relay_period_q10 * 7) / 10 : relay_period_q10;
                        if (arrival_q10 > eff_rel_q10 * 3 + 12) {
                            gate = CR_GATE_MISSED_HANDOFF;
                        } else {
                            gate = CR_GATE_ROUTED;
                        }
                    }
                }
            }
            out->gate_counts[gate]++;
            if ((v & 63) == 0) {
                h ^= ((uint64_t)gate + ((uint64_t)u << 4) + (uint64_t)v);
                h *= 1099511628211ULL;
            }
        }
    }

    uint64_t set_bits = 0;
    for (int32_t w = 0; w < CR_BITMAP_WORDS; ++w) {
        uint64_t x = scratch->bitmap[w];
        x = x - ((x >> 1) & 0x5555555555555555ULL);
        x = (x & 0x3333333333333333ULL) + ((x >> 2) & 0x3333333333333333ULL);
        x = (x + (x >> 4)) & 0x0f0f0f0f0f0f0f0fULL;
        set_bits += (x * 0x0101010101010101ULL) >> 56;
    }
    out->missing_pairs = (CR_DIRECTED_PAIRS >= set_bits) ? (CR_DIRECTED_PAIRS - set_bits) : 0;
    out->pair_fnv1a = h;
}
