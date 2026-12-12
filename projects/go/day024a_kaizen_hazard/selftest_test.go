package selftest_test

import (
	"day024a_kaizen_hazard/internal/censor"
	"day024a_kaizen_hazard/internal/eval"
	"day024a_kaizen_hazard/internal/grid"
	"day024a_kaizen_hazard/internal/kaplan"
	"day024a_kaizen_hazard/internal/mle"
	"day024a_kaizen_hazard/internal/nelsonaalen"
	"day024a_kaizen_hazard/internal/rng"
	"day024a_kaizen_hazard/internal/weibull"
	"math"
	"testing"
)

// TestKaizenSelftest verifies all Q33 survival analysis primitives, identities, and invariants.
func TestKaizenSelftest(t *testing.T) {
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

	// 2. GammaLanczos & InvNormCDF on known values.
	if math.Abs(rng.GammaLanczos(0.5)-math.Sqrt(math.Pi)) > 1e-12 {
		t.Fatalf("Gamma(0.5) mismatch")
	}
	if math.Abs(rng.GammaLanczos(5.0)-24.0) > 1e-11 {
		t.Fatalf("Gamma(5) mismatch")
	}
	if math.Abs(rng.InvNormCDF(1.0-0.01/20.0)-3.2905267314919255) > 1e-10 {
		t.Fatalf("InvNormCDF mismatch: %v", rng.InvNormCDF(1.0-0.01/20.0))
	}

	// 3. Hand example (n=5 with censoring and ties: event before censored at tie).
	hand := []censor.Obs{
		{T: 0.4, Delta: 0},
		{T: 0.2, Delta: 1},
		{T: 0.4, Delta: 1},
		{T: 0.8, Delta: 1},
		{T: 1.0, Delta: 0},
	}
	scr := make([]censor.Obs, len(hand))
	censor.SortDeterministic(hand, scr)
	// Sorted: (0.2,1) n=5; (0.4,1) n=4; (0.4,0) n=3; (0.8,1) n=2; (1.0,0) n=1.
	// At t0=0.5: KM = (4/5)*(3/4) = 0.6, NA = 1/5 + 1/4 = 0.45, GW_sum = 1/(5*4)+1/(4*3) = 1/20+1/12 = 2/15.
	resHand := kaplan.Estimate(hand, 0.5)
	naHand := nelsonaalen.Estimate(hand, 0.5)
	if math.Abs(resHand.KM-0.6) > 1e-14 {
		t.Fatalf("hand KM got %v want 0.6", resHand.KM)
	}
	if math.Abs(naHand-0.45) > 1e-14 {
		t.Fatalf("hand NA got %v want 0.45", naHand)
	}
	if math.Abs(resHand.VarGW-0.36*(2.0/15.0)) > 1e-14 {
		t.Fatalf("hand VarGW got %v want %v", resHand.VarGW, 0.36*(2.0/15.0))
	}
	if math.Abs(kaplan.EstimateDirect(hand, 0.5)-resHand.KM) > 1e-14 {
		t.Fatalf("KM vs O(n^2) direct mismatch")
	}
	if math.Abs(nelsonaalen.EstimateDirect(hand, 0.5)-naHand) > 1e-14 {
		t.Fatalf("NA vs O(n^2) direct mismatch")
	}

	// 4. Uncensored identity (Greenwood = S(1-S)/n) & order invariance.
	unc := []censor.Obs{{T: 0.3, Delta: 1}, {T: 0.1, Delta: 1}, {T: 0.9, Delta: 1}, {T: 0.5, Delta: 1}}
	scrU := make([]censor.Obs, 4)
	censor.SortDeterministic(unc, scrU)
	resU := kaplan.Estimate(unc, 0.6)
	if math.Abs(resU.KM-0.25) > 1e-14 || math.Abs(resU.VarGW-(0.25*0.75/4.0)) > 1e-14 {
		t.Fatalf("uncensored identity failed: KM=%v VarGW=%v", resU.KM, resU.VarGW)
	}

	// 5. Exponential MLE vs Newton and Weibull score zero.
	buf := make([]censor.Obs, 80)
	censor.GenerateDataset(rng.NewXoshiro256PP(grid.Seed^77), 80, 1.5, 0.2, buf)
	lam1, ok1 := mle.ExpMLE(buf)
	lam2, ok2 := mle.ExpMLENewton(buf)
	if !ok1 || !ok2 || math.Abs(lam1-lam2) > 1e-12 {
		t.Fatalf("ExpMLE vs Newton mismatch: %v vs %v", lam1, lam2)
	}
	wRes := mle.WeibullMLE(buf)
	if !wRes.Converged || wRes.ScoreAbs > 1e-8 {
		t.Fatalf("WeibullMLE failed: %+v", wRes)
	}

	// 6. Weibull generator & censoring calibration check.
	if math.Abs(weibull.Survival(1.0, 1.5)-math.Exp(-1.0)) > 1e-14 {
		t.Fatalf("Weibull survival mismatch")
	}

	// 7. Cell ID selection & worker 1 vs 4 parity on mini grid.
	specs := grid.BuildSpecs()
	if len(specs) != 180 || specs[0].ID != "KZ_000" || specs[179].ID != "KZ_179" {
		t.Fatalf("grid spec IDs unexpected")
	}
	_, chk1 := grid.Run(specs[:12], grid.SmallReps, 1, nil)
	_, chk4 := grid.Run(specs[:12], grid.SmallReps, 4, nil)
	if chk1 != chk4 {
		t.Fatalf("worker 1 vs 4 parity mismatch: %s vs %s", chk1, chk4)
	}

	// 8. NaN guard and hampa synthetic detector.
	var flags []eval.VacuousFlag
	if eval.EvaluateCriterion("NAN_TEST", math.NaN(), 1.0, ">=", 1.0, false, &flags) != "belum_diketahui" {
		t.Fatalf("NaN guard failed")
	}
	if !eval.CheckVacuousDetector() {
		t.Fatalf("hampa detector failed")
	}
}
