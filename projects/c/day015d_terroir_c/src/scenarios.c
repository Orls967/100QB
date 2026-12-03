#include "scenarios.h"
#include "rng.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

static _Atomic uint64_t g_hot_loop_allocs = 0ULL;

void tr_hot_loop_alloc_reset(void) {
    atomic_store(&g_hot_loop_allocs, 0ULL);
}

uint64_t tr_hot_loop_alloc_count(void) {
    return atomic_load(&g_hot_loop_allocs);
}

void tr_build_factorial_jobs(TrScenarioJob *jobs, uint32_t count) {
    uint32_t idx = 0U;
    for (uint8_t dis = 0; dis < TR_NUM_DISTURBANCES && idx < count; ++dis) {
        for (uint8_t rev = 0; rev < TR_NUM_REVERSALS && idx < count; ++rev) {
            for (uint8_t price_reg = 0; price_reg < TR_NUM_PRICES && idx < count; ++price_reg) {
                for (uint8_t cap = 0; cap < TR_NUM_CAPS && idx < count; ++cap) {
                    for (uint8_t rule = 0; rule < TR_NUM_RULES && idx < count; ++rule) {
                        for (uint8_t pol = 0; pol < TR_NUM_POLICIES && idx < count; ++pol) {
                            jobs[idx].params.scenario_id = idx;
                            jobs[idx].params.dis = dis;
                            jobs[idx].params.rev = rev;
                            jobs[idx].params.price_reg = price_reg;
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
    const TrRegistry *reg;
    const TrPairTable *pt;
    const TrScenarioJob *jobs;
    uint32_t count;
    uint64_t seed_offset;
    TrScenarioResult *out;
    _Atomic uint32_t *next_idx;
} TrWorkerCtx;

static void *tr_worker_fn(void *arg) {
    TrWorkerCtx *ctx = (TrWorkerCtx *)arg;
    TrPairBitmap *bm = (TrPairBitmap *)malloc(sizeof(TrPairBitmap));
    if (!bm) return NULL;

    for (;;) {
        uint32_t idx = atomic_fetch_add(ctx->next_idx, 1U);
        if (idx >= ctx->count) break;
        TrScenarioEval ev;
        tr_run_all_pairs_scenario(ctx->reg, ctx->pt, &ctx->jobs[idx].params,
                                  ctx->seed_offset, bm, &ev);
        TrScenarioResult *r = &ctx->out[idx];
        r->scenario_id = ctx->jobs[idx].params.scenario_id;
        r->dis = ctx->jobs[idx].params.dis;
        r->rev = ctx->jobs[idx].params.rev;
        r->price_reg = ctx->jobs[idx].params.price_reg;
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
        r->issued = ev.ledger.issued;
        r->buffered = ev.ledger.buffered;
        r->rejected = ev.ledger.rejected;
        r->reversed = ev.ledger.reversed;
        r->stored = ev.ledger.stored;
        r->issued_ratio = ev.issued_ratio;
        r->uncovered_reversal_ratio = ev.uncovered_reversal_ratio;
        r->problematic_issued_ratio = ev.problematic_issued_ratio;
        r->illegal_logging_rate = ev.illegal_logging_rate;
        r->carbon_price_idx = ev.carbon_price_idx;
        memcpy(r->eco_issued_bp, ev.eco_issued_bp, sizeof(r->eco_issued_bp));
    }
    free(bm);
    return NULL;
}

bool tr_run_factorial_workers(const TrRegistry *reg, const TrPairTable *pt,
                              const TrScenarioJob *jobs, uint32_t count,
                              int workers, uint64_t seed_offset,
                              TrScenarioResult *out) {
    if (workers < 1) workers = 1;
    if (workers > 16) workers = 16;
    _Atomic uint32_t next_idx = 0U;
    TrWorkerCtx ctx = {reg, pt, jobs, count, seed_offset, out, &next_idx};
    pthread_t threads[16];
    for (int w = 0; w < workers; ++w) {
        if (pthread_create(&threads[w], NULL, tr_worker_fn, &ctx) != 0) return false;
    }
    for (int w = 0; w < workers; ++w) {
        pthread_join(threads[w], NULL);
    }
    return true;
}

uint64_t tr_hash_scenario_results(const TrScenarioResult *res, uint32_t count) {
    uint64_t h = 14695981039346656037ULL;
    for (uint32_t i = 0U; i < count; ++i) {
        const TrScenarioResult *r = &res[i];
        uint64_t vals[9] = {
            (uint64_t)r->scenario_id, (uint64_t)r->observed_pairs, (uint64_t)r->missing_pairs,
            (uint64_t)r->offered, (uint64_t)r->issued, (uint64_t)r->buffered,
            (uint64_t)r->rejected, (uint64_t)r->reversed, (uint64_t)r->stored
        };
        uint64_t step = tr_fnv1a64(vals, sizeof(vals));
        h ^= step;
        h *= 1099511628211ULL;
    }
    return h;
}
