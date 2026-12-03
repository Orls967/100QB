#ifndef BC_STAGES_H
#define BC_STAGES_H

#include "registry.h"
#include <stdint.h>

uint64_t bc_run_all_110_stages(const char *out_dir, uint32_t n_jobs, uint32_t trace_rows);

#endif
