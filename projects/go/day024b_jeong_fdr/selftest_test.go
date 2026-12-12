package selftest_test

import (
	"day024b_jeong_fdr/internal/depend"
	"day024b_jeong_fdr/internal/eval"
	"day024b_jeong_fdr/internal/grid"
	"day024b_jeong_fdr/internal/normal"
	"day024b_jeong_fdr/internal/procedures"
	"day024b_jeong_fdr/internal/rng"
	"math"
	"testing"
)

// TestJeongSelftest verifies all Q24 multiple-testing procedures, dependence generators, and invariants.
func TestJeongSelftest(t *testing.T) {
	// 1. PRNG fixed vector & MulNoFMA.
	r := rng.NewXoshiro256PP(grid.Seed)
	v1, v2 := r.Next(), r.Next()
	rDup := rng.NewXoshiro256PP(grid.Seed)
	if rDup.Next() != v1 || rDup.Next() != v2 {
		t.Fatalf("PRNG not deterministic")
	}
	if rng.MulNoFMA(1e16, 1.0, -1e16) != 0.0 {
		t.Fatalf("MulNoFMA failed")
	}
	if math.Abs(rng.InvNormCDF(1.0-0.01/10.0)-3.0902323061678136) > 1e-10 {
		t.Fatalf("InvNormCDF mismatch: %v", rng.InvNormCDF(1.0-0.01/10.0))
	}

	// 2. Hand example (m=5, q=0.10): BH, Holm, Bonferroni, BY, adj.
	// Sorted p: [0.005, 0.025, 0.035, 0.075, 0.50]; BH thresholds: [0.02, 0.04, 0.06, 0.08, 0.10] -> k*=4.
	// Holm thresholds: [0.02, 0.025, 0.0333, 0.05, 0.10] -> k_holm=2; Bonferroni thr=0.02 -> k_bonf=1.
	handP := []float64{0.50, 0.025, 0.075, 0.005, 0.035}
	items := make([]procedures.PIdx, 5)
	scr := make([]procedures.PIdx, 5)
	for i, pv := range handP {
		items[i] = procedures.PIdx{P: pv, Idx: i}
	}
	procedures.SortPIdx(items, scr)
	if got := procedures.BHCount(items, 0.10); got != 4 {
		t.Fatalf("hand BH got %d want 4", got)
	}
	if got := procedures.BHCountDirect(handP, 0.10); got != 4 {
		t.Fatalf("hand BH direct got %d want 4", got)
	}
	if got := procedures.HolmCount(items, 0.10); got != 2 {
		t.Fatalf("hand Holm got %d want 2", got)
	}
	if got := procedures.BonferroniCount(items, 0.10); got != 1 {
		t.Fatalf("hand Bonf got %d want 1", got)
	}
	cm5 := procedures.HarmonicNumber(5)
	if got := procedures.BHCount(items, 0.10/cm5); got > 4 {
		t.Fatalf("BY > BH unexpected")
	}
	adj := make([]float64, 5)
	procedures.BHAdjusted(items, adj)
	if math.Abs(adj[0]-0.025) > 1e-14 || math.Abs(adj[3]-0.09375) > 1e-14 {
		t.Fatalf("hand BH adj unexpected: %v", adj)
	}

	// 3. Phi via math.Erfc vs series/CF.
	for _, z := range []float64{-6.0, -2.5, 0.0, 2.5, 6.0} {
		if math.Abs(normal.CDF(z)-normal.CDFSeriesCF(z)) > 1e-10 {
			t.Fatalf("Phi mismatch at z=%v", z)
		}
	}

	// 4. Dependence generator empirical correlations (pos rho=0.5, neg rho=-0.9).
	const nCorr = 5000
	rDep := rng.NewXoshiro256PP(grid.Seed ^ 0xD1)
	zD := make([]float64, 2)
	pD := make([]float64, 2)
	var sum01Pos, sum01Neg float64
	for i := 0; i < nCorr; i++ {
		depend.GeneratePValues(rDep, 2, 2, 0.0, depend.Pos, zD, pD)
		sum01Pos += zD[0] * zD[1]
		depend.GeneratePValues(rDep, 2, 2, 0.0, depend.Neg, zD, pD)
		sum01Neg += zD[0] * zD[1]
	}
	if math.Abs(sum01Pos/nCorr-0.5) > 0.08 || math.Abs(sum01Neg/nCorr+0.9) > 0.08 {
		t.Fatalf("dependence correlation out of range: pos=%.3f neg=%.3f", sum01Pos/nCorr, sum01Neg/nCorr)
	}

	// 5. Cell IDs & worker 1 vs 4 parity on mini grid.
	specs := grid.BuildSpecs()
	if len(specs) != 288 || specs[0].ID != "JG_000" || specs[287].ID != "JG_287" {
		t.Fatalf("grid spec IDs unexpected")
	}
	_, chk1 := grid.Run(specs[:12], grid.SmallReps, 1, nil)
	_, chk4 := grid.Run(specs[:12], grid.SmallReps, 4, nil)
	if chk1 != chk4 {
		t.Fatalf("worker 1 vs 4 parity mismatch: %s vs %s", chk1, chk4)
	}

	// 6. NaN guard & hampa synthetic detector.
	var flags []eval.VacuousFlag
	if eval.EvaluateCriterion("NAN_TEST", math.NaN(), 1.0, ">=", 1.0, false, &flags) != "belum_diketahui" {
		t.Fatalf("NaN guard failed")
	}
	if !eval.CheckVacuousDetector() {
		t.Fatalf("hampa detector failed")
	}
}
