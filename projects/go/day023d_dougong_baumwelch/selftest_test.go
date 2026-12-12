package dougong_test

import (
	"dougong/internal/bic"
	"dougong/internal/em"
	"dougong/internal/eval"
	"dougong/internal/forward"
	"dougong/internal/grid"
	"dougong/internal/hmm"
	"dougong/internal/rng"
	"dougong/internal/viterbi"
	"math"
	"testing"
)

// TestDougongSelftest is the single GO-04 / QNT-08 test entry covering PRNG, FMA,
// scaled forward vs brute-force K^T and log-space forward, Viterbi vs enumeration,
// posterior gamma vs enumeration, xi-gamma consistency, K=1 MLE, EM monotonicity,
// label invariance, BIC hand example, cell ID lookup, worker parity, NaN guard, and vacuous detector.
func TestDougongSelftest(t *testing.T) {
	t.Run("PRNG_FixedVectors_and_MulNoFMA_and_InvNormCDF", func(t *testing.T) {
		r1 := rng.New(grid.LockedSeed)
		r2 := rng.New(grid.LockedSeed)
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
		zA := rng.InvNormCDF(1.0 - 0.05/14.0)
		if math.Abs(zA-2.690110) > 1e-4 {
			t.Fatalf("z_crit_A mismatch: %.6f", zA)
		}
	})

	t.Run("Forward_Backward_Viterbi_vs_Enumeration_and_LogSpace", func(t *testing.T) {
		p := hmm.TrueParams(0.8, "sedang")
		r := rng.New(12345)
		obs := hmm.GenerateHMMSequence(p, 8, r)
		fSc := forward.NewScratch(16, 2, 3)
		vSc := viterbi.NewScratch(16, 2)

		llSc, ok := forward.ScaledForward(p, obs, fSc)
		if !ok {
			t.Fatalf("ScaledForward returned !ok")
		}
		forward.ScaledBackwardAndAccumulate(p, obs, fSc)
		if fSc.MaxExpectConsErr > 1e-12 {
			t.Fatalf("expectation consistency err too large: %.3e", fSc.MaxExpectConsErr)
		}
		llLog := forward.LogSpaceForward(p, obs)
		if math.Abs(llSc-llLog) > 1e-12 {
			t.Fatalf("scaled vs log-space mismatch: %.12f vs %.12f", llSc, llLog)
		}
		llBrute, gBrute := forward.BruteForceEnumerate(p, obs)
		if math.Abs(llSc-llBrute) > 1e-12 {
			t.Fatalf("scaled vs brute mismatch: %.12f vs %.12f", llSc, llBrute)
		}
		for step := 0; step < len(obs); step++ {
			for i := 0; i < 2; i++ {
				if math.Abs(fSc.Gamma[step*2+i]-gBrute[step][i]) > 1e-12 {
					t.Fatalf("gamma mismatch at t=%d, i=%d", step, i)
				}
			}
		}

		lpVit, pathVit := viterbi.Decode(p, obs, vSc)
		lpBrute, pathBrute := viterbi.BruteForceBestPath(p, obs)
		if math.Abs(lpVit-lpBrute) > 1e-12 {
			t.Fatalf("viterbi vs brute logProb mismatch: %.12f vs %.12f", lpVit, lpBrute)
		}
		if lpVit > llSc+1e-12 {
			t.Fatalf("viterbi > marginal logL")
		}
		for step := range obs {
			if pathVit[step] != pathBrute[step] {
				t.Fatalf("viterbi path mismatch at t=%d", step)
			}
		}
	})

	t.Run("EM_Monotonicity_K1MLE_LabelSwap_and_BIC", func(t *testing.T) {
		pTrue := hmm.TrueParams(0.9, "kuat")
		r := rng.New(999)
		obs := hmm.GenerateHMMSequence(pTrue, 400, r)
		fSc := forward.NewScratch(400, 2, 3)

		init := em.InitRandomDirichlet3(2, 3, r)
		res := em.RunBaumWelch(init, obs, fSc)
		if res.MonoViol > 0 || res.HasNaNInf {
			t.Fatalf("EM monotonicity or NaN failure: mono=%d nan=%v", res.MonoViol, res.HasNaNInf)
		}
		sw := hmm.SwapStates(res.Params)
		llSw, ok := forward.ScaledForward(sw, obs, fSc)
		if !ok || math.Abs(llSw-res.LogL) > 1e-10 {
			t.Fatalf("label invariance failed: %.12f vs %.12f", llSw, res.LogL)
		}

		// K=1 closed-form MLE vs one EM step
		mleP, mleLL, bic1 := bic.K1ClosedFormMLE(obs, 3)
		fSc1 := forward.NewScratch(400, 1, 3)
		p1 := hmm.NewParams(1, 3)
		p1.Pi[0], p1.A[0][0] = 1.0, 1.0
		r.SampleDirichlet3(p1.B[0])
		forward.ScaledForward(p1, obs, fSc1)
		forward.ScaledBackwardAndAccumulate(p1, obs, fSc1)
		em.MStep(p1, fSc1)
		ll1, _ := forward.ScaledForward(p1, obs, fSc1)
		if math.Abs(ll1-mleLL) > 1e-11 {
			t.Fatalf("K=1 EM vs MLE mismatch: %.12f vs %.12f", ll1, mleLL)
		}
		for m := 0; m < 3; m++ {
			if math.Abs(p1.B[0][m]-mleP[m]) > 1e-12 {
				t.Fatalf("K=1 prob mismatch at m=%d", m)
			}
		}
		bic2 := bic.Compute(res.LogL, bic.NumParams(2, 3), 400)
		if bic.SelectModel(bic1, bic2) != 2 {
			t.Fatalf("expected BIC to prefer K=2 on strong rho=0.9 sequence, got 1 (bic1=%.2f, bic2=%.2f)", bic1, bic2)
		}
	})

	t.Run("CellIDLookup_and_WorkerParity", func(t *testing.T) {
		specs := grid.BuildFullSpecs()
		if len(specs) != 39 {
			t.Fatalf("expected 39 specs, got %d", len(specs))
		}
		mini := grid.BuildMiniSpecs()
		cs1 := grid.ComputeGridChecksum(grid.RunGrid(mini, 1))
		cs4 := grid.ComputeGridChecksum(grid.RunGrid(mini, 4))
		if cs1 == "" || cs1 != cs4 {
			t.Fatalf("worker parity mismatch: %s vs %s", cs1, cs4)
		}
	})

	t.Run("NaN_Guard_and_VacuousDetector", func(t *testing.T) {
		pBad := hmm.NewParams(2, 3)
		fSc := forward.NewScratch(4, 2, 3)
		if _, ok := forward.ScaledForward(pBad, []int{0, 1}, fSc); ok {
			t.Fatalf("expected c_t=0 guard to return !ok")
		}
		if v, _ := eval.CheckVacuous(1e-15, 1.0, 0.5); !v {
			t.Fatalf("expected se_floor vacuous trigger")
		}
		if v, _ := eval.CheckVacuous(0.1, 2000.0, 0.5); !v {
			t.Fatalf("expected |t_stat| vacuous trigger")
		}
		if v, _ := eval.CheckVacuous(0.1, 1.0, 60.0); !v {
			t.Fatalf("expected |cohen_d| vacuous trigger")
		}
		if v, _ := eval.CheckVacuous(0.1, 1.0, 0.5); v {
			t.Fatalf("unexpected vacuous trigger on normal input")
		}
	})
}
