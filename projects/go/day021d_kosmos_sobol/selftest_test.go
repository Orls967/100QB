package day021d_test

import (
	"math"
	"testing"

	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/eval"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/grid"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/normal"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/paths"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/payoffs"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/rng"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/sobol"
)

func TestKosmosSelftest(t *testing.T) {
	t.Run("PRNG_Determinism_And_NoFMA", func(t *testing.T) {
		g1 := rng.NewXoshiro256PP(2026121021)
		g2 := rng.NewXoshiro256PP(2026121021)
		for i := 0; i < 16; i++ {
			v1 := g1.NextUint64()
			v2 := g2.NextUint64()
			if v1 != v2 {
				t.Fatalf("PRNG determinism mismatch at step %d: %d vs %d", i, v1, v2)
			}
		}
		// Verify MulNoFMA / MulAddNoFMA do not contract a*b+c
		a := 1.0 + 0x1p-27
		b := 1.0 - 0x1p-27
		c := -1.0
		// Exact (a*b) rounds to 1.0 in IEEE-754 binary64, so (a*b)+c == 0.0 without FMA,
		// whereas FMA(a, b, c) == -0x1p-54.
		got := rng.MulAddNoFMA(a, b, c)
		if got != 0.0 {
			t.Fatalf("MulAddNoFMA contracted unexpectedly: got %g, want 0", got)
		}
	})

	t.Run("Normal_InvCDF_Accuracy", func(t *testing.T) {
		maxErr := 0.0
		for i := 1; i <= 999; i++ {
			u := float64(i) / 1000.0
			got := normal.InvCDF(u)
			ref := math.Sqrt2 * math.Erfinv(2.0*u-1.0)
			err := math.Abs(got - ref)
			if err > maxErr {
				maxErr = err
			}
		}
		if maxErr > 1e-12 {
			t.Fatalf("InvCDF max error too large: %e > 1e-12", maxErr)
		}
	})

	t.Run("Sobol_Dyadic_1D_And_2D", func(t *testing.T) {
		const maxDim = 128
		tbl := sobol.NewTable(maxDim, 2026121099)
		u := make([]float64, maxDim)
		for k := 1; k <= 8; k++ {
			nPts := 1 << k
			counts := make([][]int, maxDim)
			for j := 0; j < maxDim; j++ {
				counts[j] = make([]int, nPts)
			}
			stream := sobol.NewStream(tbl, maxDim, nil)
			for i := 0; i < nPts; i++ {
				stream.Next(u)
				for j := 0; j < maxDim; j++ {
					bin := int(u[j] * float64(nPts))
					counts[j][bin]++
				}
			}
			for j := 0; j < maxDim; j++ {
				for b := 0; b < nPts; b++ {
					if counts[j][b] != 1 {
						t.Fatalf("Sobol 1D dyadic failure at k=%d dim=%d bin=%d count=%d", k, j, b, counts[j][b])
					}
				}
			}
		}
		for halfK := 1; halfK <= 4; halfK++ {
			side := 1 << halfK
			nPts := side * side
			grid2D := make([]int, nPts)
			stream := sobol.NewStream(tbl, 2, nil)
			for i := 0; i < nPts; i++ {
				stream.Next(u[:2])
				bx := int(u[0] * float64(side))
				by := int(u[1] * float64(side))
				grid2D[bx*side+by]++
			}
			for idx, c := range grid2D {
				if c != 1 {
					t.Fatalf("Sobol 2D equidistribution failure at side=%d cell=%d count=%d", side, idx, c)
				}
			}
		}
	})

	t.Run("Brownian_Path_Covariance_All_Constructions", func(t *testing.T) {
		for _, d := range []int{4, 16, 64, 128} {
			for _, kind := range paths.AllKinds {
				b, err := paths.NewBuilder(d, 1.0, kind)
				if err != nil {
					t.Fatalf("NewBuilder(%d, %s) error: %v", d, kind, err)
				}
				covErr := b.MaxCovarianceError()
				if covErr > 1e-10 {
					t.Fatalf("covariance error too high for d=%d kind=%s: %e > 1e-10", d, kind, covErr)
				}
			}
		}
	})

	t.Run("Payoff_Anchors_GEO_BS_And_PRD", func(t *testing.T) {
		opt := payoffs.DefaultOptionParams()
		geo1 := payoffs.GeoExact(1, opt)
		bs := payoffs.BlackScholesCall(opt)
		if math.Abs(geo1-bs) > 1e-12 {
			t.Fatalf("GeoExact(1) != BlackScholesCall: %v vs %v", geo1, bs)
		}
		v0 := payoffs.PRDExactVar(4, 0.0, 0.05)
		wantV0 := math.Pow(1.05, 4) - 1.0
		if math.Abs(v0-wantV0) > 1e-14 {
			t.Fatalf("PRDExactVar mismatch: %v vs %v", v0, wantV0)
		}
	})

	t.Run("Eval_Status_And_Vacuous_Checks", func(t *testing.T) {
		if st := eval.EvaluateThreshold(0.5, 1.0, "le", false, false); st != eval.StatusTercapai {
			t.Fatalf("expected tercapai, got %s", st)
		}
		if st := eval.EvaluateThreshold(0.5, 1.0, "le", false, true); st != eval.StatusHampa {
			t.Fatalf("expected hampa, got %s", st)
		}
		vac, _ := eval.CheckVacuous(1e-13, 1e-12, 0.5, 0.1)
		if !vac {
			t.Fatalf("expected vacuous trigger for se < se_floor")
		}
	})

	t.Run("Worker_Parity_1_vs_4_And_Negative_Controls", func(t *testing.T) {
		cfg := grid.SmallConfig()
		cfg.WriteOutputs = false

		cfg.Workers = 1
		r1, err := grid.RunPipeline(cfg)
		if err != nil {
			t.Fatalf("RunPipeline w=1 failed: %v", err)
		}
		cfg.Workers = 4
		r4, err := grid.RunPipeline(cfg)
		if err != nil {
			t.Fatalf("RunPipeline w=4 failed: %v", err)
		}
		if r1.GridChecksumFNV1A != r4.GridChecksumFNV1A {
			t.Fatalf("worker parity mismatch: %s vs %s", r1.GridChecksumFNV1A, r4.GridChecksumFNV1A)
		}
		for _, c := range r1.Criteria {
			if c.ID == "C01" || c.ID == "C02" || c.ID == "C03" || c.ID == "C09" || c.ID == "C10" {
				if c.Status != eval.StatusTercapai {
					t.Fatalf("criterion %s failed in small run: %+v", c.ID, c)
				}
			}
		}
	})
}
