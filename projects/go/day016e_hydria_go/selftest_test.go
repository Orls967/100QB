package main

import (
	"math"
	"testing"

	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/audit"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/output"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/pairs"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/registry"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/rng"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/scenarios"
)

func TestHydriaSelftest(t *testing.T) {
	// 1. PRNG determinism & FNV-1a check
	r1 := rng.NewXoshiro256(987654321)
	r2 := rng.NewXoshiro256(987654321)
	for i := 0; i < 64; i++ {
		if r1.Next() != r2.Next() {
			t.Fatalf("PRNG mismatch at step %d", i)
		}
	}
	if rng.Fnv1aBytes([]byte("hydria"), rng.FnvOffset64) == 0 {
		t.Fatalf("invalid FNV-1a")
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
	if !domRep.DisruptionsOK || !domRep.TidalRegimesOK || !domRep.WaveRegimesOK || !domRep.PoliciesOK || len(domRep.Errors) > 0 {
		t.Fatalf("domain grid validation failed: %+v", domRep)
	}
	if _, ok := audit.BuildEcoDomainProfiles(reg); !ok {
		t.Fatalf("ecosystem domain profiles invalid")
	}
	if !audit.VerifyResourceCycleDiversity() || !audit.VerifyDisruptionAmplitudes() || !audit.VerifyCapacityAndRuleMonotonicity() {
		t.Fatalf("tidal/wave/disruption/capacity diversity check failed")
	}

	// 4. Hand-calculated fixtures
	if !audit.CheckHandFixtures() {
		t.Fatalf("hand-calculated fixtures failed")
	}

	// 5. All-pairs bitmap, independent ledgers, hole negative control, and pair sensitivity
	ws := &pairs.Workspace{}
	p0 := scenarios.DecodeScenarioParams(0)
	res0 := scenarios.RunOne(ws, reg, p0, -1)
	if res0.ObservedPairs != registry.DirectedPairs || res0.MissingPairs != 0 || res0.SelfPairs != 0 {
		t.Fatalf("all-pairs failed: obs=%d miss=%d self=%d", res0.ObservedPairs, res0.MissingPairs, res0.SelfPairs)
	}
	if res0.EnergyResidual != 0 || res0.MaintResidual != 0 {
		t.Fatalf("ledger residual non-zero: energy=%d maint=%d", res0.EnergyResidual, res0.MaintResidual)
	}

	resHole := scenarios.RunOne(ws, reg, p0, 1*registry.NumEntities+2)
	if resHole.MissingPairs != 1 || resHole.ObservedPairs != registry.DirectedPairs-1 {
		t.Fatalf("hole negative control failed: miss=%d obs=%d", resHole.MissingPairs, resHole.ObservedPairs)
	}

	regSens := registry.Build()
	regSens.Ecosystems[0].CorrosionRate = 0.05
	regSens.Entities[0].Efficiency += 0.35
	regSens.Entities[0].ClusterID = (regSens.Entities[0].ClusterID + 1) % registry.NumClusters
	resSens := scenarios.RunOne(ws, regSens, p0, -1)
	if math.Abs(resSens.PairScoreIndex-res0.PairScoreIndex) < 1e-9 {
		t.Fatalf("pair sensitivity failed: %g vs %g", res0.PairScoreIndex, resSens.PairScoreIndex)
	}

	// 6. Worker parity 1 vs 4
	smallGrid := scenarios.BuildSmallGrid()[:36]
	out1 := scenarios.RunBatch(reg, smallGrid, 1)
	out4 := scenarios.RunBatch(reg, smallGrid, 4)
	if output.HashResultsFNV1a(out1) != output.HashResultsFNV1a(out4) {
		t.Fatalf("worker parity mismatch 1 vs 4")
	}
	if fed := audit.SummarizeFederationEnergy(out1); !fed.Balanced {
		t.Fatalf("federation energy summary unbalanced: %+v", fed)
	}
	if okInv, badInv := audit.VerifyAllScenarioInvariants(out1); !okInv || badInv != 0 {
		t.Fatalf("scenario invariants failed: bad=%d", badInv)
	}

	// 7. Zero hot-loop heap allocations
	if allocs := audit.CheckHotLoopAllocs(reg); allocs != 0 {
		t.Fatalf("hot-loop allocations = %d (want 0)", allocs)
	}

	// 8. Placebo bit-identical to POL_0 control on zero-label path (SIM-13)
	pPlac := p0
	pPlac.PolIdx = 4
	pPlac.IsPlacebo = true
	resPlac := scenarios.RunOne(ws, reg, pPlac, -1)
	if math.Float64bits(res0.NetExportEnergy) != math.Float64bits(resPlac.NetExportEnergy) ||
		math.Float64bits(res0.ForcedOutageTicks) != math.Float64bits(resPlac.ForcedOutageTicks) ||
		math.Float64bits(res0.GridRampP95) != math.Float64bits(resPlac.GridRampP95) ||
		math.Float64bits(res0.CurtailedUnit) != math.Float64bits(resPlac.CurtailedUnit) {
		t.Fatalf("placebo not bit-identical to control")
	}
}
