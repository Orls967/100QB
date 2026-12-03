#include "scenarios.h"
#include "rng.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

static _Atomic uint64_t g_hot_loop_allocs = 0ULL;

void bc_hot_loop_alloc_reset(void) {
    atomic_store(&g_hot_loop_allocs, 0ULL);
}

uint64_t bc_hot_loop_alloc_count(void) {
    return atomic_load(&g_hot_loop_allocs);
}

void bc_build_factorial_jobs(BcScenarioJob *jobs, uint32_t count) {
    uint32_t idx = 0U;
    for (uint8_t dis = 0; dis < 10U && idx < count; ++dis) {
        for (uint8_t phen = 0; phen < 9U && idx < count; ++phen) {
            for (uint8_t cost = 0; cost < 5U && idx < count; ++cost) {
                for (uint8_t cap = 0; cap < 4U && idx < count; ++cap) {
                    for (uint8_t route = 0; route < 4U && idx < count; ++route) {
                        for (uint8_t pol = 0; pol < 9U && idx < count; ++pol) {
                            jobs[idx].params.scenario_id = idx;
                            jobs[idx].params.dis = dis;
                            jobs[idx].params.phen = phen;
                            jobs[idx].params.cost = cost;
                            jobs[idx].params.cap = cap;
                            jobs[idx].params.route = route;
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
    const BcRegistry *reg;
    const BcPairTable *pt;
    const BcScenarioJob *jobs;
    uint32_t count;
    uint64_t seed_offset;
    BcScenarioResult *out;
    _Atomic uint32_t *next_idx;
} BcWorkerCtx;

static void *bc_worker_fn(void *arg) {
    BcWorkerCtx *ctx = (BcWorkerCtx *)arg;
    BcPairBitmap *bm = (BcPairBitmap *)malloc(sizeof(BcPairBitmap));
    if (!bm) return NULL;

    for (;;) {
        uint32_t idx = atomic_fetch_add(ctx->next_idx, 1U);
        if (idx >= ctx->count) break;
        BcScenarioEval ev;
        bc_run_all_pairs_scenario(ctx->reg, ctx->pt, &ctx->jobs[idx].params,
                                  ctx->seed_offset, bm, &ev);
        BcScenarioResult *r = &ctx->out[idx];
        r->scenario_id = ctx->jobs[idx].params.scenario_id;
        r->dis = ctx->jobs[idx].params.dis;
        r->phen = ctx->jobs[idx].params.phen;
        r->cost = ctx->jobs[idx].params.cost;
        r->cap = ctx->jobs[idx].params.cap;
        r->route = ctx->jobs[idx].params.route;
        r->pol = ctx->jobs[idx].params.pol;
        r->observed_pairs = ev.observed_pairs;
        r->missing_pairs = ev.missing_pairs;
        r->self_pairs = ev.self_pairs;
        r->unbalanced_ledgers = ev.unbalanced_ledgers;
        r->non_finite = ev.non_finite;
        r->oob = ev.oob;
        r->offered = ev.ledger.offered;
        r->served = ev.ledger.served;
        r->relocated = ev.ledger.relocated;
        r->rejected = ev.ledger.rejected;
        r->lost = ev.ledger.lost;
        r->stored = ev.ledger.stored;
        r->served_ratio = ev.served_ratio;
        r->nectar_gap_mean = ev.nectar_gap_mean;
        r->mortality_rate = ev.mortality_rate;
        r->excess_density_ratio = ev.excess_density_ratio;
        r->lease_cost_idx = ev.lease_cost_idx;
        memcpy(r->eco_served_bp, ev.eco_served_bp, sizeof(r->eco_served_bp));
    }
    free(bm);
    return NULL;
}

bool bc_run_factorial_workers(const BcRegistry *reg, const BcPairTable *pt,
                              const BcScenarioJob *jobs, uint32_t count,
                              int workers, uint64_t seed_offset,
                              BcScenarioResult *out) {
    if (workers < 1) workers = 1;
    if (workers > 16) workers = 16;
    _Atomic uint32_t next_idx = 0U;
    BcWorkerCtx ctx = {reg, pt, jobs, count, seed_offset, out, &next_idx};
    pthread_t threads[16];
    for (int w = 0; w < workers; ++w) {
        if (pthread_create(&threads[w], NULL, bc_worker_fn, &ctx) != 0) return false;
    }
    for (int w = 0; w < workers; ++w) {
        pthread_join(threads[w], NULL);
    }
    return true;
}

uint64_t bc_hash_scenario_results(const BcScenarioResult *res, uint32_t count) {
    uint64_t h = 14695981039346656037ULL;
    for (uint32_t i = 0U; i < count; ++i) {
        const BcScenarioResult *r = &res[i];
        uint64_t vals[9] = {
            (uint64_t)r->scenario_id, (uint64_t)r->observed_pairs, (uint64_t)r->missing_pairs,
            (uint64_t)r->offered, (uint64_t)r->served, (uint64_t)r->relocated,
            (uint64_t)r->rejected, (uint64_t)r->lost, (uint64_t)r->stored
        };
        uint64_t step = bc_fnv1a64(vals, sizeof(vals));
        h ^= step;
        h *= 1099511628211ULL;
    }
    return h;
}
