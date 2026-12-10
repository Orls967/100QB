package main

import (
	"math"
	"testing"

	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/audit"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/model"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/pairs"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/registry"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/rng"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/stats"
)

func TestSelftest(t *testing.T) {
	reg := registry.BuildRegistry()
	if len(reg.Ecosystems) != 30 || len(reg.Entities) != 1020 || len(reg.Roles) != 330 {
		t.Fatalf("unexpected topology dimensions")
	}

	// 1. No-FMA arithmetic and FNV-1a checks.
	if math.Abs(rng.MulNoFMA(2.5, 4.0, 1.25)-11.25) > 1e-12 {
		t.Fatalf("MulNoFMA mismatch")
	}
	if math.Abs(stats.BonferroniZCrit(18)-2.9912817) > 1e-4 {
		t.Fatalf("unexpected z_crit: %v", stats.BonferroniZCrit(18))
	}

	// 2. Zero-allocation EvaluateAllPairs + hole detection.
	ws := pairs.NewPairWorkspace()
	allocs := testing.AllocsPerRun(2, func() {
		_ = pairs.EvaluateAllPairs(ws, reg, 0, false, -1, -1)
	})
	if allocs != 0 {
		t.Fatalf("expected 0 loop allocations, got %v", allocs)
	}
	hole := pairs.EvaluateAllPairs(ws, reg, 0, true, 7, 99)
	if !hole.HoleDetected || hole.MissingPairs != 1 {
		t.Fatalf("hole detection failed: %+v", hole)
	}

	// 3. Small mode 1 vs 4 worker parity + 3 ledgers + H1..H3 density sign reversal.
	ids := scenarios.SmallScenarioIDs()
	r1 := model.RunParallel(reg, ids, 1, false)
	r4 := model.RunParallel(reg, ids, 4, false)
	if len(r1) != len(r4) {
		t.Fatalf("worker length mismatch")
	}
	for i := range r1 {
		if r1[i].PairChecksumFNV1a != r4[i].PairChecksumFNV1a ||
			r1[i].TotalBuildingLossRatio != r4[i].TotalBuildingLossRatio {
			t.Fatalf("worker parity mismatch at %d", i)
		}
	}
	rep := audit.AuditScenarioRecords(r1)
	if !rep.SchemaClean || !rep.AllLedgersZero {
		t.Fatalf("schema or ledger residual failed: %+v", rep)
	}

	hyps, interT, placT, placSE, live := stats.EvaluateHypotheses(r1, reg)
	if live != 8 {
		t.Fatalf("expected 8 live policy levers, got %d", live)
	}
	for _, h := range hyps {
		if h.Status != "tercapai" {
			t.Fatalf("hypothesis %s failed in small mode: %+v", h.ID, h)
		}
	}
	if placSE <= stats.SEFloor || math.Abs(placT) >= stats.BonferroniZCrit(18) || math.Abs(interT) < 0 {
		t.Fatalf("unexpected placebo/interaction: placT=%v placSE=%v interT=%v", placT, placSE, interT)
	}

	// 4. Ecosystems distinctness, capacity/disruption/rule/wind summaries, vacuous probe, and hand fixtures.
	capSums := stats.SummarizeByCapacity(r1)
	disSums := stats.SummarizeByDisruption(r1)
	ruleSums := stats.SummarizeByRule(r1)
	windSums := stats.SummarizeByWind(r1)
	if len(capSums) != 4 || len(disSums) != 10 || len(ruleSums) != 6 || len(windSums) != 5 {
		t.Fatalf("unexpected regime summary lengths")
	}
	_, ecoDistinct := ecosystems.EvaluateEcosystems(reg)
	if ecoDistinct != 30 {
		t.Fatalf("expected 30 distinct ecosystems, got %d", ecoDistinct)
	}
	if stats.ProbeVacuousDetector() != 3 {
		t.Fatalf("vacuous detector failed")
	}
	pass, tot := audit.HandFixtureCheck(reg)
	if pass != tot {
		t.Fatalf("hand fixtures failed: %d/%d", pass, tot)
	}
}
