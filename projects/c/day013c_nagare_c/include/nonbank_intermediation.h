#ifndef NG_NONBANK_INTERMEDIATION_H
#define NG_NONBANK_INTERMEDIATION_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double redemption_pressure;
    double swing_pricing_bps;
    double gate_probability;
    double etf_arbitrage_spread_bps;
} NgNbfiReport;

NgNbfiReport ng_nonbank_intermediation_eval(const NgRegistry *reg, const NgModelTables *mt,
                                            int d, int q, int p);

#endif /* NG_NONBANK_INTERMEDIATION_H */
