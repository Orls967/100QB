#include "audit.hpp"
#include "catalogs.hpp"
#include "output.hpp"
#include "pairs.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "stages.hpp"
#include "stats.hpp"
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <new>

static std::atomic<bool> g_track_allocs{false};
static std::atomic<std::size_t> g_alloc_count{0};

void* operator new(std::size_t sz) {
    if (g_track_allocs.load(std::memory_order_relaxed)) {
        g_alloc_count.fetch_add(1, std::memory_order_relaxed);
    }
    void* p = std::malloc(sz == 0 ? 1 : sz);
    if (!p) {
        throw std::bad_alloc();
    }
    return p;
}

void operator delete(void* p) noexcept {
    std::free(p);
}

void operator delete(void* p, std::size_t) noexcept {
    std::free(p);
}

int main() {
    const agora::SimulationPipelineResult r1 = agora::ExecuteAgoraPipeline(true, 1);
    const agora::SimulationPipelineResult r4 = agora::ExecuteAgoraPipeline(true, 4);

    assert(r1.registry.entities.entity_id.size() == agora::kNumEntities);
    assert(agora::kNumEntities == 1020);
    assert(agora::kNumRoles == 330);
    assert(agora::kNumEcosystems == 30);
    assert(agora::kDirectedPairs == 1039380);
    assert(agora::kNumTimeSteps == 630);
    assert(agora::kNumStages == 165);

    assert(r1.unused_roles == 0);
    assert(r1.min_entities_per_role >= 3);
    assert(r1.catalog_ok);
    assert(r1.hand_ok);
    assert(r1.trace_ok);
    assert(r1.distinct_ecosystems == agora::kNumEcosystems);
    assert(r1.placebo_diff < 1e-12);

    for (const auto& row : r1.rows) {
        assert(row.slot_residual == 0);
        assert(row.customer_residual == 0);
        assert(row.permit_residual == 0);
        assert(row.observed_pairs == agora::kDirectedPairs);
        assert(row.missing_pairs == 0);
        assert(row.self_pairs == 0);
    }

    const std::string h1 = agora::HashScenariosCsv(r1.rows);
    const std::string h4 = agora::HashScenariosCsv(r4.rows);
    assert(h1 == h4);

    assert(agora::CountConstantColumns(r1.rows) == 0);

    // Verify loop_allocs == 0 inside hot-loop EvaluateAllPairs
    agora::WorkerScratch scratch;
    g_alloc_count.store(0, std::memory_order_relaxed);
    g_track_allocs.store(true, std::memory_order_release);
    const agora::AllPairsResult ap = agora::EvaluateAllPairs(r1.registry, 7, scratch, false, 0, 0);
    g_track_allocs.store(false, std::memory_order_release);
    assert(g_alloc_count.load(std::memory_order_relaxed) == 0);
    assert(ap.observed_pairs == agora::kDirectedPairs);
    assert(ap.missing_pairs == 0);
    assert(ap.self_pairs == 0);

    // Verify hole detection (missing_pairs == 1)
    const agora::AllPairsResult hole = agora::EvaluateAllPairs(r1.registry, 7, scratch, true, 12, 44);
    assert(hole.observed_pairs == agora::kDirectedPairs - 1);
    assert(hole.missing_pairs == 1);
    assert(hole.self_pairs == 0);

    std::cout << "SELFTEST_OK scenarios=" << r1.rows.size()
              << " det_csv_fnv1a=" << h1
              << " loop_allocs=0\n";
    return 0;
}
