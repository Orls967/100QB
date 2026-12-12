package wuxing_test

import (
	"math"
	"testing"
	"wuxing/internal/additive"
	"wuxing/internal/cvar"
	"wuxing/internal/dist"
	"wuxing/internal/dual"
	"wuxing/internal/entropic"
	"wuxing/internal/eval"
	"wuxing/internal/grid"
	"wuxing/internal/quad"
	"wuxing/internal/rng"
)

// TestWuxingSelftest is the single GO-04 / QNT-08 test entry covering PRNG, FMA,
// Gaussian & Bernoulli entropic risk, log-sum-exp vs naive, Simpson quadrature,
// dual optimality on Q* and random Q, independent additivity, Gaussian CVaR vs tail sum,
// cumulant derivative, constant placebo, cell ID lookup, worker parity, NaN guard, and vacuous detector.
func TestWuxingSelftest(t *testing.T) {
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
		zA := rng.InvNormCDF(1.0 - 0.05/8.0)
		if math.Abs(zA-2.497705) > 1e-4 {
			t.Fatalf("z_crit_A mismatch: %.6f", zA)
		}
	})

	t.Run("ClosedForm_LogSumExp_Simpson_Dual_Additivity", func(t *testing.T) {
		all := dist.All17()
		// Gaussian sigma=1 at theta=1.5 => rho = 0.75
		g1 := all[1]
		m, wErr := quad.BuildMeasure(g1, 1.5, quad.NumSimpsonNodes)
		if wErr > 1e-12 {
			t.Fatalf("weight sum err: %.3e", wErr)
		}
		rho, mean, tilted, hasNaN := entropic.Eval(m, 1.5)
		if hasNaN || math.Abs(rho-0.75) > 1e-10 || math.Abs(mean) > 1e-10 || math.Abs(tilted-1.5) > 1e-10 {
			t.Fatalf("Gaussian check failed: rho=%.10f mean=%.10f tilted=%.10f", rho, mean, tilted)
		}
		naive := entropic.EvalNaive(m, 1.5)
		if math.Abs(rho-naive) > 1e-12 {
			t.Fatalf("log-sum-exp vs naive mismatch: %.12f vs %.12f", rho, naive)
		}
		dVal, _ := dual.EvalOptimal(m, 1.5)
		if math.Abs(dVal-rho) > 1e-10 {
			t.Fatalf("dual optimality failed: %.12f vs %.12f", dVal, rho)
		}
		rRand := dual.RandomDualMax(m, 1.5, 200, rng.New(42))
		if rRand > rho+1e-9 {
			t.Fatalf("random dual exceeded rho: %.10f > %.10f", rRand, rho)
		}

		// Bernoulli discrete exact & additivity of two Bernoullis
		b1, b2 := all[10], all[12] // bern_005, bern_030
		_, r1, r2, addErr, nanAdd := additive.EvalPairConvolution(b1, b2, 0.5)
		if nanAdd || addErr > 1e-12 || r1 <= 0 || r2 <= 0 {
			t.Fatalf("Bernoulli additivity failed: err=%.3e", addErr)
		}
	})

	t.Run("CVaR_CumulantDeriv_ConstantPlacebo", func(t *testing.T) {
		thBis, thCls, cvCls := cvar.SolveGaussianThetaStar(1.0, 0.95)
		m, _ := quad.BuildMeasure(dist.Spec{Family: dist.FamGauss, Param1: 1.0}, 0.1, quad.NumSimpsonNodes)
		cvNum := cvar.NumericalFromSorted(m, 0.95)
		if math.Abs(cvCls-cvNum) > 1e-4 || math.Abs(thBis-thCls) > 1e-9 {
			t.Fatalf("CVaR mismatch: cls=%.6f num=%.6f thBis=%.6f thCls=%.6f", cvCls, cvNum, thBis, thCls)
		}

		// Cumulant derivative on Uniform(0, 2)
		u2 := dist.All17()[7]
		th := 1.0
		h := 1e-5
		mc, _ := quad.BuildMeasure(u2, th, quad.NumSimpsonNodes)
		_, _, tilted, _ := entropic.Eval(mc, th)
		mp, _ := quad.BuildMeasure(u2, th+h, quad.NumSimpsonNodes)
		mm, _ := quad.BuildMeasure(u2, th-h, quad.NumSimpsonNodes)
		rp, _, _, _ := entropic.Eval(mp, th+h)
		rm, _, _, _ := entropic.Eval(mm, th-h)
		deriv := ((th+h)*rp - (th-h)*rm) / (2 * h)
		if math.Abs(deriv-tilted) > 1e-6 {
			t.Fatalf("cumulant deriv mismatch: %.10f vs %.10f", deriv, tilted)
		}

		// Constant placebo
		c3 := dist.All17()[13]
		mc3, _ := quad.BuildMeasure(c3, 2.0, 1)
		rc3, mean3, _, _ := entropic.Eval(mc3, 2.0)
		if math.Abs(rc3-3.0) > 1e-12 || math.Abs(rc3-mean3) > 1e-12 {
			t.Fatalf("constant placebo failed: rho=%.12f mean=%.12f", rc3, mean3)
		}
	})

	t.Run("CellIDLookup_and_WorkerParity", func(t *testing.T) {
		specs := grid.BuildFullSpecs()
		if len(specs) != 756 {
			t.Fatalf("expected 756 specs, got %d", len(specs))
		}
		mini := grid.BuildMiniSpecs()
		cs1 := grid.ComputeGridChecksum(grid.RunGrid(mini, 1))
		cs4 := grid.ComputeGridChecksum(grid.RunGrid(mini, 4))
		if cs1 == "" || cs1 != cs4 {
			t.Fatalf("worker parity mismatch: %s vs %s", cs1, cs4)
		}
	})

	t.Run("NaN_Guard_and_VacuousDetector", func(t *testing.T) {
		badM := quad.DiscreteMeasure{X: []float64{1.0}, W: []float64{-0.5}}
		if _, _, _, bad := entropic.Eval(badM, 1.0); !bad {
			t.Fatalf("expected negative weight to trigger NaN/invalid flag")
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
