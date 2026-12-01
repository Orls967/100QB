#ifndef NG_INTRADAY_QUEUE_SIM_H
#define NG_INTRADAY_QUEUE_SIM_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double peak_queue_depth;
    double mean_queue_depth;
    double eod_unsettled;
    double lsm_cycles_cleared;
    int gridlock_ticks;
} NgIntradayQueueReport;

NgIntradayQueueReport ng_intraday_queue_simulate_1290(const NgRegistry *reg, const NgModelTables *mt,
                                                      int d, int k, int p);

#endif /* NG_INTRADAY_QUEUE_SIM_H */
