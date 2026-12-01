#ifndef NG_NETWORK_CENTRALITY_H
#define NG_NETWORK_CENTRALITY_H

#include "nagare.h"
#include "pairs.h"
#include "registry.h"

typedef struct {
    double max_eigenvector_centrality;
    double debtrank_systemic_impact;
    double hhi_exposure;
    int top_hub_eco;
} NgNetworkCentralityReport;

NgNetworkCentralityReport ng_network_centrality_eval(const NgRegistry *reg, const NgPairTable *pt,
                                                     double shock_level);

#endif /* NG_NETWORK_CENTRALITY_H */
