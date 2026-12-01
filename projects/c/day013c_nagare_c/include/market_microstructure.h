#ifndef NG_MARKET_MICROSTRUCTURE_H
#define NG_MARKET_MICROSTRUCTURE_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double mean_bid_ask_bps;
    double kyle_lambda_impact;
    double order_book_depth_ratio;
    double market_maker_inventory_util;
} NgMicrostructureReport;

NgMicrostructureReport ng_market_microstructure_eval(const NgRegistry *reg, const NgModelTables *mt,
                                                     int d, int q, int p);

#endif /* NG_MARKET_MICROSTRUCTURE_H */
