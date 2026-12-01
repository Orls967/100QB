#ifndef NG_SOVEREIGN_NEXUS_H
#define NG_SOVEREIGN_NEXUS_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double sovereign_haircut_bps;
    double bank_capital_erosion_pct;
    double rollover_yield_bps;
    double doom_loop_multiplier;
} NgSovereignNexusReport;

NgSovereignNexusReport ng_sovereign_nexus_eval(const NgRegistry *reg, const NgModelTables *mt,
                                               int d, int f, int p);

#endif /* NG_SOVEREIGN_NEXUS_H */
