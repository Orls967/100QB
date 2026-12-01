#ifndef NG_FX_SWAP_BASIS_H
#define NG_FX_SWAP_BASIS_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double cip_deviation_bps;
    double swap_line_utilization;
    double pvp_settled_ratio;
    double herstatt_exposure;
} NgFxSwapReport;

NgFxSwapReport ng_fx_swap_basis_eval(const NgRegistry *reg, const NgModelTables *mt, int d, int f, int p);

#endif /* NG_FX_SWAP_BASIS_H */
