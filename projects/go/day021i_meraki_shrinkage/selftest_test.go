package day021i_test

import (
	"math"
	"testing"

	"github.com/Orls967/100QB/go/day021i_meraki_shrinkage/internal/eval"
	"github.com/Orls967/100QB/go/day021i_meraki_shrinkage/internal/grid"
	"github.com/Orls967/100QB/go/day021i_meraki_shrinkage/internal/linalg"
	"github.com/Orls967/100QB/go/day021i_meraki_shrinkage/internal/rng"
	"github.com/Orls967/100QB/go/day021i_meraki_shrinkage/internal/shrink"
)

func TestSelftest(t *testing.T) {
	// 1. PRNG determinism & MulNoFMA (GO-05)
	g1 := rng.NewXoshiro256PP(2026121071)
	g2 := rng.NewXoshiro256PP(2026121071)
	for i := 0; i < 16; i++ {
		if g1.NextUint64() != g2.NextUint64() {
			t.Fatalf("PRNG mismatch at %d", i)
		}
	}
	a := 1.0 + 0x1p-27
	b := 1.0 - 0x1p-27
	if got := rng.MulAddNoFMA(a, b, -1.0); got != 0.0 {
		t.Fatalf("MulAddNoFMA contracted unexpectedly: %g", got)
	}

	// 2. Cholesky & Jacobi accuracy across all 3 structures
	for _, st := range shrink.AllStructures {
		sig, err := shrink.BuildPopulation(st, 20)
		if err != nil {
			t.Fatalf("BuildPopulation %s: %v", st, err)
		}
		L, ok := linalg.Cholesky(sig, 20)
		if !ok {
			t.Fatalf("Cholesky failed on %s", st)
		}
		if e := linalg.MaxCholeskyError(L, sig, 20); e > 1e-12 {
			t.Fatalf("Cholesky error too high on %s: %e", st, e)
		}
		ev, Q := linalg.JacobiEigen(sig, 20)
		if e := linalg.MaxJacobiError(ev, Q, sig, 20); e > 1e-11 {
			t.Fatalf("Jacobi error too high on %s: %e", st, e)
		}
	}

	// 3. Exact isotropic oracle
	sigIso, _ := shrink.BuildPopulation(shrink.StructIsoPlb, 20)
	_, alphaIso, _, deltaIso := shrink.ExactOracle(sigIso, 20, 40)
	if math.Abs(alphaIso) > 1e-12 || math.Abs(deltaIso-1.0) > 1e-12 {
		t.Fatalf("ISO_PLB oracle mismatch: alpha2=%e delta=%v", alphaIso, deltaIso)
	}

	// 4. Vacuousness detector (K12 / QNT-14)
	if ok, _ := eval.CheckVacuous(1e-13, 1e-12, 1.0, 0.2); !ok {
		t.Fatalf("expected vacuous trigger for se < se_floor")
	}
	if ok, _ := eval.CheckVacuous(1e-3, 1e-12, 1.5e3, 0.2); !ok {
		t.Fatalf("expected vacuous trigger for |t_stat| > 1e3")
	}
	if ok, _ := eval.CheckVacuous(1e-3, 1e-12, 1.0, 60.0); !ok {
		t.Fatalf("expected vacuous trigger for |cohen_d| > 50")
	}
	if st := eval.EvaluateCriterion(0.5, 1.0, "le", false, true); st != eval.StatusHampa {
		t.Fatalf("expected hampa, got %s", st)
	}

	// 5. Worker parity 1 vs 4 on small mode
	c1 := grid.SmallConfig()
	c1.Workers = 1
	c1.WriteOutputs = false
	r1, err := grid.RunPipeline(c1)
	if err != nil {
		t.Fatalf("run w=1 failed: %v", err)
	}
	c4 := grid.SmallConfig()
	c4.Workers = 4
	c4.WriteOutputs = false
	r4, err := grid.RunPipeline(c4)
	if err != nil {
		t.Fatalf("run w=4 failed: %v", err)
	}
	if r1.GridChecksumFNV1A != r4.GridChecksumFNV1A {
		t.Fatalf("worker parity mismatch: %s vs %s", r1.GridChecksumFNV1A, r4.GridChecksumFNV1A)
	}
}
