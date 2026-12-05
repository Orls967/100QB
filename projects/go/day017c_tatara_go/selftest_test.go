package main

import (
	"day017c_tatara_go/internal/assurance"
	"day017c_tatara_go/internal/audit"
	"day017c_tatara_go/internal/closure"
	"day017c_tatara_go/internal/model"
	"day017c_tatara_go/internal/pairs"
	"day017c_tatara_go/internal/registry"
	"day017c_tatara_go/internal/rng"
	"day017c_tatara_go/internal/scenarios"
	"day017c_tatara_go/internal/seepage"
	"day017c_tatara_go/internal/tailings"
	"math"
	"strings"
	"testing"
)

func TestTataraS15(t *testing.T) {
	// 1. PRNG, FNV-1a, and anti-FMA MulNoFMA / AddMulNoFMA
	ra := rng.NewXoshiro256Pp(54321)
	rb := rng.NewXoshiro256Pp(54321)
	for i := 0; i < 64; i++ {
		if ra.NextUint64() != rb.NextUint64() {
			t.Fatalf("PRNG mismatch at step %d", i)
		}
	}
	if rng.Fnv1aBytes([]byte{}) != rng.FNV1AOffsetBasis {
		t.Fatalf("FNV-1a empty mismatch")
	}
	if rng.Fnv1aBytes([]byte("hello")) != 0xa430d84680aabd0b {
		t.Fatalf("FNV-1a hello mismatch")
	}
	a := 1.0000001192092896
	b := 1.0000001192092896
	c := -1.0000002384185791
	if rng.AddMulNoFMA(a, b, c) != rng.MulNoFMA(a, b)+c {
		t.Fatalf("AddMulNoFMA mismatch vs MulNoFMA + c")
	}

	// 2. Registry & 10-cluster operational graph
	reg := registry.BuildRegistry()
	if len(reg.Entities) != registry.NumEntities || len(reg.Roles) != registry.NumRoles ||
		len(reg.Ecosystems) != registry.NumEcosystems || len(reg.Clusters) != registry.NumClusters {
		t.Fatalf("registry dimensions mismatch")
	}
	for rid, cnt := range reg.RoleUsageCounts {
		if cnt < 3 {
			t.Fatalf("role %d used %d < 3", rid, cnt)
		}
	}

	// 3. Hand-calculated fixtures
	if !tailings.VerifyTailingsFixture() || !seepage.VerifySeepageFixture() ||
		!closure.VerifyClosureFixture() || !assurance.VerifyAssuranceFixture() {
		t.Fatalf("hand fixture failed")
	}

	// 4. Independent 3 ledgers & finite bounds
	fg := pairs.NewFlatOpGraph(reg.Clusters)
	ws := model.NewWorkerScratch(&reg)
	spec0 := scenarios.DecodeScenario(0)
	m0 := model.RunSingleScenario(spec0, &reg, &fg, ws, false, -1, -1, nil)
	if m0.TailingsLedgerResidual != 0 || m0.SeepageLedgerResidual != 0 || m0.AssuranceLedgerResidual != 0 {
		t.Fatalf("ledger residual non-zero: tail=%d seep=%d assure=%d",
			m0.TailingsLedgerResidual, m0.SeepageLedgerResidual, m0.AssuranceLedgerResidual)
	}
	if m0.ObservedPairs != pairs.ExpectedPairs || m0.MissingPairs != 0 || m0.SelfPairs != 0 {
		t.Fatalf("all-pairs mismatch: obs=%d miss=%d self=%d", m0.ObservedPairs, m0.MissingPairs, m0.SelfPairs)
	}
	if math.IsNaN(m0.MeanPairFlux) || math.IsInf(m0.MeanPairFlux, 0) {
		t.Fatalf("non-finite mean pair flux")
	}

	// 5. All-pairs hole negative control (missing_pairs == 1) & sensitivity
	var bm pairs.PairBitmap
	var st pairs.PairEntityArrays
	for i := 0; i < registry.NumEntities; i++ {
		st.TailRatio[i] = 0.9
		st.StageRatio[i] = 0.5
		st.SeepRatio[i] = 0.4
	}
	holeRes := pairs.EvaluateAllPairs(9, &st, &fg, &bm, 12, 33)
	if holeRes.ObservedPairs != pairs.ExpectedPairs-1 || holeRes.MissingPairs != 1 || holeRes.SelfPairs != 0 {
		t.Fatalf("hole check failed: obs=%d miss=%d self=%d", holeRes.ObservedPairs, holeRes.MissingPairs, holeRes.SelfPairs)
	}
	fullA := pairs.EvaluateAllPairs(9, &st, &fg, &bm, -1, -1)
	st.TailRatio[12] = 1.65
	fullB := pairs.EvaluateAllPairs(9, &st, &fg, &bm, -1, -1)
	if math.Float64bits(fullA.MeanPairFlux) == math.Float64bits(fullB.MeanPairFlux) {
		t.Fatalf("pair flux did not change when entity attribute changed")
	}

	// 6. Worker parity 1 vs 4
	ids := make([]uint32, 8)
	for i := range ids {
		ids[i] = uint32(i * scenarios.NumPolicies)
	}
	_, _, a1 := audit.RunParallel(ids, &reg, 1, -1)
	_, _, a4 := audit.RunParallel(ids, &reg, 4, -1)
	if a1.CSVFnv1a != a4.CSVFnv1a || a1.LoopAllocs != 0 || a1.PairFailures != 0 || a1.LedgerFailures != 0 {
		t.Fatalf("worker parity or audit failed: a1=%+v a4=%+v", a1, a4)
	}

	// 7. Zero hot-loop allocations check via testing.AllocsPerRun
	allocs := testing.AllocsPerRun(1, func() {
		_ = model.RunSingleScenario(spec0, &reg, &fg, ws, false, -1, -1, nil)
	})
	if allocs > 0 {
		t.Fatalf("expected 0 hot-loop allocations, got %.1f", allocs)
	}

	// 8. Placebo bit-identical to control on zero-label path
	specPol5 := scenarios.DecodeScenario(5)
	ctrl := model.RunSingleScenario(spec0, &reg, &fg, ws, false, -1, -1, nil)
	plac := model.RunSingleScenario(specPol5, &reg, &fg, ws, true, -1, -1, nil)
	var sbC, sbP strings.Builder
	audit.FormatCSVRow(&ctrl, &sbC)
	audit.FormatCSVRow(&plac, &sbP)
	cParts := strings.SplitN(sbC.String(), ",", 8)
	pParts := strings.SplitN(sbP.String(), ",", 8)
	if len(cParts) < 8 || len(pParts) < 8 || cParts[7] != pParts[7] {
		t.Fatalf("placebo zero-label mismatch:\nctrl=%s\nplac=%s", sbC.String(), sbP.String())
	}
}
