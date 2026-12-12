package koinonia_test

import (
	"koinonia/internal/binom"
	"koinonia/internal/eval"
	"koinonia/internal/grid"
	"koinonia/internal/paths"
	"koinonia/internal/profit"
	"koinonia/internal/quote"
	"koinonia/internal/rng"
	"math"
	"testing"
)

// TestKoinoniaSelftest is the single GO-04 / QNT-08 test entry covering PRNG, FMA,
// Glosten-Milgrom quotes, symmetry, martingale, binomial vs 2^t enumeration, trader profit
// identity, mu=0 placebo, mirror symmetry, worker parity, NaN guard, and vacuous detector.
func TestKoinoniaSelftest(t *testing.T) {
	t.Run("PRNG_FixedVectors_and_MulNoFMA_and_InvNormCDF", func(t *testing.T) {
		r1 := rng.New(2026121228)
		r2 := rng.New(2026121228)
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

	t.Run("Quotes_HandExample_Symmetry_and_JointEnum", func(t *testing.T) {
		// Hand example: mu=0.5, q=0.5, p0=0.5 => ask=0.75, bid=0.25, spread=0.5
		par := quote.NewParams(0.5, 0.5, 0.5)
		ask, bid, spr := quote.Quotes(par, par.P0)
		if math.Abs(ask-0.75) > 1e-15 || math.Abs(bid-0.25) > 1e-15 || math.Abs(spr-0.5) > 1e-15 {
			t.Fatalf("hand quote mismatch: ask=%.6f bid=%.6f spr=%.6f", ask, bid, spr)
		}
		if ask < par.P0 || par.P0 < bid {
			t.Fatalf("ask >= p >= bid violated")
		}
		// Compare against joint table enumeration
		a2, b2, s2 := quote.QuotesJointEnum(par, 0.37)
		a1, b1, s1 := quote.Quotes(par, 0.37)
		if math.Abs(a1-a2) > 1e-12 || math.Abs(b1-b2) > 1e-12 || math.Abs(s1-s2) > 1e-12 {
			t.Fatalf("joint enum mismatch")
		}
	})

	t.Run("Martingale_BinomialVs2T_ProfitIdentity_Mu0_Mirror", func(t *testing.T) {
		par := quote.NewParams(0.3, 0.4, 0.7)
		lt := binom.NewLogFactTable(paths.MaxTrades)
		sc := paths.NewScratch()
		tr1 := paths.EvaluateExactTrajectory(par, 1, lt, sc)
		tr0 := paths.EvaluateExactTrajectory(par, 0, lt, sc)
		for step := 0; step <= 20; step++ {
			ep := par.P0*tr1.AllPostMeans[step] + (1.0-par.P0)*tr0.AllPostMeans[step]
			if math.Abs(ep-par.P0) > 1e-12 {
				t.Fatalf("martingale failed at t=%d: %.12f vs %.12f", step, ep, par.P0)
			}
		}
		// Binomial vs 2^t enumeration at t=10
		w := make([]float64, 11)
		lt.FillWeights(10, par.BH, w)
		eBin := 0.0
		for nb := 0; nb <= 10; nb++ {
			eBin += w[nb] * quote.Posterior(par, nb, 10-nb)
		}
		eEnum := 0.0
		for mask := 0; mask < (1 << 10); mask++ {
			nb := 0
			for bit := 0; bit < 10; bit++ {
				if (mask>>bit)&1 == 1 {
					nb++
				}
			}
			eEnum += math.Pow(par.BH, float64(nb)) * math.Pow(1.0-par.BH, float64(10-nb)) * quote.Posterior(par, nb, 10-nb)
		}
		if math.Abs(eBin-eEnum) > 1e-12 {
			t.Fatalf("binom vs 2^t mismatch: %.12e", math.Abs(eBin-eEnum))
		}
		// Profit identity & zero MM profit
		br := profit.SingleTradeBreakdown(par, par.P0)
		if br.IdentityDiff > 1e-12 || math.Abs(br.MarketMakerProfit) > 1e-12 {
			t.Fatalf("profit identity failed: diff=%.2e mm=%.2e", br.IdentityDiff, br.MarketMakerProfit)
		}
		// mu=0 placebo
		par0 := quote.NewParams(0.0, 0.3, 0.7)
		trMu0 := paths.EvaluateExactTrajectory(par0, 1, lt, sc)
		if trMu0.Spread0 != 0 || trMu0.Spread300 != 0 || trMu0.TLearn != 301 {
			t.Fatalf("mu=0 placebo failed: spr0=%.2e spr300=%.2e t_learn=%d", trMu0.Spread0, trMu0.Spread300, trMu0.TLearn)
		}
		// Mirror pair
		parMir := quote.NewParams(0.3, 0.6, 0.3)
		trMir := paths.EvaluateExactTrajectory(parMir, 0, lt, sc)
		if math.Abs(tr1.Spread300-trMir.Spread300) > 1e-10 {
			t.Fatalf("mirror symmetry failed: %.12e", math.Abs(tr1.Spread300-trMir.Spread300))
		}
	})

	t.Run("CellIDLookup_and_WorkerParity", func(t *testing.T) {
		specs := grid.BuildFullSpecs()
		if len(specs) != 858 {
			t.Fatalf("expected 858 cells, got %d", len(specs))
		}
		byID := make(map[string]bool, len(specs))
		for _, s := range specs {
			byID[s.ID] = true
		}
		if !byID["GM_M07_P05_Q1_V1"] {
			t.Fatalf("canonical ID missing")
		}
		mini := grid.BuildMiniSpecs()
		cs1 := grid.ComputeGridChecksum(grid.RunGrid(mini, 1))
		cs4 := grid.ComputeGridChecksum(grid.RunGrid(mini, 4))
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
		if !math.IsNaN(rng.InvNormCDF(1.0)) {
			t.Fatalf("InvNormCDF(1.0) must return NaN")
		}
	})
}
