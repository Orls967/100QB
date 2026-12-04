#include "stages.h"
#include "rng.h"
#include <stdio.h>
#include <string.h>

int cr_run_stages(const char *out_dir,
                  const cr_scenario_out_t *results,
                  int32_t n_scenarios,
                  int *out_stages_completed,
                  int64_t *out_manifest_entries) {
    char path[512];
    snprintf(path, sizeof(path), "%s/stages/manifest.csv", out_dir);
    FILE *fp = fopen(path, "wb");
    if (!fp) return 0;
    fprintf(fp, "stage_code,scenarios,total_delivered,total_missed_relay,total_lost_rule,mean_ontime_pct,mean_delivery_hr,mean_queue_ph,stage_hash\n");

    int completed = 0;
    int64_t entries = 0;
    for (int32_t s = 0; s < CR_NUM_STAGES; ++s) {
        int32_t start = (s * n_scenarios) / CR_NUM_STAGES;
        int32_t end = ((s + 1) * n_scenarios) / CR_NUM_STAGES;
        int32_t cnt = end - start;
        int64_t deliv = 0;
        int64_t missed = 0;
        int64_t lost = 0;
        double sum_ot = 0.0;
        double sum_hr = 0.0;
        double sum_q = 0.0;
        uint64_t h = 14695981039346656037ULL;
        for (int32_t i = start; i < end; ++i) {
            deliv += results[i].ledger.parcels_delivered;
            missed += results[i].ledger.parcels_missed_relay;
            lost += results[i].ledger.parcels_lost_rule;
            sum_ot += results[i].on_time_delivery_pct;
            sum_hr += results[i].median_delivery_hours;
            sum_q += results[i].queue_load_parcel_hours;
            h ^= results[i].row_hash;
            h *= 1099511628211ULL;
        }
        double mean_ot = (cnt > 0) ? (sum_ot / (double)cnt) : 0.0;
        double mean_hr = (cnt > 0) ? (sum_hr / (double)cnt) : 0.0;
        double mean_q = (cnt > 0) ? (sum_q / (double)cnt) : 0.0;
        fprintf(fp, "S%03d,%d,%lld,%lld,%lld,%.6f,%.6f,%.2f,%016llx\n",
                s + 1, cnt, (long long)deliv, (long long)missed, (long long)lost,
                mean_ot, mean_hr, mean_q, (unsigned long long)h);
        completed++;
        entries++;
    }
    fclose(fp);
    if (out_stages_completed) *out_stages_completed = completed;
    if (out_manifest_entries) *out_manifest_entries = entries;
    return completed == CR_NUM_STAGES;
}
