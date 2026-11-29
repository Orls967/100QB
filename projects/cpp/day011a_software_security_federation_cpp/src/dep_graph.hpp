#pragma once
#include "config.hpp"
#include "registry.hpp"
#include <array>
#include <vector>

namespace fed {

struct DepEdge {
    int from;
    int to;
    int64_t weight_fp;
};

struct DepGraph {
    std::vector<DepEdge> edges;
    std::array<std::vector<int>, NUM_ENTITIES> adj_out;
    std::array<std::vector<int>, NUM_ENTITIES> adj_in;
    std::array<int, NUM_ENTITIES> transitive_reach_count{};
    std::array<int64_t, NUM_ENTITIES> reachability_score_fp{};
    int total_edges = 0;
    int cross_eco_edges = 0;
    int max_out_degree = 0;
    int max_in_degree = 0;
    int mean_transitive_reach_fp = 0;

    bool audit(std::string& err) const;
};

const DepGraph& canonical_dep_graph();

} // namespace fed
