package hyangyak_test

import (
	"hyangyak/internal/eval"
	"hyangyak/internal/fixedpoint"
	"hyangyak/internal/grid"
	"hyangyak/internal/merton"
	"hyangyak/internal/newton2d"
	"hyangyak/internal/rng"
	"hyangyak/internal/special"
	"math"
	"testing"
)

func TestHyangyakSelftest(t *testing.T) {
	t.Run("PRNG_and_MulNoFMA", func(t *testing.T) {
		r1 := rng.New(123456789)
		r2 := rng.New(123456789)
		for i := 0; i < 16; i++ {
			if r1.NextU64() != r2.NextU64() {
				t.Fatalf("PRNG determinism failed at %d", i)
			}
		}
		if math.Abs(rng.MulNoFMA(1+1e-8, 1-1e-8, -1)-(-1e-16)) > 1e-15 {
			t.Fatal("MulNoFMA failed")
		}
	})

	t.Run("InvNormCDF_ZCrit", func(t *testing.T) {
		z := rng.InvNormCDF(1.0 - 0.05/20.0)
		if math.Abs(z-2.8070337683438) > 1e-6 {
			t.Fatalf("z_crit mismatch: %.10f", z)
		}
	})

	t.Run("NormCDF_TaylorCF", func(t *testing.T) {
		for i := -80; i <= 80; i++ {
			x := float64(i) * 0.1
			if d := math.Abs(special.NormCDF(x) - special.NormCDFTaylorCF(x)); d > 1e-12 {
				t.Fatalf("N(%.1f) diff=%e", x, d)
			}
		}
	})

	t.Run("Merton_vs_GaussLegendre4000", func(t *testing.T) {
		e, _, nd1, _, _ := merton.Forward(1.0, 0.25, 0.70, 0.03, 1.0)
		eq := special.MertonLognormalQuad4000(1.0, 0.25, 0.70, 0.03, 1.0)
		if math.Abs(e-eq) > 1e-9 {
			t.Fatalf("Merton vs GL4000 diff=%e", math.Abs(e-eq))
		}
		const h = 1e-6
		ep, _, _, _, _ := merton.Forward(1.0+h, 0.25, 0.70, 0.03, 1.0)
		em, _, _, _, _ := merton.Forward(1.0-h, 0.25, 0.70, 0.03, 1.0)
		if math.Abs((ep-em)/(2*h)-nd1)/nd1 > 1e-6 {
			t.Fatal("Delta FD mismatch")
		}
	})

	t.Run("FixedPoint_vs_Newton2D_and_Contraction", func(t *testing.T) {
		e, sigE, _, _, _ := merton.Forward(1.0, 0.25, 0.80, 0.03, 1.0)
		fp := fixedpoint.Solve(e, sigE, 0.80, 0.03, 1.0)
		v2, s2, ok2 := newton2d.Solve2D(e, sigE, 0.80, 0.03, 1.0)
		if !fp.Converged || !ok2 {
			t.Fatalf("solver failed: fp=%v 2d=%v", fp.Converged, ok2)
		}
		if math.Abs(fp.SigV-0.25) > 1e-10 || math.Abs(s2-0.25) > 1e-10 || math.Abs(v2-1.0) > 1e-10 {
			t.Fatalf("recovery mismatch: fp=(%.12f,%.12f) 2d=(%.12f,%.12f)", fp.V, fp.SigV, v2, s2)
		}
		if fp.Iters >= 8 {
			ct := fixedpoint.ContractionRateTheory(fp.SigV, e, sigE, 0.80, 0.03, 1.0)
			if math.Abs(fp.ContractionObs-ct) > 5e-3 {
				t.Fatalf("contraction rate mismatch: obs=%.6f theory=%.6f", fp.ContractionObs, ct)
			}
		}
	})

	t.Run("Limit_D0_NoArb_ScaleInvariance", func(t *testing.T) {
		eLim, sigELim, _, _, _ := merton.Forward(1.0, 0.25, 1e-8, 0.03, 1.0)
		fpLim := fixedpoint.Solve(eLim, sigELim, 1e-8, 0.03, 1.0)
		if math.Abs(fpLim.SigV-sigELim) > 1e-6 || math.Abs(fpLim.V-eLim) > 1e-6 {
			t.Fatalf("D->0 limit mismatch: sigV=%.8f sigE=%.8f", fpLim.SigV, sigELim)
		}
		e, sigE, _, _, _ := merton.Forward(1.0, 0.25, 0.70, 0.03, 1.0)
		if e < math.Max(1.0-0.70*math.Exp(-0.03), 0) || e > 1.0 {
			t.Fatal("no-arbitrage bound violated")
		}
		fp1 := fixedpoint.Solve(e, sigE, 0.70, 0.03, 1.0)
		fpS := fixedpoint.Solve(7.3*e, sigE, 7.3*0.70, 0.03, 1.0)
		if math.Abs(fpS.SigV-fp1.SigV) > 1e-10 || math.Abs(fpS.V-7.3*fp1.V) > 1e-10 {
			t.Fatal("scale invariance violated")
		}
	})

	t.Run("NormalSampler_and_GridIDs", func(t *testing.T) {
		prng := rng.New(777777)
		const n = 5000
		var s1, s2 float64
		for i := 0; i < n; i++ {
			z1, z2 := prng.NormPair()
			s1 += z1 + z2
			s2 += z1*z1 + z2*z2
		}
		tot := float64(2 * n)
		m := s1 / tot
		v := (s2 - s1*s1/tot) / (tot - 1.0)
		if math.Abs(m)/math.Sqrt(1.0/tot) > 3.5 || math.Abs(v-1.0)/math.Sqrt(2.0/(tot-1.0)) > 3.5 {
			t.Fatalf("normal sampler stats out of bounds: mean=%.4f var=%.4f", m, v)
		}
		specs := grid.BuildFullSpecs()
		if len(specs) != 43200 {
			t.Fatalf("expected 43200 sets, got %d", len(specs))
		}
	})

	t.Run("WorkerParity_CRN_NaN_Vacuous", func(t *testing.T) {
		mini := grid.BuildMiniSpecs()
		r1 := grid.RunGrid(mini, 20, 1, grid.LockedSeed, true)
		r4 := grid.RunGrid(mini, 20, 4, grid.LockedSeed, true)
		if grid.ComputeGridChecksum(r1) != grid.ComputeGridChecksum(r4) {
			t.Fatal("worker 1 vs 4 parity mismatch")
		}
		if rng.FormatFloatDet(math.NaN()) != "NaN" {
			t.Fatal("NaN check failed")
		}
		if ok, _ := eval.CheckVacuous(1e-15, 2, 0.5); !ok {
			t.Fatal("SE floor probe failed")
		}
		if ok, _ := eval.CheckVacuous(0.01, 1500, 0.5); !ok {
			t.Fatal("|t|>1e3 probe failed")
		}
		if ok, _ := eval.CheckVacuous(0.01, 2, 60); !ok {
			t.Fatal("|d|>50 probe failed")
		}
	})
}
