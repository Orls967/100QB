#ifndef NG_DERIVATIVES_COMPRESSION_H
#define NG_DERIVATIVES_COMPRESSION_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double gross_notional;
    double compressed_notional;
    double compression_ratio;
    double delta_residual_bps;
    int cycles_eliminated;
} NgCompressionReport;

NgCompressionReport ng_derivatives_compression_eval(const NgRegistry *reg, const NgModelTables *mt,
                                                    int m, int p);

#endif /* NG_DERIVATIVES_COMPRESSION_H */
