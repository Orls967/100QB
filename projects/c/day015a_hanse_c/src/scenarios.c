#include "scenarios.h"
#include "rng.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

static _Atomic uint64_t g_hot_loop_allocs = 0ULL;

void hs_hot_loop_alloc_reset(void) {
    atomic_store(&g_hot_loop_allocs, 0ULL);
}

uint64_t hs_hot_loop_alloc_count(void) {
    return atomic_load(&g_hot_loop_allocs);
}

void hs_build_factorial_jobs(HsScenarioJob *jobs, uint32_t count) {
    uint32_t idx = 0U;
    for (uint8_t dis = 0; dis < 10U && idx < count; ++dis) {
        for (uint8_t tide = 0; tide < 9U && idx < count; ++tide) {
            for (uint8_t cost = 0; cost < 5U && idx < count; ++cost) {
                for (uint8_t cap = 0; cap < 4U && idx < count; ++cap) {
                    for (uint8_t prio = 0; prio < 4U && idx < count; ++prio) {
                        for (uint8_t pol = 0; pol < 9U && idx < count; ++pol) {
                            jobs[idx].params.scenario_id = idx;
                            jobs[idx].params.dis = dis;
                            jobs[idx].params.tide = tide;
                            jobs[idx].params.cost = cost;
                            jobs[idx].params.cap = cap;
                            jobs[idx].params.prio = prio;
                            jobs[idx].params.pol = pol;
                            idx++;
                        }
                    }
                }
            }
        }
    }
}

typedef struct {
    const HsRegistry *reg;
    const HsPairTable *pt;
    const HsScenarioJob *jobs;
    uint32_t count;
    uint64_t seed_offset;
    HsScenarioResult *out;
    _Atomic uint32_t *next_idx;
} HsWorkerCtx;

static void *hs_worker_fn(void *arg) {
    HsWorkerCtx *ctx = (HsWorkerCtx *)arg;
    HsPairBitmap *bm = (HsPairBitmap *)malloc(sizeof(HsPairBitmap));
    if (!bm) return NULL;

    for (;;) {
        uint32_t idx = atomic_fetch_add(ctx->next_idx, 1U);
        if (idx >= ctx->count) break;
        HsScenarioEval ev;
        hs_run_all_pairs_scenario(ctx->reg, ctx->pt, &ctx->jobs[idx].params,
                                  ctx->seed_offset, bm, &ev);
        HsScenarioResult *r = &ctx->out[idx];
        r->scenario_id = ctx->jobs[idx].params.scenario_id;
        r->dis = ctx->jobs[idx].params.dis;
        r->tide = ctx->jobs[idx].params.tide;
        r->cost = ctx->jobs[idx].params.cost;
        r->cap = ctx->jobs[idx].params.cap;
        r->prio = ctx->jobs[idx].params.prio;
        r->pol = ctx->jobs[idx].params.pol;
        r->observed_pairs = ev.observed_pairs;
        r->missing_pairs = ev.missing_pairs;
        r->self_pairs = ev.self_pairs;
        r->unbalanced_ledgers = ev.unbalanced_ledgers;
        r->non_finite = ev.non_finite;
        r->oob = ev.oob;
        r->offered = ev.ledger.offered;
        r->used = ev.ledger.used;
        r->diverted = ev.ledger.diverted;
        r->rejected = ev.ledger.rejected;
        r->lost = ev.ledger.lost;
        r->queued = ev.ledger.queued;
        r->used_ratio = ev.used_ratio;
        r->wait_mean = ev.wait_mean;
        r->bunch_ratio = ev.bunch_ratio;
        r->peak_queue = ev.peak_queue;
        r->demurrage_cost = ev.demurrage_cost;
        memcpy(r->eco_used_bp, ev.eco_used_bp, sizeof(r->eco_used_bp));
    }
    free(bm);
    return NULL;
}

bool hs_run_factorial_workers(const HsRegistry *reg, const HsPairTable *pt,
                              const HsScenarioJob *jobs, uint32_t count,
                              int workers, uint64_t seed_offset,
                              HsScenarioResult *out) {
    if (workers < 1) workers = 1;
    if (workers > 16) workers = 16;
    _Atomic uint32_t next_idx = 0U;
    HsWorkerCtx ctx = {reg, pt, jobs, count, seed_offset, out, &next_idx};
    pthread_t threads[16];
    for (int w = 0; w < workers; ++w) {
        if (pthread_create(&threads[w], NULL, hs_worker_fn, &ctx) != 0) return false;
    }
    for (int w = 0; w < workers; ++w) {
        pthread_join(threads[w], NULL);
    }
    return true;
}

uint64_t hs_hash_scenario_results(const HsScenarioResult *res, uint32_t count) {
    uint64_t h = 14695981039346656037ULL;
    for (uint32_t i = 0U; i < count; ++i) {
        const HsScenarioResult *r = &res[i];
        uint64_t vals[9] = {
            (uint64_t)r->scenario_id, (uint64_t)r->observed_pairs, (uint64_t)r->missing_pairs,
            (uint64_t)r->offered, (uint64_t)r->used, (uint64_t)r->diverted,
            (uint64_t)r->rejected, (uint64_t)r->lost, (uint64_t)r->queued
        };
        uint64_t step = hs_fnv1a64(vals, sizeof(vals));
        h ^= step;
        h *= 1099511628211ULL;
    }
    return h;
}
