#include "dep_graph.hpp"
#include "rng.hpp"
#include <array>
#include <queue>

namespace fed {

static DepGraph build_dep_graph() {
    DepGraph g;
    const auto& reg = canonical_registry();
    SplitMix64 rng(0xD3964A9F011AULL);

    // Build a deterministic DAG-like supply chain dependency graph across 256 entities
    // (upstream SourceForge/Registry/Build -> DependencyGraph/ImageHarbor -> ProductionFrontline)
    // plus controlled cross-ecosystem coupling edges.
    std::array<std::array<bool, NUM_ENTITIES>, NUM_ENTITIES> has_edge{};
    for (int u = 0; u < NUM_ENTITIES; ++u) {
        int fanout = rng.next_int(3, 6);
        for (int k = 0; k < fanout; ++k) {
            int v = (u + 1 + rng.next_int(1, 31)) % NUM_ENTITIES;
            if (u == v || has_edge[u][v]) continue;
            // Bias towards acyclic forward order while allowing limited feedback loops
            if (v < u && rng.next_fp_unit() > 1500) {
                v = (u + 1 + (k * 7)) % NUM_ENTITIES;
                if (u == v || has_edge[u][v]) continue;
            }
            has_edge[u][v] = true;
            int64_t w = rng.next_fp_range(4500, 9800);
            g.edges.push_back({u, v, w});
            g.adj_out[u].push_back(v);
            g.adj_in[v].push_back(u);
            if (reg.entities[u].ecosystem_id != reg.entities[v].ecosystem_id) {
                g.cross_eco_edges += 1;
            }
        }
    }
    g.total_edges = static_cast<int>(g.edges.size());

    int64_t sum_reach = 0;
    for (int u = 0; u < NUM_ENTITIES; ++u) {
        int od = static_cast<int>(g.adj_out[u].size());
        int id = static_cast<int>(g.adj_in[u].size());
        if (od > g.max_out_degree) g.max_out_degree = od;
        if (id > g.max_in_degree) g.max_in_degree = id;

        std::array<bool, NUM_ENTITIES> vis{};
        std::queue<int> q;
        q.push(u);
        vis[u] = true;
        int reach = 0;
        while (!q.empty()) {
            int cur = q.front();
            q.pop();
            for (int nxt : g.adj_out[cur]) {
                if (!vis[nxt]) {
                    vis[nxt] = true;
                    reach += 1;
                    q.push(nxt);
                }
            }
        }
        g.transitive_reach_count[u] = reach;
        g.reachability_score_fp[u] = fp_div(static_cast<int64_t>(reach) * FP_SCALE, NUM_ENTITIES - 1);
        sum_reach += g.reachability_score_fp[u];
    }
    g.mean_transitive_reach_fp = static_cast<int>(sum_reach / NUM_ENTITIES);
    return g;
}

const DepGraph& canonical_dep_graph() {
    static const DepGraph g = build_dep_graph();
    return g;
}

bool DepGraph::audit(std::string& err) const {
    if (total_edges < NUM_ENTITIES) {
        err = "too few dependency edges";
        return false;
    }
    if (cross_eco_edges == 0) {
        err = "no cross-ecosystem dependency edges";
        return false;
    }
    for (const auto& e : edges) {
        if (e.from == e.to || e.from < 0 || e.from >= NUM_ENTITIES || e.to < 0 || e.to >= NUM_ENTITIES) {
            err = "invalid dependency edge";
            return false;
        }
    }
    return true;
}

} // namespace fed
