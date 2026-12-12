package mesta_test

import (
	"math"
	"mesta/internal/beta"
	"mesta/internal/eval"
	"mesta/internal/gittins"
	"mesta/internal/grid"
	"mesta/internal/policy"
	"mesta/internal/restart"
	"mesta/internal/rng"
	"mesta/internal/twoarm"
	"testing"
)

// TestMestaSelftest is the single GO-04 / QNT-08 test entry covering PRNG, FMA,
// Gittins calibration, restart-in-state, posterior shift, two-arm DP vs forward memo,
// tie-breaking, probability conservation, worker parity, NaN guard, and vacuous detector.
func TestMestaSelftest(t *testing.T) {
	t.Run("PRNG_FixedVectors_and_MulNoFMA_and_InvNormCDF", func(t *testing.T) {
		r1 := rng.New(2026121250)
		r2 := rng.New(2026121250)
		for i := 0; i < 8; i++ {
			a, b := r1.NextU64(), r2.NextU64()
			if a != b || a == 0 {
				t.Fatalf("PRNG mismatch at %d: %d vs %d", i, a, b)
			}
		}
		v := rng.MulNoFMA(1.0+1e-8, 1.0-1e-8, -1.0)
		if math.Abs(v-(-1e-16)) > 1e-15 {
			t.Fatalf("MulNoFMA unexpected: %.16e", v)
		}
		zA := rng.InvNormCDF(1.0 - 0.05/8.0)
		if math.Abs(zA-2.497705) > 1e-4 {
			t.Fatalf("z_crit_A mismatch: %.6f", zA)
		}
	})

	t.Run("Calibration_HandExample_Dominance_and_RetireM", func(t *testing.T) {
		sc := gittins.NewScratch(140)
		// Hand example: beta=0.5, Beta(1,1) at (0,0): known ~0.559019 >= m=0.5
		nu00 := gittins.CalibrateIndex(1, 1, 0, 0, 0.5, 34, sc)
		if math.Abs(nu00-0.559019) > 1e-4 || nu00 < 0.5 {
			t.Fatalf("nu(0,0) at beta=0.5 unexpected: %.6f", nu00)
		}
		// Large M=0.95 > nu(0,0): retiring strictly dominates continuing -> W_M == M/(1-beta)
		wLarge := gittins.EvalRetirementDP(1, 1, 0, 0, 0.5, 0.95, 34, sc)
		if math.Abs(wLarge-0.95/0.5) > 1e-12 {
			t.Fatalf("retire should dominate for M=0.95: got %.12f want %.12f", wLarge, 0.95/0.5)
		}
		// Forward memo W_M(s,f) at M=nu equals nu/(1-beta)
		wFwd := gittins.ForwardMemoW(1, 1, 0, 0, 0.5, nu00, 34)
		if math.Abs(wFwd-nu00/0.5) > 1e-9 {
			t.Fatalf("calibration identity failed: %.12f vs %.12f", wFwd, nu00/0.5)
		}
	})

	t.Run("RestartInState_and_PosteriorShift", func(t *testing.T) {
		sc := gittins.NewScratch(140)
		for _, tc := range []struct {
			a, b float64
			s, f int
			disc float64
			d    int
		}{
			{1, 1, 0, 0, 0.5, 34},
			{2, 1, 1, 2, 0.7, 65},
			{1, 3, 2, 1, 0.3, 20},
		} {
			nuCal := gittins.CalibrateIndex(tc.a, tc.b, tc.s, tc.f, tc.disc, tc.d, sc)
			nuKV := restart.ComputeIndexKV(tc.a, tc.b, tc.s, tc.f, tc.disc, tc.d)
			if math.Abs(nuCal-nuKV) > 1e-8 {
				t.Fatalf("calibration vs KV mismatch: %.10f vs %.10f", nuCal, nuKV)
			}
		}
		// Posterior shift: Beta(1,1) at (2, 1) == Beta(3, 2) at (0, 0)
		n1 := gittins.CalibrateIndex(1, 1, 2, 1, 0.7, 65, sc)
		n2 := gittins.CalibrateIndex(3, 2, 0, 0, 0.7, 65, sc)
		if math.Abs(n1-n2) > 1e-12 {
			t.Fatalf("posterior shift mismatch: %.12f vs %.12f", n1, n2)
		}
	})

	t.Run("TwoArm_BackwardVsForwardMemo_TieBreaker_ProbConservation", func(t *testing.T) {
		tbl := grid.EnsureNuTableForMini(14, 2)
		sc := twoarm.NewScratch(14)
		p1 := beta.LockedPriors[0]
		p2 := beta.LockedPriors[1]
		ev := twoarm.EvaluateExact(p1, p2, 0.5, 12, tbl.Data[1][0], tbl.Data[1][1], tbl.Stride, sc)
		vFwd := twoarm.ForwardMemoOptimal(p1, p2, 0.5, 12)
		if math.Abs(ev.VOpt-vFwd) > 1e-12 {
			t.Fatalf("backward vs forward memo V* mismatch: %.12f vs %.12f", ev.VOpt, vFwd)
		}
		if ev.MaxProbErr > 1e-12 || ev.HasNaNInf {
			t.Fatalf("prob conservation failed: err=%.3e nan=%v", ev.MaxProbErr, ev.HasNaNInf)
		}
		// Symmetric priors choose arm 0 identically
		evSym := twoarm.EvaluateExact(p1, p1, 0.5, 12, tbl.Data[1][0], tbl.Data[1][0], tbl.Stride, sc)
		if evSym.FirstPullGi != 0 || evSym.FirstPullGr != 0 {
			t.Fatalf("symmetric tie-breaker failed: gi=%d gr=%d", evSym.FirstPullGi, evSym.FirstPullGr)
		}
		d := policy.DecideFirstPull(p1, p1, 0.55, 0.55+5e-13)
		if d.PullGi != 0 || d.PullGr != 0 {
			t.Fatalf("near-tie within 1e-12 should pick arm 0")
		}
	})

	t.Run("CellIDLookup_and_WorkerParity", func(t *testing.T) {
		idxSpecs := grid.BuildFullIndexSpecs()
		polSpecs := grid.BuildFullPolicySpecs()
		if len(idxSpecs) != 16872 || len(polSpecs) != 432 {
			t.Fatalf("unexpected grid counts: %d, %d", len(idxSpecs), len(polSpecs))
		}
		idxMap := make(map[string]bool, len(idxSpecs))
		for _, s := range idxSpecs {
			idxMap[s.ID] = true
		}
		if !idxMap["IDX_B1_P0_S00_F00"] {
			t.Fatalf("canonical index ID missing")
		}
		miniIdx, miniPol := grid.BuildMiniGrids()
		tbl := grid.EnsureNuTableForMini(18, 2)
		cs1 := grid.ComputeGridChecksum(grid.RunIndexGrid(miniIdx, 1), grid.RunPolicyGrid(miniPol, &tbl, 1))
		cs4 := grid.ComputeGridChecksum(grid.RunIndexGrid(miniIdx, 4), grid.RunPolicyGrid(miniPol, &tbl, 4))
		if cs1 != cs4 {
			t.Fatalf("worker 1 vs 4 parity mismatch: %s vs %s", cs1, cs4)
		}
	})

	t.Run("NaN_Guard_and_VacuousDetector", func(t *testing.T) {
		v1, _ := eval.CheckVacuous(1e-15, 1.0, 0.5)
		v2, _ := eval.CheckVacuous(0.01, 1200.0, 0.5)
		v3, _ := eval.CheckVacuous(0.01, 1.0, 55.0)
		vOK, _ := eval.CheckVacuous(0.01, 2.0, 0.5)
		if !v1 || !v2 || !v3 || vOK {
			t.Fatalf("vacuous detector failed: %v %v %v %v", v1, v2, v3, vOK)
		}
		if st := eval.EvaluateCriterion(true, false, true); st != "hampa" {
			t.Fatalf("vacuous criterion must return hampa, got %s", st)
		}
		if !math.IsNaN(rng.InvNormCDF(0.0)) {
			t.Fatalf("InvNormCDF(0) must return NaN")
		}
	})
}
