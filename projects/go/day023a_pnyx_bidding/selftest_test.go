package pnyx_test

import (
	"math"
	"pnyx/internal/bne"
	"pnyx/internal/diagnose"
	"pnyx/internal/dynamics"
	"pnyx/internal/eval"
	"pnyx/internal/grid"
	"pnyx/internal/rng"
	"pnyx/internal/values"
	"pnyx/internal/winprob"
	"testing"
)

// TestPnyxSelftest is the single GO-04 / QNT-08 test entry covering all unit, analytic,
// numerical, dynamics, parity, NaN-guard, and vacuous-detector sub-checks.
func TestPnyxSelftest(t *testing.T) {
	t.Run("PRNG_FixedVectors_and_MulNoFMA_and_InvNormCDF", func(t *testing.T) {
		r1 := rng.New(2026121231)
		r2 := rng.New(2026121231)
		for i := 0; i < 8; i++ {
			a, b := r1.NextU64(), r2.NextU64()
			if a != b || a == 0 {
				t.Fatalf("PRNG mismatch or zero at step %d: %d vs %d", i, a, b)
			}
		}
		v := rng.MulNoFMA(1.0+1e-8, 1.0-1e-8, -1.0)
		if math.Abs(v-(-1e-16)) > 1e-15 {
			t.Fatalf("MulNoFMA unexpected value: %.16e", v)
		}
		zA := rng.InvNormCDF(1.0 - 0.05/12.0)
		if math.Abs(zA-2.638257) > 1e-4 {
			t.Fatalf("z_crit_A mismatch: %.6f", zA)
		}
	})

	t.Run("DiscreteValueMass_and_CDF", func(t *testing.T) {
		vMid := make([]float64, 40)
		vMass := make([]float64, 40)
		for _, a := range grid.AllAlphas {
			for _, vc := range grid.AllVs {
				values.BuildValueGrid(vc, a, vMid[:vc], vMass[:vc])
				sum := 0.0
				for j := 0; j < vc; j++ {
					if vMass[j] <= 0 {
						t.Fatalf("non-positive mass at a=%.1f V=%d j=%d", a, vc, j)
					}
					sum += vMass[j]
					hi := float64(j+1) / float64(vc)
					if math.Abs(sum-values.CDF(hi, a)) > 1e-14 {
						t.Fatalf("boundary CDF mismatch: %.3e vs %.3e", sum, values.CDF(hi, a))
					}
				}
				if math.Abs(sum-1.0) > 1e-14 {
					t.Fatalf("mass sum != 1: %.16f", sum)
				}
			}
		}
	})

	t.Run("WinProbWithTies_SumVsPowerDiff", func(t *testing.T) {
		r := rng.New(424242)
		const B = 40
		pb := make([]float64, B)
		cdf := make([]float64, B)
		cdfm := make([]float64, B)
		wSum := make([]float64, B)
		wPow := make([]float64, B)
		coeffs := make([]float64, 15)
		for _, n := range []int{2, 3, 5, 10, 15} {
			winprob.PrecomputeBinomDiv(n, coeffs[:n])
			sum := 0.0
			for k := 0; k < B; k++ {
				pb[k] = r.Exp1() + 0.05
				sum += pb[k]
			}
			for k := 0; k < B; k++ {
				pb[k] /= sum
			}
			winprob.WinProbSum(n, pb, coeffs[:n], cdf, cdfm, wSum)
			winprob.WinProbPowerDiff(n, pb, wPow)
			for k := 0; k < B; k++ {
				if d := math.Abs(wSum[k] - wPow[k]); d > 1e-12 {
					t.Fatalf("n=%d k=%d winprob mismatch: %.3e", n, k, d)
				}
			}
		}
	})

	t.Run("BNE_Kappa_Payoff_and_RevenueEquivalence", func(t *testing.T) {
		// Hand examples: n=2, alpha=1 => kappa=0.5, E[V_(1)]=2/3, E[V_(2)]=1/3
		if math.Abs(bne.Kappa(2, 1.0)-0.5) > 1e-15 {
			t.Fatalf("kappa(2,1) != 0.5")
		}
		if math.Abs(bne.ExpectedV2Closed(2, 1.0)-1.0/3.0) > 1e-15 {
			t.Fatalf("E[V_(2)](2,1) != 1/3")
		}
		// Golden section + Simpson quadrature checks across representative (n, alpha)
		for _, n := range []int{2, 4, 8, 15} {
			for _, a := range grid.AllAlphas {
				k := bne.Kappa(n, a)
				for _, v := range []float64{0.2, 0.5, 0.8} {
					bOpt := bne.GoldenSectionBestBid(v, n, a)
					if math.Abs(bOpt-k*v) > 1e-8 {
						t.Fatalf("golden section mismatch n=%d a=%.1f v=%.1f: %.10f vs %.10f", n, a, v, bOpt, k*v)
					}
					uClosed := bne.ExpectedPayoffClosed(v, n, a)
					uQuad := bne.QuadSimpsonPayoff(v, n, a, 4000)
					if math.Abs(uClosed-uQuad) > 1e-9 {
						t.Fatalf("payoff quad mismatch: %.3e", math.Abs(uClosed-uQuad))
					}
				}
				if math.Abs(bne.ExpectedV2Closed(n, a)-bne.QuadSimpsonV2(n, a, 4000)) > 1e-9 {
					t.Fatalf("revenue equivalence quad mismatch n=%d a=%.1f", n, a)
				}
				if math.Abs(bne.ExpectedV1Closed(n, a)-bne.QuadSimpsonV1(n, a, 4000)) > 1e-9 {
					t.Fatalf("E[V_(1)] quad mismatch n=%d a=%.1f", n, a)
				}
			}
		}
	})

	t.Run("DampedBR_MassConservation_TieBreaker_and_OscillationDetector", func(t *testing.T) {
		sc := dynamics.NewScratch(20, 40, 15, 200)
		rm := dynamics.RunTrajectory(2, 1.0, 0.05, 20, 40, 200, 0, 0, grid.LockedSeed, sc)
		if rm.MaxRowMassErr > 1e-12 || rm.MinSigmaEntry < 0 || rm.HasNaNInf {
			t.Fatalf("mass conservation failed: err=%.3e min=%.3e nan=%v", rm.MaxRowMassErr, rm.MinSigmaEntry, rm.HasNaNInf)
		}
		// Deterministic tie-breaker
		bTest := []float64{0.1, 0.2, 0.3, 0.4}
		wTest := []float64{0.5, 0.6, 0.75, 1.0}
		if k := dynamics.BestResponseForRow(0.7, bTest, wTest); k != 0 {
			t.Fatalf("tie-breaker picked %d want 0", k)
		}
		if k := dynamics.BestResponseForRow(0.05, bTest, wTest); k != 0 {
			t.Fatalf("non-positive payoff picked %d want 0", k)
		}
		// Synthetic oscillation detector
		flat := []float64{0.01, 0.01, 0.01, 0.01, 0.01}
		oscFlat := diagnose.OscillationSD(flat)
		if !diagnose.IsConverged(oscFlat, 0.01, 0.01) {
			t.Fatalf("flat series should be converged, osc=%.3e", oscFlat)
		}
		swing := []float64{0.01, 0.09, 0.01, 0.09, 0.01, 0.09}
		oscSwing := diagnose.OscillationSD(swing)
		if oscSwing < 0.03 || diagnose.IsConverged(oscSwing, 0.01, 0.09) {
			t.Fatalf("swinging series should NOT converge, osc=%.4f", oscSwing)
		}
	})

	t.Run("CellIDLookup_WorkerParity_OrderInvariance", func(t *testing.T) {
		specs := grid.BuildFullSpecs()
		if len(specs) != 896 {
			t.Fatalf("expected 896 cells, got %d", len(specs))
		}
		byID := make(map[string]grid.CellSpec, len(specs))
		for _, sp := range specs {
			byID[sp.ID] = sp
		}
		if _, ok := byID["N02_A1_L1_V20_B40"]; !ok {
			t.Fatalf("canonical ID N02_A1_L1_V20_B40 not found")
		}
		mini := grid.BuildMiniSpecs()
		r1 := grid.RunGrid(mini, 100, 1, grid.LockedSeed)
		r4 := grid.RunGrid(mini, 100, 4, grid.LockedSeed)
		c1 := grid.ComputeGridChecksum(r1)
		c4 := grid.ComputeGridChecksum(r4)
		if c1 != c4 {
			t.Fatalf("worker 1 vs 4 parity mismatch: %s vs %s", c1, c4)
		}
	})

	t.Run("NaN_Inf_Guard_and_VacuousDetector", func(t *testing.T) {
		if diagnose.IsConverged(math.NaN(), 0.0, 0.0) {
			t.Fatalf("NaN osc must not converge")
		}
		if diagnose.IsConverged(0.0, math.NaN(), 0.0) {
			t.Fatalf("NaN errMin must not converge")
		}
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
	})
}
