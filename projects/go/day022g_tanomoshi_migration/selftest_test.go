package tanomoshi_test

import (
	"math"
	"testing"
	"tanomoshi/internal/cohort"
	"tanomoshi/internal/embed"
	"tanomoshi/internal/eval"
	"tanomoshi/internal/expm"
	"tanomoshi/internal/generator"
	"tanomoshi/internal/grid"
	"tanomoshi/internal/lattice"
	"tanomoshi/internal/linalg"
	"tanomoshi/internal/logm"
	"tanomoshi/internal/repair"
	"tanomoshi/internal/rng"
)

func TestTanomoshiSelftest(t *testing.T) {
	t.Run("PRNG_FixedVectors", func(t *testing.T) {
		var st uint64 = 42
		v1 := rng.SplitMix64(&st)
		v2 := rng.SplitMix64(&st)
		if v1 == 0 || v2 == 0 || v1 == v2 {
			t.Fatalf("unexpected SplitMix64 outputs: %d, %d", v1, v2)
		}
		r1 := rng.New(123456789)
		r2 := rng.New(123456789)
		for i := 0; i < 16; i++ {
			if r1.NextU64() != r2.NextU64() {
				t.Fatalf("xoshiro256++ determinism failed at %d", i)
			}
		}
	})

	t.Run("MulNoFMA", func(t *testing.T) {
		a, b, c := 1.0+1e-8, 1.0-1e-8, -1.0
		got := rng.MulNoFMA(a, b, c)
		if math.Abs(got-(-1e-16)) > 1e-15 {
			t.Fatalf("MulNoFMA unexpected value: %e", got)
		}
	})

	t.Run("InvNormCDF_ZCrit", func(t *testing.T) {
		z := rng.InvNormCDF(1.0 - 0.05/20.0)
		if math.Abs(z-2.807033768343804) > 1e-6 {
			t.Fatalf("z_crit mismatch: got %.10f", z)
		}
	})

	t.Run("Sampler_Binomial_Multinomial", func(t *testing.T) {
		prng := rng.New(99991)
		const trials = 3000
		for _, tc := range []struct {
			n int64
			p float64
		}{{250, 0.02}, {10000, 0.25}} {
			var sum, sum2 float64
			for i := 0; i < trials; i++ {
				x := float64(cohort.Binomial(tc.n, tc.p, prng))
				sum += x
				sum2 += x * x
			}
			mean := sum / trials
			varEmp := (sum2/trials - mean*mean) * trials / (trials - 1)
			mu := float64(tc.n) * tc.p
			sig2 := mu * (1.0 - tc.p)
			zM := math.Abs(mean-mu) / math.Sqrt(sig2/trials)
			zV := math.Abs(varEmp-sig2) / (sig2 * math.Sqrt(2.0/(trials-1)))
			if zM > 3.5 || zV > 3.5 {
				t.Fatalf("binomial(%d, %.3f) zM=%.2f zV=%.2f", tc.n, tc.p, zM, zV)
			}
		}
		counts := make([]int64, 4)
		cohort.MultinomialRow(1000, []float64{0.4, 0.3, 0.2, 0.1}, counts, prng)
		var tot int64
		for _, c := range counts {
			tot += c
		}
		if tot != 1000 {
			t.Fatalf("multinomial row sum=%d != 1000", tot)
		}
	})

	t.Run("Expm_Taylor_vs_Uniformize", func(t *testing.T) {
		expW := expm.NewWork(8)
		q := generator.BuildQ(generator.G2, 6, 3.0)
		hq := make([]float64, 36)
		for i := range hq {
			hq[i] = 2.0 * q[i]
		}
		p1 := expm.ExpmTaylor(hq, 6, expW)
		p2, _ := expm.ExpmUniformize(q, 2.0, 6)
		if d := linalg.MaxAbsDiff(p1, p2, 6); d > 1e-11 {
			t.Fatalf("expm mismatch: %e", d)
		}
	})

	t.Run("Logm_2State_ClosedForm", func(t *testing.T) {
		logW := logm.NewWork(4)
		p := generator.Exact2x2Exp(0.12, 0.09, 1.5)
		l := make([]float64, 4)
		if !logm.LogmDB(l, p, 2, logW) {
			t.Fatal("LogmDB failed on 2-state matrix")
		}
		want := []float64{-0.18, 0.18, 0.135, -0.135}
		if d := linalg.MaxAbsDiff(l, want, 2); d > 1e-12 {
			t.Fatalf("2-state logm diff=%e", d)
		}
	})

	t.Run("Generator_Recovery_K4_K8", func(t *testing.T) {
		expW := expm.NewWork(8)
		embW := embed.NewWork(8)
		for _, k := range []int{4, 8} {
			q := generator.BuildQ(generator.G3, k, 1.0)
			p := expm.ExpmTaylor(q, k, expW)
			res := embed.Evaluate(p, k, embW)
			if !res.Embeddable || linalg.MaxAbsDiff(embW.L, q, k) > 1e-10 {
				t.Fatalf("K=%d recovery failed: emb=%v diff=%e", k, res.Embeddable, linalg.MaxAbsDiff(embW.L, q, k))
			}
		}
		// Ill-conditioned population case G4_K8_h5_d3 (cond ~ 7.85e12)
		q4 := generator.BuildQ(generator.G4, 8, 3.0)
		hq4 := make([]float64, 64)
		for i := range hq4 {
			hq4[i] = 5.0 * q4[i]
		}
		p4 := expm.ExpmTaylor(hq4, 8, expW)
		res4 := embed.Evaluate(p4, 8, embW)
		if !res4.Embeddable || linalg.MaxAbsDiff(embW.L, hq4, 8) > 1e-8 {
			t.Fatalf("G4_K8_h5_d3 recovery failed: emb=%v logExists=%v diff=%e margin=%e", res4.Embeddable, res4.LogExists, linalg.MaxAbsDiff(embW.L, hq4, 8), res4.Margin)
		}
	})

	t.Run("Liouville_Identity", func(t *testing.T) {
		expW := expm.NewWork(8)
		q := generator.BuildQ(generator.G4, 6, 3.0)
		p := expm.ExpmTaylor(q, 6, expW)
		det, ok := linalg.DetLU(p, 6, make([]float64, 36))
		if !ok {
			t.Fatal("DetLU failed")
		}
		tr := 0.0
		for i := 0; i < 6; i++ {
			tr += q[i*6+i]
		}
		if math.Abs(det-math.Exp(tr))/math.Exp(tr) > 1e-11 {
			t.Fatalf("Liouville mismatch: det=%e exp(tr)=%e", det, math.Exp(tr))
		}
	})

	t.Run("LogP2_Identity", func(t *testing.T) {
		expW := expm.NewWork(6)
		logW := logm.NewWork(6)
		q := generator.BuildQ(generator.G2, 6, 1.0)
		p := expm.ExpmTaylor(q, 6, expW)
		p2 := make([]float64, 36)
		linalg.MulInto(p2, p, p, 6)
		l1 := make([]float64, 36)
		l2 := make([]float64, 36)
		if !logm.LogmDB(l1, p, 6, logW) || !logm.LogmDB(l2, p2, 6, logW) {
			t.Fatal("LogmDB failed")
		}
		for i := range l1 {
			if math.Abs(l2[i]-2.0*l1[i]) > 1e-9 {
				t.Fatalf("log(P^2) != 2*log(P) at %d: %e vs %e", i, l2[i], 2*l1[i])
			}
		}
	})

	t.Run("Embeddability_HandExamples", func(t *testing.T) {
		embW := embed.NewWork(4)
		// Embeddable
		p1 := generator.Exact2x2Exp(0.2, 0.1, 1.0)
		if r := embed.Evaluate(p1, 2, embW); !r.Embeddable {
			t.Fatalf("expected embeddable, got cause=%d", r.Cause)
		}
		// det < 0
		p2 := []float64{0.2, 0.8, 0.7, 0.3}
		if r := embed.Evaluate(p2, 2, embW); r.Embeddable || r.Cause != embed.CauseDetNonPos {
			t.Fatalf("expected CauseDetNonPos, got emb=%v cause=%d", r.Embeddable, r.Cause)
		}
		// Off-diagonal negative in 3x3: P with far jump 0 but high 2-step -> negative 1-step log
		p3 := []float64{
			0.7, 0.3, 0.0,
			0.2, 0.6, 0.2,
			0.0, 0.0, 1.0,
		}
		// Square it or craft direct non-embeddable with det > 0
		p3[0], p3[1], p3[2] = 0.50, 0.05, 0.45
		p3[3], p3[4], p3[5] = 0.05, 0.50, 0.45
		// Actually let's test direct 3x3 with negative off-diag: [[0.55, 0.40, 0.05],[0.40, 0.55, 0.05],[0,0,1]] has det=(0.55^2-0.16)>0; wait:
		// Use [[0.6, 0.0, 0.4],[0.3, 0.6, 0.1],[0,0,1]] -> (0,1)=0 while (0,0)>0, wait row 0 has 0 at (0,1) and >0 at (0,2) via row 1? No, check [[0.55, 0.01, 0.44],[0.40, 0.55, 0.05],[0,0,1]]:
		// log has negative entry if direct jump is too small vs 2-step! Let's check [[0.6, 0.4, 0.0],[0.0, 0.6, 0.4],[0.4, 0.0, 0.6]]? No, absorbing row 2.
		// Take [[0.6, 0.4, 0.0],[0.0, 0.6, 0.4],[0.0, 0.0, 1.0]] -> (0,2)=0, 2-step 0->1->2 has prob 0.4*0.4=0.16 > 0, so L_{0,2} < 0!
		pNeg := []float64{
			0.6, 0.4, 0.0,
			0.0, 0.6, 0.4,
			0.0, 0.0, 1.0,
		}
		if r := embed.Evaluate(pNeg, 3, embW); r.Embeddable || r.Cause != embed.CauseOffDiagNeg {
			t.Fatalf("expected CauseOffDiagNeg, got emb=%v cause=%d margin=%e", r.Embeddable, r.Cause, r.Margin)
		}
	})

	t.Run("LargestRemainder_Rounding", func(t *testing.T) {
		probs := []float64{0.333, 0.333, 0.334}
		counts := make([]int64, 3)
		cohort.LargestRemainderRow(100, probs, counts)
		if counts[0]+counts[1]+counts[2] != 100 {
			t.Fatalf("sum != 100: %v", counts)
		}
		for i, p := range probs {
			if math.Abs(float64(counts[i])/100.0-p) > 0.01+1e-15 {
				t.Fatalf("elem err > 1/N at %d", i)
			}
		}
	})

	t.Run("Lattice_3x3", func(t *testing.T) {
		lat := lattice.Evaluate3x3Lattice()
		if lat.Total != 53361 || lat.RealCount+lat.ComplexCount+lat.SingularCount != lat.Total {
			t.Fatalf("lattice partition mismatch: %+v", lat)
		}
		if lat.MaxDetLUError > 1e-12 || lat.DetNonPosEmbedViol != 0 {
			t.Fatalf("lattice invariant failed: detErr=%e viol=%d", lat.MaxDetLUError, lat.DetNonPosEmbedViol)
		}
	})

	t.Run("DiagonalAdjustment_Repair", func(t *testing.T) {
		embW := embed.NewWork(4)
		repW := repair.NewWork(4)
		pNeg := []float64{0.6, 0.4, 0.0, 0.0, 0.6, 0.4, 0.0, 0.0, 1.0}
		res := embed.Evaluate(pNeg, 3, embW)
		if !res.LogExists {
			t.Fatal("expected log to exist for pNeg")
		}
		err := repair.DiagonalAdjustment(embW.L, pNeg, 3, repW)
		if err <= 0 || math.IsNaN(err) {
			t.Fatalf("unexpected repair_err: %e", err)
		}
	})

	t.Run("Grid_ID_Lookup", func(t *testing.T) {
		specs := grid.BuildFullSpecs()
		if len(specs) != 768 {
			t.Fatalf("expected 768 cells, got %d", len(specs))
		}
		seen := make(map[string]bool, 768)
		groups := make(map[string]bool, 96)
		for _, s := range specs {
			seen[s.ID] = true
			groups[s.GroupID] = true
		}
		if len(seen) != 768 || len(groups) != 96 {
			t.Fatalf("unique cells=%d groups=%d", len(seen), len(groups))
		}
		for _, req := range []string{"G1_K6_h1_d3_N25000", "G2_K6_h1_d3_N25000", "G2_K6_h5_d3_N2500", "G2_K6_h1_d3_N2500"} {
			if !seen[req] {
				t.Fatalf("missing required hypothesis cell %s", req)
			}
		}
	})

	t.Run("WorkerParity_1_vs_4_and_CRN", func(t *testing.T) {
		mini := grid.BuildMiniSpecs()
		r1 := grid.RunGrid(mini, 20, 1, eval.LockedSeed)
		r4 := grid.RunGrid(mini, 20, 4, eval.LockedSeed)
		if grid.ComputeGridChecksum(r1) != grid.ComputeGridChecksum(r4) {
			t.Fatal("worker 1 vs 4 parity mismatch")
		}
		r1b := grid.RunGrid(mini, 20, 1, eval.LockedSeed)
		if grid.ComputeGridChecksum(r1) != grid.ComputeGridChecksum(r1b) {
			t.Fatal("CRN bit-exact placebo failed")
		}
	})

	t.Run("NaN_Rejection_and_VacuousDetector", func(t *testing.T) {
		embW := embed.NewWork(4)
		bad := []float64{math.NaN(), 0.5, 0.5, 0.5}
		if r := embed.Evaluate(bad, 2, embW); !r.UnexpectedNaN {
			t.Fatal("expected UnexpectedNaN=true")
		}
		if ok, _ := eval.CheckVacuous(1e-15, 2.0, 0.5); !ok {
			t.Fatal("SE floor probe failed")
		}
		if ok, _ := eval.CheckVacuous(0.01, 1500.0, 0.5); !ok {
			t.Fatal("|t| > 1e3 probe failed")
		}
		if ok, _ := eval.CheckVacuous(0.01, 2.0, 60.0); !ok {
			t.Fatal("|d| > 50 probe failed")
		}
	})
}
