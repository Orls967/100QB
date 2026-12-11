package piaohao_test

import (
	"math"
	"piaohao/internal/bank"
	"piaohao/internal/branches"
	"piaohao/internal/equilibrium"
	"piaohao/internal/eval"
	"piaohao/internal/grid"
	"piaohao/internal/mixed"
	"piaohao/internal/regime"
	"piaohao/internal/rng"
	"piaohao/internal/sunspot"
	"testing"
)

func TestPiaohaoSelftest(t *testing.T) {
	t.Run("PRNG_and_MulNoFMA", func(t *testing.T) {
		r1 := rng.New(123456789)
		r2 := rng.New(123456789)
		for i := 0; i < 16; i++ {
			if r1.NextU64() != r2.NextU64() {
				t.Fatalf("PRNG mismatch at %d", i)
			}
		}
		if math.Abs(rng.MulNoFMA(1+1e-8, 1-1e-8, -1)-(-1e-16)) > 1e-15 {
			t.Fatal("MulNoFMA failed")
		}
	})

	t.Run("Capacity_and_Payoffs_AllBranches", func(t *testing.T) {
		cases := []struct {
			c      bank.Contract
			wantW  int
			wantRg branches.BranchID
		}{
			{bank.Contract{N: 10, C1: 1.5, R: 2.0, L: 0.1}, 0, branches.RG_NOCAP},
			{bank.Contract{N: 10, C1: 1.2, R: 2.0, L: 0.6}, 5, branches.RG_PARTIAL},
			{bank.Contract{N: 10, C1: 1.0, R: 2.0, L: 1.0}, 10, branches.RG_FULL},
		}
		for _, tc := range cases {
			w := bank.CapacityW(tc.c)
			wi := bank.CapacityWInteger(tc.c)
			if w != tc.wantW || w != wi || regime.ClassifyRegime(w, tc.c.N) != tc.wantRg {
				t.Fatalf("capacity/regime mismatch: got w=%d wi=%d", w, wi)
			}
		}
		c := bank.Contract{N: 10, C1: 1.2, R: 2.0, L: 0.6}
		_, bRF := bank.RunPayoff(c, 3, 5)
		_, bRP := bank.RunPayoff(c, 8, 5)
		_, bWP := bank.WaitPayoff(c, 3, 5)
		_, bWZ := bank.WaitPayoff(c, 8, 5)
		_, bWU := bank.WaitPayoff(c, 10, 5)
		if bRF != branches.PAY_RUN_FULL || bRP != branches.PAY_RUN_PRORATA ||
			bWP != branches.PAY_WAIT_POS || bWZ != branches.PAY_WAIT_ZERO || bWU != branches.PAY_WAIT_UNDEFINED {
			t.Fatal("payoff branch mismatch")
		}
	})

	t.Run("Equilibrium_HandExamples_and_2N_Enum", func(t *testing.T) {
		tr := branches.NewTracker()
		// Unique no-run (liquid full)
		o1 := equilibrium.ClassifyConfig(bank.Contract{N: 6, C1: 1.0, R: 2.0, L: 1.0}, 6, 0, "C1", 0, &tr)
		if o1.EqClass != branches.EQ_UNIQ_NORUN {
			t.Fatalf("expected EQ_UNIQ_NORUN, got %v", o1.EqClass)
		}
		// Multiple equilibria
		o2 := equilibrium.ClassifyConfig(bank.Contract{N: 6, C1: 1.2, R: 2.0, L: 0.6}, 3, 0, "C2", 1, &tr)
		if o2.EqClass != branches.EQ_MULTI {
			t.Fatalf("expected EQ_MULTI, got %v", o2.EqClass)
		}
		// No-cap (W=0, ne=1 -> EQ_NONE_STRICT_W0 & MX_INDIFFERENT)
		o3 := equilibrium.ClassifyConfig(bank.Contract{N: 6, C1: 1.5, R: 2.0, L: 0.1}, 0, 1, "C3", 2, &tr)
		if o3.EqClass != branches.EQ_NONE_STRICT {
			t.Fatalf("expected EQ_NONE_STRICT, got %v", o3.EqClass)
		}
		// Mini grid 2^n enumeration parity
		mini := grid.BuildMiniSpecs()
		for _, s := range mini {
			if s.C.N <= 8 {
				w := bank.CapacityW(s.C)
				for ne := 0; ne < s.C.N; ne++ {
					out := equilibrium.ClassifyConfig(s.C, w, ne, s.ID, 0, &tr)
					es, _, _, _ := equilibrium.EnumerateProfiles2N(s.C, w, ne)
					if len(es) != len(out.StrictCounts) {
						t.Fatalf("enum mismatch on %s ne=%d", s.ID, ne)
					}
				}
			}
		}
	})

	t.Run("Mixed_and_Sunspot_AllBranches", func(t *testing.T) {
		tr := branches.NewTracker()
		db, bb := make([]float64, 25), make([]float64, 25)
		// MX_ONE
		m1 := mixed.SolveMixed(bank.Contract{N: 6, C1: 1.2, R: 2.0, L: 0.6}, 3, 0, "M1", 0, &tr, db, bb)
		if m1.Branch != branches.MX_ONE || m1.MaxResid > 1e-9 {
			t.Fatalf("expected MX_ONE, got %v resid=%e", m1.Branch, m1.MaxResid)
		}
		// MX_INDIFFERENT (W=0, ne=1)
		m2 := mixed.SolveMixed(bank.Contract{N: 6, C1: 1.5, R: 2.0, L: 0.1}, 0, 1, "M2", 1, &tr, db, bb)
		if m2.Branch != branches.MX_INDIFFERENT {
			t.Fatalf("expected MX_INDIFFERENT, got %v", m2.Branch)
		}
		// MX_SKIP_NO_PATIENT (np = 0)
		m3 := mixed.SolveMixed(bank.Contract{N: 6, C1: 1.2, R: 2.0, L: 0.6}, 3, 6, "M3", 2, &tr, db, bb)
		if m3.Branch != branches.MX_SKIP_NO_PATIENT {
			t.Fatalf("expected MX_SKIP_NO_PATIENT, got %v", m3.Branch)
		}
		// Sunspot branches
		cLiq := bank.Contract{N: 6, C1: 1.0, R: 2.0, L: 1.0}
		cfgsLiq := make([]equilibrium.ConfigOutcome, 6)
		for ne := 0; ne < 6; ne++ {
			cfgsLiq[ne] = equilibrium.ClassifyConfig(cLiq, 6, ne, "SL", ne, &tr)
		}
		sNA := sunspot.Evaluate(cLiq, 6, 0.1, cfgsLiq, "SL", 0, &tr, bb)
		if sNA.Branch != branches.S_NA {
			t.Fatalf("expected S_NA, got %v", sNA.Branch)
		}
		cTh := bank.Contract{N: 10, C1: 1.2, R: 1.5, L: 0.5}
		wTh := bank.CapacityW(cTh)
		cfgsTh := make([]equilibrium.ConfigOutcome, 10)
		for ne := 0; ne < 10; ne++ {
			cfgsTh[ne] = equilibrium.ClassifyConfig(cTh, wTh, ne, "ST", ne, &tr)
		}
		sTh := sunspot.Evaluate(cTh, wTh, 0.1, cfgsTh, "ST", 1, &tr, bb)
		if sTh.Branch != branches.S_THRESH || sTh.IdentErr > 1e-12 {
			t.Fatalf("expected S_THRESH, got %v err=%e", sTh.Branch, sTh.IdentErr)
		}
	})

	t.Run("GridIDs_Parity_CRN_NaN_Vacuous", func(t *testing.T) {
		specs := grid.BuildFullSpecs()
		if len(specs) != 9801 {
			t.Fatalf("expected 9801 cells, got %d", len(specs))
		}
		mini := grid.BuildMiniSpecs()
		r1, b1 := grid.RunGrid(mini, 1, 0)
		r4, _ := grid.RunGrid(mini, 4, grid.LockedSeed)
		if grid.ComputeGridChecksum(r1) != grid.ComputeGridChecksum(r4) {
			t.Fatal("worker parity / CRN shuffle mismatch")
		}
		if len(b1) != int(branches.NumBranches) {
			t.Fatalf("expected %d branches in tracker, got %d", branches.NumBranches, len(b1))
		}
		if rng.FormatFloatDet(math.NaN()) != "NaN" {
			t.Fatal("NaN format failed")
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
