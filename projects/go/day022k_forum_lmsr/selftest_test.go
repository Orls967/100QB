package forum_test

import (
	"forum/internal/dirichlet"
	"forum/internal/eval"
	"forum/internal/grid"
	"forum/internal/kl"
	"forum/internal/lmsr"
	"forum/internal/rng"
	"forum/internal/special"
	"forum/internal/trades"
	"math"
	"testing"
)

func TestForumSelftest(t *testing.T) {
	t.Run("PRNG_FixedVectors", func(t *testing.T) {
		var s uint64 = 42
		v1 := rng.SplitMix64(&s)
		v2 := rng.SplitMix64(&s)
		if v1 == 0 || v2 == 0 || v1 == v2 {
			t.Fatalf("unexpected SplitMix64 outputs: %d %d", v1, v2)
		}
		r1 := rng.New(123456789)
		r2 := rng.New(123456789)
		for i := 0; i < 16; i++ {
			if r1.NextU64() != r2.NextU64() {
				t.Fatalf("xoshiro256++ determinism mismatch at %d", i)
			}
		}
	})

	t.Run("MulNoFMA", func(t *testing.T) {
		got := rng.MulNoFMA(1.0+1e-8, 1.0-1e-8, -1.0)
		if math.Abs(got-(-1e-16)) > 1e-15 {
			t.Fatalf("MulNoFMA unexpected: %e", got)
		}
	})

	t.Run("InvNormCDF_ZCrit", func(t *testing.T) {
		zc := rng.InvNormCDF(1.0 - 0.05/20.0)
		if math.Abs(zc-2.807033768343804) > 1e-6 {
			t.Fatalf("z_crit(m=10) mismatch: %.10f", zc)
		}
		zcA := rng.InvNormCDF(1.0 - 0.05/24.0)
		if math.Abs(zcA-2.8652605) > 1e-5 {
			t.Fatalf("z_crit_A(m_A=12) mismatch: %.10f", zcA)
		}
	})

	t.Run("LogSumExp_Stable_vs_HighPrec", func(t *testing.T) {
		r := rng.New(777)
		vec := make([]float64, 8)
		for k := 0; k < 100; k++ {
			shift := (r.Float64() - 0.5) * 400.0
			for i := range vec {
				vec[i] = shift + (r.Float64()-0.5)*30.0
			}
			got := special.LogSumExpStable(vec)
			ref := special.LogSumExpHighPrec(vec)
			if math.Abs(got-ref) > 1e-12 {
				t.Fatalf("LogSumExp diff=%e > 1e-12", math.Abs(got-ref))
			}
		}
	})

	t.Run("Prices_Losses_Identity_Bound_HandExample", func(t *testing.T) {
		p0 := []float64{0.25, 0.25, 0.25, 0.25}
		q0 := make([]float64, 4)
		b := 10.0
		lmsr.InitQuantities(p0, b, q0)
		pInit := make([]float64, 4)
		c0 := lmsr.Prices(q0, b, pInit)
		if math.Abs(c0) > 1e-12 {
			t.Fatalf("C(q0) = %e != 0", c0)
		}
		target := []float64{0.70, 0.15, 0.10, 0.05}
		q := append([]float64(nil), q0...)
		pCur := append([]float64(nil), pInit...)
		_, c1 := lmsr.TradeToBelief(q, pCur, target, b, c0)

		lossCash := make([]float64, 4)
		lossAna := make([]float64, 4)
		lmsr.Losses(q, q0, c1, c0, lossCash)
		lmsr.LossesAnalytic(pCur, p0, b, lossAna)
		bound, _ := lmsr.WorstBound(p0, b)
		if math.Abs(bound-b*math.Log(4.0)) > 1e-12 {
			t.Fatalf("uniform bound mismatch: %f vs %f", bound, b*math.Log(4.0))
		}
		for i := 0; i < 4; i++ {
			if math.Abs(lossCash[i]-lossAna[i]) > 1e-12 {
				t.Fatalf("loss identity mismatch at %d: %e vs %e", i, lossCash[i], lossAna[i])
			}
			if lossCash[i] > b*math.Log(1.0/p0[i])+1e-12 {
				t.Fatalf("bound violated at %d: %f > %f", i, lossCash[i], b*math.Log(1.0/p0[i]))
			}
		}
		// Expected loss under target == b * KL(target || p0)
		expL := kl.ExpectedLossUnderP(target, lossCash)
		bKL := b * kl.Divergence(target, p0)
		if math.Abs(expL-bKL) > 1e-12 {
			t.Fatalf("KL identity mismatch: %e vs %e", expL, bKL)
		}
	})

	t.Run("Digamma_vs_Series_and_DirichletKL", func(t *testing.T) {
		for _, x := range []float64{0.1, 0.3, 1.0, 1.3, 2.0, 4.0, 10.5, 30.0, 60.0} {
			d := math.Abs(special.Digamma(x) - special.DigammaSeries(x))
			if d > 1e-10 {
				t.Fatalf("Digamma(%.2f) diff=%e > 1e-10", x, d)
			}
		}
		// Exact prototype check: n=3, alpha=1, uniform -> ln(3) - 5/6 = 0.26527895...
		p0 := []float64{1.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0}
		got := kl.ExpectedKLDirichlet(1.0, 1.0, p0)
		want := math.Log(3.0) - 5.0/6.0
		if math.Abs(got-want) > 1e-12 {
			t.Fatalf("Dirichlet KL n=3 alpha=1: got %.12f want %.12f", got, want)
		}
	})

	t.Run("Dirichlet_Sampler_MeanVar", func(t *testing.T) {
		r := rng.New(9991)
		buf := make([]float64, 4)
		const N = 12000
		alpha := 1.0
		var sum, sum2 float64
		for i := 0; i < N; i++ {
			dirichlet.SampleSymmetric(alpha, 4, r, buf)
			sum += buf[0]
			sum2 += buf[0] * buf[0]
		}
		mean := sum / N
		varEmp := (sum2 - sum*sum/N) / (N - 1)
		mu := 0.25
		varTh := (1.0 * 3.0) / (16.0 * 5.0) // 0.0375
		if math.Abs(mean-mu) > 4.0*math.Sqrt(varTh/N) {
			t.Fatalf("Dirichlet mean off: %f vs %f", mean, mu)
		}
		if math.Abs(varEmp-varTh) > 0.005 {
			t.Fatalf("Dirichlet var off: %f vs %f", varEmp, varTh)
		}
	})

	t.Run("PathIndependence_RoundTrip_ScaleInvariance", func(t *testing.T) {
		sc := trades.NewScratch(12)
		p0 := sc.P0[:5]
		q0 := sc.Q0[:5]
		lmsr.BuildPrior(lmsr.PriorGeometric, 5, p0)
		lmsr.InitQuantities(p0, 2.0, q0)
		c0 := lmsr.Cost(q0, 2.0)
		r1 := rng.SeedFrom3(grid.LockedSeed, 7, 3)
		o1 := trades.SimulatePath(5, 2.0, 1.0, 20, p0, q0, c0, r1, sc, true)
		if o1.PathIndepErr > 1e-11 {
			t.Fatalf("path independence err=%e", o1.PathIndepErr)
		}
		if o1.RoundTripErr > 1e-12 {
			t.Fatalf("round-trip placebo err=%e", o1.RoundTripErr)
		}
		if o1.GibbsGap < -1e-12 || o1.GibbsEqErr > 1e-12 {
			t.Fatalf("Gibbs err: gap=%e eq=%e", o1.GibbsGap, o1.GibbsEqErr)
		}

		// Scale invariance: b=2 vs b=20 with identical CRN stream
		lmsr.InitQuantities(p0, 20.0, q0)
		c0Big := lmsr.Cost(q0, 20.0)
		r2 := rng.SeedFrom3(grid.LockedSeed, 7, 3)
		o2 := trades.SimulatePath(5, 20.0, 1.0, 20, p0, q0, c0Big, r2, sc, false)
		if math.Abs(o1.LossRealized/2.0-o2.LossRealized/20.0) > 1e-12 {
			t.Fatalf("scale invariance mismatch: %e vs %e", o1.LossRealized/2.0, o2.LossRealized/20.0)
		}
	})

	t.Run("CellSelectionByID_WorkerParity_CRN", func(t *testing.T) {
		full := grid.BuildFullSpecs()
		if len(full) != 2304 {
			t.Fatalf("expected 2304 cells, got %d", len(full))
		}
		seen := make(map[string]bool, len(full))
		for _, sp := range full {
			if seen[sp.ID] {
				t.Fatalf("duplicate cell ID: %s", sp.ID)
			}
			seen[sp.ID] = true
		}
		if !seen["N06_B02_P0_A1_T05"] {
			t.Fatalf("expected canonical ID N06_B02_P0_A1_T05 not found")
		}
		mini := grid.BuildMiniSpecs()
		g1 := grid.RunGrid(mini, 40, 1, grid.LockedSeed)
		g4 := grid.RunGrid(mini, 40, 4, grid.LockedSeed)
		if grid.ComputeGridChecksum(g1) != grid.ComputeGridChecksum(g4) {
			t.Fatalf("worker 1 vs 4 parity mismatch")
		}
		// Bit-exact CRN placebo
		sc := trades.NewScratch(12)
		dRes := grid.RunSingleCell(mini[0], 40, grid.LockedSeed, sc)
		if math.Float64bits(dRes.LossMean) != math.Float64bits(g1[0].LossMean) {
			t.Fatalf("CRN bit-exact mismatch")
		}
	})

	t.Run("NaN_Inf_Guard_and_VacuousDetector", func(t *testing.T) {
		if !math.IsNaN(special.Digamma(-1.0)) {
			t.Fatalf("Digamma(-1) must return NaN")
		}
		if !math.IsNaN(special.LogSumExpStable([]float64{1.0, math.NaN()})) {
			t.Fatalf("LogSumExpStable must propagate NaN")
		}
		v1, _ := eval.CheckVacuous(1e-15, 1.0, 0.5)
		v2, _ := eval.CheckVacuous(0.01, 1500.0, 0.5)
		v3, _ := eval.CheckVacuous(0.01, 2.0, 55.0)
		v4, _ := eval.CheckVacuous(0.01, 2.0, 0.5)
		if !v1 || !v2 || !v3 || v4 {
			t.Fatalf("vacuous detector failed: %v %v %v %v", v1, v2, v3, v4)
		}
		if st := eval.EvaluateCriterion(true, false, true); st != "hampa" {
			t.Fatalf("EvaluateCriterion vacuous must return hampa, got %s", st)
		}
	})
}
