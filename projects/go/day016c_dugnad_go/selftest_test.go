package main

import (
	"math"
	"testing"

	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/audit"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/output"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/pairs"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/registry"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/rng"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/scenarios"
)

func TestDugnadSelftest(t *testing.T) {
	// 1. PRNG determinism & FNV-1a check
	r1 := rng.NewXoshiro256(123456789)
	r2 := rng.NewXoshiro256(123456789)
	for i := 0; i < 64; i++ {
		if r1.Next() != r2.Next() {
			t.Fatalf("PRNG mismatch at step %d", i)
		}
	}
	fnv := rng.Fnv1aBytes([]byte("dugnad"), rng.FnvOffset64)
	if fnv == rng.FnvOffset64 || fnv == 0 {
		t.Fatalf("invalid FNV-1a hash: %x", fnv)
	}

	// 2. Anti-FMA guard check (GO-05)
	a, b, c := 1.0000001, 1.0000001, -1.0000002
	prod := rng.MulNoFMA(a, b)
	resNoFMA := rng.MulAddNoFMA(a, b, c)
	if math.Abs(resNoFMA-(prod+c)) > 1e-18 {
		t.Fatalf("MulAddNoFMA mismatch: got %g, want %g", resNoFMA, prod+c)
	}

	// 3. Registry & domain grid audit
	reg := registry.Build()
	unused, minRole, dupJobs, ecoMis := registry.Audit(reg)
	if unused != 0 || minRole < 3 || dupJobs != 0 || ecoMis != 0 {
		t.Fatalf("registry audit failed: unused=%d minRole=%d dupJobs=%d ecoMis=%d", unused, minRole, dupJobs, ecoMis)
	}
	domRep := audit.ValidateDomainGrid(reg)
	if !domRep.DisruptionsOK || !domRep.FatigueRegimesOK || !domRep.ArrivalRegimesOK || !domRep.PoliciesOK || !domRep.CoreDistDistinct || len(domRep.Errors) > 0 {
		t.Fatalf("domain grid validation failed: %+v", domRep)
	}

	// 4. Hand-calculated fixtures
	if !audit.CheckHandFixtures() {
		t.Fatalf("hand-calculated fixtures failed")
	}

	// 5. All-pairs bitmap, hole negative control, and pair sensitivity
	ws := &pairs.Workspace{}
	p0 := scenarios.DecodeScenarioParams(0)
	res0 := scenarios.RunOne(ws, reg, p0, -1)
	if res0.ObservedPairs != registry.DirectedPairs || res0.MissingPairs != 0 || res0.SelfPairs != 0 {
		t.Fatalf("all-pairs failed: obs=%d miss=%d self=%d", res0.ObservedPairs, res0.MissingPairs, res0.SelfPairs)
	}
	if res0.TaskResidual != 0 || res0.VolResidual != 0 {
		t.Fatalf("ledger residual non-zero: task=%d vol=%d", res0.TaskResidual, res0.VolResidual)
	}

	// Hole negative control: omit flat pair index 1*1020 + 2 -> missing_pairs == 1
	resHole := scenarios.RunOne(ws, reg, p0, 1*registry.NumEntities+2)
	if resHole.MissingPairs != 1 || resHole.ObservedPairs != registry.DirectedPairs-1 {
		t.Fatalf("hole negative control failed: miss=%d obs=%d", resHole.MissingPairs, resHole.ObservedPairs)
	}

	// Pair sensitivity: modifying entity 0 cluster/fatigue changes pair score
	regSens := registry.Build()
	regSens.Entities[0].ClusterID = (regSens.Entities[0].ClusterID + 3) % registry.NumClusters
	regSens.Entities[0].BaseSpeed += 0.45
	resSens := scenarios.RunOne(ws, regSens, p0, -1)
	if math.Abs(resSens.PairScoreIndex-res0.PairScoreIndex) < 1e-9 {
		t.Fatalf("pair sensitivity failed: score did not change (%g vs %g)", res0.PairScoreIndex, resSens.PairScoreIndex)
	}

	// 6. Worker parity 1 vs 4 on small subset
	smallGrid := scenarios.BuildSmallGrid()[:36]
	out1 := scenarios.RunBatch(reg, smallGrid, 1)
	out4 := scenarios.RunBatch(reg, smallGrid, 4)
	if output.HashResultsFNV1a(out1) != output.HashResultsFNV1a(out4) {
		t.Fatalf("worker parity mismatch 1 vs 4")
	}

	// 7. Zero hot-loop heap allocations
	if allocs := audit.CheckHotLoopAllocs(reg); allocs != 0 {
		t.Fatalf("hot-loop allocations = %d (want 0)", allocs)
	}

	// 8. Placebo bit-identical to POL_0 control on zero-label path (SIM-13)
	pCtrl := p0
	pPlac := p0
	pPlac.PolIdx = 4
	pPlac.IsPlacebo = true
	resCtrl := scenarios.RunOne(ws, reg, pCtrl, -1)
	resPlac := scenarios.RunOne(ws, reg, pPlac, -1)
	if math.Float64bits(resCtrl.CompletionRatio) != math.Float64bits(resPlac.CompletionRatio) ||
		math.Float64bits(resCtrl.QueuedRatio) != math.Float64bits(resPlac.QueuedRatio) ||
		math.Float64bits(resCtrl.FatigueUnavailRat) != math.Float64bits(resPlac.FatigueUnavailRat) ||
		math.Float64bits(resCtrl.ActivationMedTick) != math.Float64bits(resPlac.ActivationMedTick) {
		t.Fatalf("placebo not bit-identical to control")
	}
}
