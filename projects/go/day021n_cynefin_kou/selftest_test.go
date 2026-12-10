package cynefin_test

import (
	"cynefin/internal/cos"
	"cynefin/internal/eval"
	"cynefin/internal/grid"
	"cynefin/internal/iv"
	"cynefin/internal/kou"
	"cynefin/internal/mc"
	"cynefin/internal/merton"
	"cynefin/internal/pide"
	"cynefin/internal/rng"
	"cynefin/internal/special"
	"cynefin/internal/transform"
	"math"
	"math/cmplx"
	"os/exec"
	"strings"
	"testing"
)

func TestSelftest(t *testing.T) {
	// 1. PRNG determinism & MulNoFMA
	r1 := rng.NewXoshiro256PP(2026121014)
	r2 := rng.NewXoshiro256PP(2026121014)
	for i := 0; i < 32; i++ {
		if r1.NextU64() != r2.NextU64() {
			t.Fatalf("PRNG mismatch at %d", i)
		}
	}
	if rng.MulAddNoFMA(1.5, 2.0, 0.25) != 3.25 {
		t.Fatalf("MulAddNoFMA failed")
	}

	// 2. Poisson mean & variance (Knuth lam=2.0, PTRS lam=45.0)
	for _, lam := range []float64{2.0, 45.0} {
		rp := rng.NewXoshiro256PP(12345)
		const nP = 20000
		var sum, sum2 float64
		for i := 0; i < nP; i++ {
			v := float64(rp.NextPoisson(lam))
			sum += v
			sum2 += v * v
		}
		mu := sum / nP
		vr := sum2/nP - mu*mu
		if math.Abs(mu-lam) > 0.15 || math.Abs(vr-lam) > 0.35*lam {
			t.Fatalf("Poisson(%.1f) failed: mu=%.3f var=%.3f", lam, mu, vr)
		}
	}

	// 3. Characteristic function phi(0)=1, martingale psi(-i)=r-q, Put-Call parity
	kp := kou.NewParams(100, 100, 0.05, 0.01, 0.16, 4.0, 0.20, 6.0, 4.0, 0.25)
	if cmplx.Abs(kp.CharFunc(0)-1.0) > 1e-12 {
		t.Fatalf("phi(0) != 1")
	}
	if cmplx.Abs(kp.CharExponent(-1i)-complex(0.04, 0)) > 1e-12 {
		t.Fatalf("martingale condition failed")
	}
	discDiff := kp.S0*math.Exp(-kp.Q*kp.T) - kp.K*math.Exp(-kp.R*kp.T)
	if math.Abs((cos.PriceKou(kp, 512, 12.0, "call")-cos.PriceKou(kp, 512, 12.0, "put"))-discDiff) > 1e-10 {
		t.Fatalf("COS put-call parity failed")
	}

	// 4. Verify Laplace-Stehfest on lambda=0 BS; switch to Gil-Pelaez if > 1e-8
	kpBS := kou.NewParams(100, 100, 0.05, 0.01, 0.16, 0.0, 0.20, 6.0, 4.0, 0.25)
	bsRef := special.BSCall(100, 100, 0.05, 0.01, 0.16, 0.25)
	lapBS := transform.LaplaceStehfestCall(kpBS, 14)
	if math.Abs(lapBS-bsRef) > 1e-8 {
		t.Logf("Laplace-Stehfest lambda=0 err=%.3e > 1e-8; activating Gil-Pelaez fallback", math.Abs(lapBS-bsRef))
		transform.RouteUsed = "gil_pelaez"
	}
	if math.Abs(transform.PriceKouCall(kpBS)-bsRef) > 1e-8 {
		t.Fatalf("Transform lambda=0 != BS: %.10f vs %.10f", transform.PriceKouCall(kpBS), bsRef)
	}

	// 5. Merton series vs COS & Kou COS vs Transform & PIDE
	mp := merton.FromKouMoments(kp)
	serM, _ := mp.SeriesPrice(true)
	if math.Abs(cos.PriceMerton(mp, 512, 12.0, "call")-serM) > 1e-8 {
		t.Fatalf("Merton COS vs Series failed")
	}
	cosK := cos.PriceKou(kp, 512, 12.0, "call")
	trK := transform.PriceKouCall(kp)
	if math.Abs(cosK-trK) > 1e-6 {
		t.Fatalf("Kou COS vs Transform failed: %.8f vs %.8f", cosK, trK)
	}
	pide0 := pide.PriceKouPIDE(100, 100, 0.05, 0.01, 0.16, 0.0, 0.20, 6.0, 4.0, 0.25, true, 801, 160)
	if math.Abs(bsRef-pide0) > 5e-3 {
		t.Fatalf("BS vs PIDE(lambda=0) failed: %.6f vs %.6f", bsRef, pide0)
	}
	pideK := pide.PriceKouPIDE(100, 100, 0.05, 0.01, 0.16, 4.0, 0.20, 6.0, 4.0, 0.25, true, 801, 160)
	if math.Abs(cosK-pideK) > 5e-3 {
		t.Fatalf("Kou COS vs PIDE failed: %.6f vs %.6f", cosK, pideK)
	}

	// 6. Analytic moments & IV solver & z_crit
	_, c2K, _, c4K, _, _ := kp.Cumulants()
	_, c2M, _, _, _, _ := mp.Cumulants()
	if math.Abs(c2K-c2M) > 1e-12 || c4K <= 0 {
		t.Fatalf("Moment matching failed")
	}
	if math.Abs(iv.ImpliedVol(100, 100, 0.05, 0.01, 0.25, bsRef, true)-0.16) > 1e-10 {
		t.Fatalf("IV roundtrip failed")
	}
	zCrit := special.InvNormCDF(1.0 - 0.05/24.0)
	if math.Abs(zCrit-2.8653) > 1e-3 {
		t.Fatalf("zCrit mismatch: %.6f", zCrit)
	}

	// 7. CRN bit-by-bit placebo & vacuous (hampa) detector
	crn := mc.SimulateCRNRep(100, 75, 0.05, 0.01, 0.16, 4.0, 0.20, 6.0, 4.0, 0.25, false, 64, 999, true)
	if crn.KouOpt-crn.MertonOpt != 0.0 {
		t.Fatalf("CRN placebo non-zero")
	}
	var flags []eval.VacuousFlag
	if eval.EvaluateCriterion(true, false, true, 1e-13, eval.SeFloor, 5, 1, "T1", &flags) != "hampa" ||
		eval.EvaluateCriterion(true, false, true, 1e-3, eval.SeFloor, 1500, 1, "T2", &flags) != "hampa" ||
		eval.EvaluateCriterion(true, false, true, 1e-3, eval.SeFloor, 5, 60, "T3", &flags) != "hampa" ||
		len(flags) != 3 {
		t.Fatalf("Hampa detector failed")
	}

	// 8. Package independence check (pide & mc must not import cos or transform)
	for _, pkg := range []string{"cynefin/internal/pide", "cynefin/internal/mc"} {
		out, err := exec.Command("go", "list", "-f", "{{.Imports}}", pkg).Output()
		if err == nil {
			s := string(out)
			if strings.Contains(s, "internal/cos") || strings.Contains(s, "internal/transform") {
				t.Fatalf("Package %s violated independence rule: %s", pkg, s)
			}
		}
	}

	// 9. Worker 1 vs 4 parity on small grid
	ck1 := grid.ComputeChecksum(grid.RunGrid(grid.Config{SmallMode: true, Workers: 1, Seed: 2026121014, R: 16, MCPairs: 32}))
	ck4 := grid.ComputeChecksum(grid.RunGrid(grid.Config{SmallMode: true, Workers: 4, Seed: 2026121014, R: 16, MCPairs: 32}))
	if ck1 != ck4 {
		t.Fatalf("Worker parity mismatch: %x != %x", ck1, ck4)
	}
}
