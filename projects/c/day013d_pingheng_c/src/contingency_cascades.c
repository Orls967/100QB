#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int u;
    int v;
    double limit_mw;
    double flow_mw;
    int alive;
    int critical_rank;
} CascadeEdge;

static int count_islands_and_balance(int n, int ne, const CascadeEdge *edges,
                                     const double *inj, double *out_max_imbal,
                                     double *out_island_shed_mw) {
    int visited[PH_NUM_ECOSYSTEMS] = {0};
    int queue[PH_NUM_ECOSYSTEMS];
    int islands = 0;
    double max_imb = 0.0;
    double tot_shed = 0.0;

    for (int start = 0; start < n; ++start) {
        if (visited[start]) continue;
        islands++;
        int head = 0, tail = 0;
        queue[tail++] = start;
        visited[start] = 1;
        double comp_imb = 0.0;
        int comp_sz = 0;

        while (head < tail) {
            int cur = queue[head++];
            comp_imb += inj[cur];
            comp_sz++;
            for (int e = 0; e < ne; ++e) {
                if (!edges[e].alive) continue;
                int nxt = -1;
                if (edges[e].u == cur) nxt = edges[e].v;
                else if (edges[e].v == cur) nxt = edges[e].u;
                if (nxt >= 0 && !visited[nxt]) {
                    visited[nxt] = 1;
                    queue[tail++] = nxt;
                }
            }
        }
        if (fabs(comp_imb) > max_imb) max_imb = fabs(comp_imb);
        if (comp_imb < 0.0 && comp_sz < n) {
            tot_shed += -comp_imb * 0.45;
        }
    }
    if (out_max_imbal) *out_max_imbal = max_imb;
    if (out_island_shed_mw) *out_island_shed_mw = tot_shed;
    return islands;
}

static void build_cascade_graph(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                const PhGridCapRegime *kr, const PhPolicySpec *ps,
                                CascadeEdge edges[PH_NUM_ECOSYSTEMS * 2], int *out_ne) {
    const int n = PH_NUM_ECOSYSTEMS;
    int ne = 0;
    for (int i = 0; i < n; ++i) {
        int next = (i + 1) % n;
        int chord = (i + 11) % n;
        double cap_i = (double)reg->ecosystems[i].base_capacity_mw;
        double cap_n = (double)reg->ecosystems[next].base_capacity_mw;
        double cap_c = (double)reg->ecosystems[chord].base_capacity_mw;

        edges[ne].u = i;
        edges[ne].v = next;
        edges[ne].limit_mw = (cap_i + cap_n) * 0.45 * kr->cap_mult * dp->line_cap_mult *
                             (1.0 + 0.18 * ps->interconnector_coord);
        edges[ne].flow_mw = (cap_i - cap_n) * 0.35 * dp->demand_mult;
        edges[ne].alive = 1;
        edges[ne].critical_rank = (i == 29 || i == 31) ? 1 : 2;
        ne++;

        edges[ne].u = i;
        edges[ne].v = chord;
        edges[ne].limit_mw = (cap_i + cap_c) * 0.35 * kr->cap_mult * dp->line_cap_mult *
                             (1.0 + 0.22 * ps->interconnector_coord);
        edges[ne].flow_mw = (cap_i - cap_c) * 0.25 * dp->demand_mult;
        edges[ne].alive = 1;
        edges[ne].critical_rank = (i == 31) ? 1 : 3;
        ne++;
    }
    *out_ne = ne;
}

static void redistribute_tripped_flow(int ne, CascadeEdge *edges, int tripped_idx,
                                      const PhPolicySpec *ps) {
    int u = edges[tripped_idx].u;
    int v = edges[tripped_idx].v;
    double flow = edges[tripped_idx].flow_mw;
    int deg = 0;
    for (int nb = 0; nb < ne; ++nb) {
        if (edges[nb].alive && (edges[nb].u == u || edges[nb].v == v || edges[nb].u == v || edges[nb].v == u)) {
            deg++;
        }
    }
    if (deg == 0) return;
    double share = (flow / (double)deg) * (1.0 - 0.25 * ps->nodal_relief);
    for (int nb = 0; nb < ne; ++nb) {
        if (edges[nb].alive && (edges[nb].u == u || edges[nb].v == v || edges[nb].u == v || edges[nb].v == u)) {
            edges[nb].flow_mw += share;
        }
    }
}

void ph_contingency_cascade_sim(const PhRegistry *reg, const PhModelTables *mt,
                                int d, int m, int k, int p, int init_outage_bus,
                                PhCascadeResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhGridCapRegime *kr = &mt->caps[k];
    const PhPolicySpec *ps = &mt->policies[p];

    const int n = PH_NUM_ECOSYSTEMS;
    CascadeEdge edges[PH_NUM_ECOSYSTEMS * 2];
    int ne = 0;
    build_cascade_graph(reg, dp, kr, ps, edges, &ne);

    double inj[PH_NUM_ECOSYSTEMS];
    for (int i = 0; i < n; ++i) {
        const PhEcoRule *er = &reg->ecosystems[i];
        double sup = (double)er->base_capacity_mw * er->supply_scale;
        if (er->category == ECO_CAT_VRE) sup *= dp->vre_mult * (0.6 + 0.4 * (double)mr->vre_share_pct / 100.0);
        double dem = (double)er->base_capacity_mw * er->demand_scale * dp->demand_mult * (1.0 - 0.14 * ps->dr_peak_shave);
        inj[i] = sup - dem;
    }

    int init_idx = (init_outage_bus >= 0 && init_outage_bus < n) ? (init_outage_bus * 2) : 0;
    edges[init_idx].alive = 0;
    redistribute_tripped_flow(ne, edges, init_idx, ps);

    /* N-2 compound outage on D5_LineFailure or D9_MassMaintenance */
    int tripped = 1;
    if (d == 5 || d == 9) {
        int sec_idx = (init_idx + 22) % ne;
        if (edges[sec_idx].alive) {
            edges[sec_idx].alive = 0;
            redistribute_tripped_flow(ne, edges, sec_idx, ps);
            tripped++;
        }
    }

    int rounds = 0;
    double unserved = 0.0;
    for (int r = 0; r < 15; ++r) {
        int new_trips = 0;
        for (int e = 0; e < ne; ++e) {
            if (!edges[e].alive) continue;
            if (fabs(edges[e].flow_mw) > edges[e].limit_mw) {
                double excess = fabs(edges[e].flow_mw) - edges[e].limit_mw;
                edges[e].alive = 0;
                tripped++;
                new_trips++;
                unserved += excess * 0.35;
                redistribute_tripped_flow(ne, edges, e, ps);
            }
        }
        rounds++;
        if (new_trips == 0) break;
    }

    double max_imb = 0.0, island_shed = 0.0;
    int islands = count_islands_and_balance(n, ne, edges, inj, &max_imb, &island_shed);
    out->islands_formed = islands;
    out->tripped_lines = tripped;
    out->cascade_rounds = rounds;
    out->unserved_mw = unserved + island_shed;
    out->max_island_imbalance_mw = max_imb;
    out->restoration_hours = ph_clamp_f64(1.2 * (double)tripped * (1.0 - 0.28 * ps->reserve_margin) +
                                          (double)islands * 0.8, 0.5, 48.0);
    out->resilience_index = ph_clamp_f64(1.0 - (double)tripped / (double)ne - (double)(islands - 1) * 0.12,
                                         0.0, 1.0);
}
