#include "scenarios.h"
#include "rng.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

static _Atomic uint64_t g_hot_loop_allocs = 0ULL;

void ep_hot_loop_alloc_reset(void) {
    atomic_store(&g_hot_loop_allocs, 0ULL);
}

uint64_t ep_hot_loop_alloc_count(void) {
    return atomic_load(&g_hot_loop_allocs);
}

void ep_build_factorial_jobs(EpScenarioJob *jobs, uint32_t count) {
    uint32_t idx = 0U;
    for (uint8_t dis = 0; dis < EP_NUM_DISTURBANCES && idx < count; ++dis) {
        for (uint8_t dec = 0; dec < EP_NUM_DECAYS && idx < count; ++dec) {
            for (uint8_t dem = 0; dem < EP_NUM_DEMANDS && idx < count; ++dem) {
                for (uint8_t cap = 0; cap < EP_NUM_CAPS && idx < count; ++cap) {
                    for (uint8_t rule = 0; rule < EP_NUM_RULES && idx < count; ++rule) {
                        for (uint8_t pol = 0; pol < EP_NUM_POLICIES && idx < count; ++pol) {
                            jobs[idx].params.scenario_id = idx;
                            jobs[idx].params.dis = dis;
                            jobs[idx].params.dec = dec;
                            jobs[idx].params.dem = dem;
                            jobs[idx].params.cap = cap;
                            jobs[idx].params.rule = rule;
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
    const EpRegistry *reg;
    const EpPairTable *pt;
    const EpScenarioJob *jobs;
    uint32_t count;
    uint64_t seed_offset;
    EpScenarioResult *out;
    _Atomic uint32_t *next_idx;
} EpWorkerCtx;

static void *ep_worker_fn(void *arg) {
    EpWorkerCtx *ctx = (EpWorkerCtx *)arg;
    EpPairBitmap *bm = (EpPairBitmap *)malloc(sizeof(EpPairBitmap));
    if (!bm) return NULL;

    for (;;) {
        uint32_t idx = atomic_fetch_add(ctx->next_idx, 1U);
        if (idx >= ctx->count) break;
        EpScenarioEval ev;
        ep_run_all_pairs_scenario(ctx->reg, ctx->pt, &ctx->jobs[idx].params,
                                  ctx->seed_offset, bm, &ev);
        EpScenarioResult *r = &ctx->out[idx];
        r->scenario_id = ctx->jobs[idx].params.scenario_id;
        r->dis = ctx->jobs[idx].params.dis;
        r->dec = ctx->jobs[idx].params.dec;
        r->dem = ctx->jobs[idx].params.dem;
        r->cap = ctx->jobs[idx].params.cap;
        r->rule = ctx->jobs[idx].params.rule;
        r->pol = ctx->jobs[idx].params.pol;
        r->observed_pairs = ev.observed_pairs;
        r->missing_pairs = ev.missing_pairs;
        r->self_pairs = ev.self_pairs;
        r->unbalanced_ledgers = ev.unbalanced_ledgers;
        r->non_finite = ev.non_finite;
        r->oob = ev.oob;
        r->offered = ev.ledger.offered;
        r->transferred_out = ev.ledger.transferred_out;
        r->transferred_in = ev.ledger.transferred_in;
        r->retained = ev.ledger.retained;
        r->rejected = ev.ledger.rejected;
        r->lost = ev.ledger.lost;
        r->quarantined = ev.ledger.quarantined;
        r->exchange_fulfillment_ratio = ev.exchange_fulfillment_ratio;
        r->viable_end_ratio = ev.viable_end_ratio;
        r->dispatched_fail_ratio = ev.dispatched_fail_ratio;
        r->transit_loss_rate = ev.transit_loss_rate;
        r->duplicate_coverage_idx = ev.duplicate_coverage_idx;
        memcpy(r->eco_fulfill_bp, ev.eco_fulfill_bp, sizeof(r->eco_fulfill_bp));
    }
    free(bm);
    return NULL;
}

bool ep_run_factorial_workers(const EpRegistry *reg, const EpPairTable *pt,
                              const EpScenarioJob *jobs, uint32_t count,
                              int workers, uint64_t seed_offset,
                              EpScenarioResult *out) {
    if (workers < 1) workers = 1;
    if (workers > 16) workers = 16;
    _Atomic uint32_t next_idx = 0U;
    EpWorkerCtx ctx = {reg, pt, jobs, count, seed_offset, out, &next_idx};
    pthread_t threads[16];
    for (int w = 0; w < workers; ++w) {
        if (pthread_create(&threads[w], NULL, ep_worker_fn, &ctx) != 0) return false;
    }
    for (int w = 0; w < workers; ++w) {
        pthread_join(threads[w], NULL);
    }
    return true;
}

uint64_t ep_hash_scenario_results(const EpScenarioResult *res, uint32_t count) {
    uint64_t h = 14695981039346656037ULL;
    for (uint32_t i = 0U; i < count; ++i) {
        const EpScenarioResult *r = &res[i];
        uint64_t vals[9] = {
            (uint64_t)r->scenario_id, (uint64_t)r->observed_pairs, (uint64_t)r->missing_pairs,
            (uint64_t)r->offered, (uint64_t)r->transferred_out, (uint64_t)r->transferred_in,
            (uint64_t)r->retained, (uint64_t)r->rejected, (uint64_t)r->lost
        };
        uint64_t step = ep_fnv1a64(vals, sizeof(vals));
        h ^= step;
        h *= 1099511628211ULL;
    }
    return h;
}
