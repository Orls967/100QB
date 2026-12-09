package main

import (
	"testing"

	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/audit"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/heating"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/model"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/output"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/pairs"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/peaks"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/registry"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/retrofit"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/rng"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/scenarios"
)

func TestSelftest(t *testing.T) {
	// 1. PRNG determinism & MulNoFMA
	g1 := rng.NewXoshiro256pp(12345)
	g2 := rng.NewXoshiro256pp(12345)
	for i := 0; i < 16; i++ {
		if g1.NextU64() != g2.NextU64() {
			t.Fatalf("PRNG mismatch at step %d", i)
		}
	}
	if rng.MulNoFMA(3.0, 4.0, 5.0) != 17.0 {
		t.Fatalf("MulNoFMA failed")
	}

	// 2. Registry & 30 ecosystems distinctness
	reg := registry.Build()
	unused, minRole, err := audit.VerifyRegistry(reg)
	if err != nil || unused != 0 || minRole < 3 {
		t.Fatalf("registry audit failed: unused=%d min=%d err=%v", unused, minRole, err)
	}
	if dist := audit.CheckEcosystemDistinctness(reg); dist != 30 {
		t.Fatalf("expected 30 distinct ecosystems, got %d", dist)
	}

	// 3. Hand-calculated fixtures for heat, retrofit, peak balance, and ledgers
	var cs heating.ClusterState
	for c := 0; c < registry.NumClusters; c++ {
		cs.OldInsulationGap[c] = 0.70
		cs.NewInsulationGap[c] = 0.35
	}
	hOut := heating.DispatchDistrictHeat(heating.HeatStepInput{
		Tick: 10, Disruption: 0, HeatRegime: 1, ClimRegime: 1, Capacity: 1,
		BufferLevel: 150, BufferCap: 460, NoiseU: 0.5, WeatherShock: 0.0,
	}, &cs)
	if 150+hOut.GeneratedHeat != hOut.DeliveredHeat+hOut.PipeLossHeat+hOut.NewBufferLevel {
		t.Fatalf("heat fixture ledger mismatch")
	}
	rq := retrofit.RetrofitQueueState{OldBacklog: 40, NewBacklog: 20}
	rOut := retrofit.ScheduleBuildingRetrofit(retrofit.RetrofitStepInput{
		Tick: 10, Capacity: 1, AvailCrewSlots: 20, PoissonReq: 8, GammaDurScale: 1.0, IsWinter: true,
	}, &rq, &cs)
	if 60+rOut.RequestedRetrofit != rOut.CompletedRetrofit+rOut.DeferredRetrofit+rq.OldBacklog+rq.NewBacklog {
		t.Fatalf("retrofit fixture ledger mismatch")
	}
	pOut := peaks.BalanceThermalPeaks(peaks.PeakStepInput{
		Tick: 10, Capacity: 1, Rule: 0, Policy: 0, IsWinter: true, FreeSlotsBefore: 10, ColdClusters: 1,
	}, &cs)
	if pOut.OpenedSlots <= 0 {
		t.Fatalf("peak fixture opened slots <= 0")
	}

	// 4. All-pairs bitmap, hole negative control, sensitivity, and zero-alloc hot-loop
	ws := pairs.NewWorkerScratch()
	allocs := testing.AllocsPerRun(2, func() {
		_ = pairs.EvaluateAllPairs(reg, ws, 0, 0.5, -1, -1)
	})
	if int(allocs) != 0 {
		t.Fatalf("expected loop_allocs=0, got %v", allocs)
	}
	paFull := pairs.EvaluateAllPairs(reg, ws, 0, 0.5, -1, -1)
	if paFull.ObservedPairs != registry.DirectedPairs || paFull.MissingPairs != 0 || paFull.SelfPairs != 0 {
		t.Fatalf("all-pairs failed: %+v", paFull)
	}
	paHole := pairs.EvaluateAllPairs(reg, ws, 0, 0.5, 5, 12)
	if paHole.MissingPairs != 1 || paHole.ObservedPairs != registry.DirectedPairs-1 {
		t.Fatalf("hole control failed: %+v", paHole)
	}
	regPert := registry.Build()
	regPert.EntCap[3] += 15.0
	paPert := pairs.EvaluateAllPairs(regPert, ws, 0, 0.5, -1, -1)
	if paPert.CouplingScore == paFull.CouplingScore {
		t.Fatalf("pair sensitivity check failed")
	}

	// 5. Worker parity (1 vs 4) and independent ledgers
	smallSpecs := scenarios.SmallGrid()[:18]
	res1 := model.RunParallel(reg, smallSpecs, 1)
	res4 := model.RunParallel(reg, smallSpecs, 4)
	if output.HashScenariosCSV(res1) != output.HashScenariosCSV(res4) {
		t.Fatalf("worker 1 vs 4 hash mismatch")
	}
	for i, r := range res1 {
		if !r.HeatLedgerOK || !r.RetrofitLedgerOK || !r.SlotLedgerOK {
			t.Fatalf("ledger failed on scenario %d", i)
		}
	}

	// 6. Placebo vs Control bit-for-bit identical on zero-label path
	scCtrl := scenarios.DecodeScenario(0)
	scPlac := scCtrl
	scPlac.Policy = 4
	scPlac.IsPlacebo = true
	outCtrl := model.RunScenario(reg, ws, scCtrl, false, nil)
	outPlac := model.RunScenario(reg, ws, scPlac, false, nil)
	if outCtrl.DeliveredHeatUnit != outPlac.DeliveredHeatUnit ||
		outCtrl.PeakHeatLoadUnit != outPlac.PeakHeatLoadUnit ||
		outCtrl.CompletedRetrofitUnit != outPlac.CompletedRetrofitUnit {
		t.Fatalf("placebo zero-label path not identical to control")
	}
}
