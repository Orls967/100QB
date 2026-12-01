#ifndef NG_MARGIN_PROCYCLICALITY_H
#define NG_MARGIN_PROCYCLICALITY_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double raw_im;
    double apc_floored_im;
    double apc_buffered_im;
    double apc_lookback_im;
    double peak_to_trough_ratio;
    double mpor_10d_factor;
    double margin_call_surge_pct;
    int apc_breaches;
} NgMarginProcyclicalReport;

NgMarginProcyclicalReport ng_margin_procyclicality_eval(const NgRegistry *reg, const NgModelTables *mt,
                                                        int d, int q, int m, int p);
double ng_margin_mpor_scale(int tenor_days, int mpor_days);
double ng_margin_apc_buffer_apply(double stressed_im, double calm_im, double buffer_pct);

#endif /* NG_MARGIN_PROCYCLICALITY_H */
