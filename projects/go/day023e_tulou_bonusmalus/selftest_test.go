package tulou_test

import (
	"math"
	"testing"
	"tulou/internal/bms"
	"tulou/internal/eval"
	"tulou/internal/gammafn"
	"tulou/internal/grid"
	"tulou/internal/mixing"
	"tulou/internal/portfolio"
	"tulou/internal/quad"
	"tulou/internal/rng"
	"tulou/internal/stationary"
)

// TestTulouSelftest is the single GO-04 / QNT-08 test entry covering PRNG, FMA,
// BMS transition matrix P, closed-form S=1, Gauss vs power iteration, Simpson quadrature,
// Poisson-Gamma vs Negative Binomial PMF, financial balance, quadratic optimality,
// Loimaranta eta vs Richardson, TV contraction, k=0 placebo, cell ID lookup, worker parity,
// NaN guard, and vacuous detector.
func TestTulouSelftest(t *testing.T) {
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

	t.Run("BMS_HandExample_S1ClosedForm_GaussVsPower_and_TV", func(t *testing.T) {
		bSc := bms.NewScratch(14)
		stSc := stationary.NewScratch(14)
		pi := make([]float64, 15)

		// Hand example S=2, k=1, lambda=0.2
		bms.BuildTransitionMatrix(0.2, 2, 1, bSc)
		errP, badP := bms.CheckRowStochastic(bSc.P, 2)
		if badP || errP > 1e-14 {
			t.Fatalf("P not row-stochastic: err=%.3e bad=%v", errP, badP)
		}
		if math.Abs(bSc.P[0][0]-math.Exp(-0.2)) > 1e-14 {
			t.Fatalf("P[0][0] mismatch: %.12f", bSc.P[0][0])
		}

		// S=1 closed form
		bms.BuildTransitionMatrix(0.35, 1, 1, bSc)
		stationary.SolveGauss(bSc.P, 1, pi, stSc)
		cf := stationary.ClosedFormS1(0.35)
		if math.Abs(pi[1]-cf[1]) > 1e-13 {
			t.Fatalf("S=1 closed form mismatch: %.12f vs %.12f", pi[1], cf[1])
		}

		// Gauss vs power iteration on S=9, k=2, lambda=0.25
		bms.BuildTransitionMatrix(0.25, 9, 2, bSc)
		stationary.SolveGauss(bSc.P, 9, pi, stSc)
		piPow := stationary.SolvePowerIteration(bSc.P, 9, 1e-14, 100000)
		for c := 0; c <= 9; c++ {
			if math.Abs(pi[c]-piPow[c]) > 1e-11 {
				t.Fatalf("Gauss vs power mismatch at c=%d: %.12f vs %.12f", c, pi[c], piPow[c])
			}
		}

		// TV contraction
		mixCur, mixNxt := make([]float64, 15), make([]float64, 15)
		tMix, maxInc := mixing.MixingTime(bSc.P, pi, 9, mixCur, mixNxt)
		if tMix <= 0 || tMix >= 500 || maxInc > 1e-12 {
			t.Fatalf("mixing anomaly: tMix=%d maxInc=%.3e", tMix, maxInc)
		}
	})

	t.Run("Quad_PoissonGamma_NegBin_Balance_Eta_and_NoMalus", func(t *testing.T) {
		rule := quad.BuildGammaSimpsonRule(0.5, 0.15)
		var pois [bms.MaxPoissonFold + 1]float64
		for n := 0; n <= 5; n++ {
			qVal := 0.0
			for j, lam := range rule.Lambdas {
				bms.FillPoissonPMF(lam, &pois)
				qVal += rule.Weights[j] * pois[n]
			}
			nb := gammafn.NegBinPMF(n, 0.5, 0.15)
			if math.Abs(qVal-nb) > 1e-9 {
				t.Fatalf("Poisson-Gamma vs NegBin mismatch at n=%d: %.12f vs %.12f", n, qVal, nb)
			}
		}

		bSc := bms.NewScratch(14)
		stSc := stationary.NewScratch(14)
		pi := make([]float64, 15)
		res, ok := portfolio.Evaluate(rule, 9, 2, bSc, stSc, pi)
		if !ok || res.BalanceErr > 1e-9 || res.ExpSqDiff > 1e-9 {
			t.Fatalf("portfolio balance/optimality failed: ok=%v bal=%.3e expSq=%.3e", ok, res.BalanceErr, res.ExpSqDiff)
		}

		// Loimaranta eta vs Richardson
		e1, ok1 := portfolio.EvalLoimarantaEta(0.20, 9, 2, 1e-4, bSc, stSc, pi)
		e2, ok2 := portfolio.EvalLoimarantaEta(0.20, 9, 2, 0.5e-4, bSc, stSc, pi)
		eRich := (4.0*e2 - e1) / 3.0
		if !ok1 || !ok2 || math.Abs(e1-eRich) > 1e-7 {
			t.Fatalf("eta vs Richardson mismatch: %.10f vs %.10f", e1, eRich)
		}

		// k=0 placebo
		res0, ok0 := portfolio.Evaluate(rule, 9, 0, bSc, stSc, pi)
		if !ok0 || res0.PC[0] < 1.0-1e-9 || res0.R2 > 1e-9 {
			t.Fatalf("k=0 placebo failed: p0=%.10f R2=%.3e", res0.PC[0], res0.R2)
		}
	})

	t.Run("CellIDLookup_and_WorkerParity", func(t *testing.T) {
		specs := grid.BuildFullSpecs()
		if len(specs) != 570 {
			t.Fatalf("expected 570 specs, got %d", len(specs))
		}
		rules := grid.BuildQuadRules()
		mini := grid.BuildMiniSpecs()
		cs1 := grid.ComputeGridChecksum(grid.RunGrid(mini, &rules, 1))
		cs4 := grid.ComputeGridChecksum(grid.RunGrid(mini, &rules, 4))
		if cs1 == "" || cs1 != cs4 {
			t.Fatalf("worker parity mismatch: %s vs %s", cs1, cs4)
		}
	})

	t.Run("NaN_Guard_and_VacuousDetector", func(t *testing.T) {
		stSc := stationary.NewScratch(4)
		pi := make([]float64, 5)
		idP := make([][]float64, 5)
		for i := range idP {
			idP[i] = make([]float64, 5)
			idP[i][i] = 1.0
		}
		if stationary.SolveGauss(idP, 4, pi, stSc) {
			t.Fatalf("expected singular matrix to return false")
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
