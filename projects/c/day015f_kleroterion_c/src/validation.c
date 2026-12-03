#include "validation.h"
#include "scenarios.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int kl_check_worker_parity(const kl_registry_t *reg, int workers, uint64_t *out_hash) {
    kl_scenario_cfg_t *jobs = calloc(KL_SMALL_SCENARIOS, sizeof(kl_scenario_cfg_t));
    kl_scenario_res_t *res = calloc(KL_SMALL_SCENARIOS, sizeof(kl_scenario_res_t));
    if (!jobs || !res) {
        free(jobs);
        free(res);
        return 0;
    }
    kl_build_factorial_jobs(jobs, KL_SMALL_SCENARIOS);
    kl_run_factorial_workers(reg, jobs, KL_SMALL_SCENARIOS, workers, res, NULL, 0, NULL);
    uint64_t h = kl_hash_scenario_results(res, KL_SMALL_SCENARIOS);
    if (out_hash) *out_hash = h;
    free(jobs);
    free(res);
    return 1;
}

int kl_verify_file_exists_nonempty(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fclose(f);
    return (sz > 0) ? 1 : 0;
}

int kl_verify_disturbance_profiles(void) {
    kl_disturbance_t d0, d1, d9;
    kl_get_disturbance(0, &d0);
    kl_get_disturbance(1, &d1);
    kl_get_disturbance(9, &d9);
    if (d0.amplitude != 0.0 || d0.duration_steps != 0) return 0;
    if (d1.amplitude <= 0.0 || d1.duration_steps <= 0) return 0;
    if (d9.amplitude <= d1.amplitude || d9.duration_steps <= d1.duration_steps) return 0;

    double eff_in = kl_disturbance_effect(&d1, d1.start_step + 5, 0);
    double eff_out = kl_disturbance_effect(&d1, d1.start_step + 5, d1.affected_clusters + 1);
    double eff_rec = kl_disturbance_effect(&d1, d1.start_step + d1.duration_steps + 6, 0);
    double eff_done = kl_disturbance_effect(&d1, d1.start_step + d1.duration_steps + 40, 0);
    if (eff_in <= 0.0 || eff_out != 0.0) return 0;
    if (eff_rec <= 0.0 || eff_rec >= eff_in) return 0;
    if (eff_done != 0.0) return 0;

    for (int d = 0; d < KL_NUM_DIS; d++) {
        kl_disturbance_t dx;
        kl_get_disturbance(d, &dx);
        if (dx.id != d || !dx.name) return 0;
    }
    return 1;
}

int kl_verify_demand_ar1_seasonality(void) {
    double peak = kl_demand_ar1_step(50.0, 22, 0.0, 0.0, 0.65, 0.0);
    double trough = kl_demand_ar1_step(50.0, 67, 0.0, 0.0, 0.65, 0.0);
    if (peak <= 50.0 || trough >= 50.0) return 0;
    double shocked = kl_demand_ar1_step(50.0, 0, 0.25, 0.5, 0.65, 0.80);
    if (shocked <= peak) return 0;
    double floored = kl_demand_ar1_step(50.0, 67, -1.0, -3.0, 0.80, 0.0);
    if (floored < 50.0 * 0.249) return 0;
    return 1;
}

int kl_verify_bipartite_gate_coverage(const kl_registry_t *reg) {
    kl_scenario_cfg_t cfg = {0, 9, 0, 2, 0, 0, 0, 20261204ULL};
    int seen_reasons[7] = {0};
    kl_rng_t rng;
    kl_rng_seed(&rng, 424242ULL);

    for (int i = 0; i < 60; i++) {
        for (int j = 0; j < 60; j++) {
            if (i == j) continue;
            kl_pair_eval_t ev;
            double wait_hr = (i % 3 == 0) ? 1.0 : ((i % 3 == 1) ? 4.0 : 28.0);
            double cap_r = (j % 10 == 0) ? 0.01 : 0.90;
            double dis_a = (j % 4 == 0) ? 0.80 : 0.10;
            kl_eval_pair(reg, &cfg, i, j, 150, wait_hr, dis_a, cap_r, &rng, &ev);
            int r = (int)ev.reason;
            if (r >= 0 && r < 7) seen_reasons[r]++;
        }
    }
    int covered = 0;
    for (int r = 0; r < 7; r++) {
        if (seen_reasons[r] > 0) covered++;
    }
    return (covered >= 5) ? 1 : 0;
}

int kl_verify_all_policies_distinct(const kl_registry_t *reg) {
    kl_pair_bitmap_t bm;
    double ful[KL_NUM_POL];
    for (int p = 0; p < KL_NUM_POL; p++) {
        kl_scenario_cfg_t cfg = {p, 3, 2, 2, 1, 0, p, 0x99887766ULL};
        kl_scenario_res_t res;
        kl_simulate_scenario(reg, &cfg, &bm, &res, NULL, 0, NULL, 0);
        if (!res.ledger_balanced || !res.is_finite_ok) return 0;
        ful[p] = res.demand_fulfillment_pct;
    }
    /* POL_1 should differ from POL_0 and POL_2 */
    if (fabs(ful[1] - ful[0]) < 1e-3) return 0;
    if (fabs(ful[2] - ful[0]) < 1e-3) return 0;
    return 1;
}

int kl_verify_csv_header_and_rows(const char *csv_path, int expected_rows) {
    FILE *f = fopen(csv_path, "rb");
    if (!f) return 0;
    char line[1024];
    int rows = 0;
    int first = 1;
    int col_cnt = 0;
    while (fgets(line, sizeof(line), f)) {
        if (first) {
            first = 0;
            for (int i = 0; line[i]; i++) {
                if (line[i] == ',') col_cnt++;
            }
            col_cnt++;
            continue;
        }
        if (line[0] != '\n' && line[0] != '\0') rows++;
    }
    fclose(f);
    return (col_cnt == 25 && rows == expected_rows) ? 1 : 0;
}

int kl_verify_svg_xml_header(const char *svg_path) {
    FILE *f = fopen(svg_path, "rb");
    if (!f) return 0;
    char buf[256];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    if (n < 40) return 0;
    buf[n] = '\0';
    return (buf[0] == '<' && buf[1] == '?') ? 1 : 0;
}

int kl_verify_spec_hash_len(const char *hash_str) {
    if (!hash_str) return 0;
    int len = 0;
    while (hash_str[len]) {
        char c = hash_str[len];
        int is_hex = ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'));
        if (!is_hex) return 0;
        len++;
    }
    return (len == 64) ? 1 : 0;
}
