#ifndef HS_STAGES_H
#define HS_STAGES_H

#include "registry.h"
#include <stdint.h>

uint64_t hs_run_all_110_stages(const char *out_dir, uint32_t n_jobs, uint32_t trace_rows);

#endif
