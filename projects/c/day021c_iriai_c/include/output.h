#ifndef IRIAI_OUTPUT_H
#define IRIAI_OUTPUT_H

#include "model.h"
#include "stages.h"
#include <stddef.h>

const char* iriai_scenarios_csv_header(void);
size_t iriai_format_scenario_row(char* dst, const IriaiScenarioResult* r);
void iriai_write_scenarios_csv(const char* path, const IriaiScenarioResult* results, int n, char hex_out[17]);
void iriai_hash_scenarios_csv(const IriaiScenarioResult* results, int n, char hex_out[17]);
void iriai_write_samples(const char* dir, const IriaiScenarioResult* results, int n);
void iriai_write_traces(const char* path, const IriaiTraceRecord* traces, int n);
void iriai_write_stages(const char* dir, const IriaiStage stages[IRIAI_TOTAL_STAGES]);
int iriai_write_manifest(const char* dir, int n_sc, int n_svg, int n_stg, int n_tr, int n_smp);
void iriai_sha256_file(const char* path, char hex_out[65]);

#endif
