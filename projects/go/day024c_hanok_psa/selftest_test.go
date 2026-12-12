package hanok_test

import (
	"day024c_hanok_psa/internal/annuity"
	"day024c_hanok_psa/internal/convergence"
	"day024c_hanok_psa/internal/curve"
	"day024c_hanok_psa/internal/eval"
	"day024c_hanok_psa/internal/grid"
	"day024c_hanok_psa/internal/hullwhite"
	"day024c_hanok_psa/internal/mbs"
	"day024c_hanok_psa/internal/prepay"
	"day024c_hanok_psa/internal/psa"
	"day024c_hanok_psa/internal/risk"
	"day024c_hanok_psa/internal/rng"
	"day024c_hanok_psa/internal/spread"
	"day024c_hanok_psa/internal/treehash"
	"math"
	"testing"
)

// TestHanokSelftest is the single required test function (GO-04, UMM-01, QNT-08) covering all Hanok invariants.
func TestHanokSelftest(t *testing.T) {
	// 1. PRNG fixed vectors (SplitMix64 -> xoshiro256++) and InvNormCDF check.
	sm0, sm1, xo0, xo1 := eval.FixedPRNGVectors()
	sm := rng.NewSplitMix64(grid.Seed)
	if sm.Next() != sm0 || sm.Next() != sm1 {
		t.Fatalf("SplitMix64 fixed vector mismatch")
	}
	xo := rng.NewXoshiro256PP(grid.Seed)
	if xo.Next() != xo0 || xo.Next() != xo1 {
		t.Fatalf("xoshiro256++ fixed vector mismatch")
	}
	zCrit := eval.ZCritA()
	pBack := 0.5 * math.Erfc(-zCrit/math.Sqrt2)
	if math.Abs(pBack-0.9999) > 1e-13 {
		t.Fatalf("InvNormCDF round-trip failed: z=%.12f p=%.15f", zCrit, pBack)
	}

	// 2. Controlled FMA (MulNoFMA //go:noinline).
	if v := rng.MulNoFMA(1e16, 1.0, -1e16); v != 0.0 {
		t.Fatalf("MulNoFMA failed cancellation test: got %g", v)
	}
	// On arm64 FMA, (1+2^-27)*(1-2^-27) - 1 = -2^-54; without FMA, product rounds to 1.0 so result == 0.0.
	aFMA := 1.0 + math.Ldexp(1.0, -27)
	bFMA := 1.0 - math.Ldexp(1.0, -27)
	if v := rng.MulNoFMA(aFMA, bFMA, -1.0); v != 0.0 {
		t.Fatalf("MulNoFMA contracted FMA unexpectedly: got %.17g", v)
	}

	// 3. PSA cash-flow hand-worked example (n = 3, c = 12%, s = 0%, PSA = 0 -> r = 1%/mo).
	{
		r := 0.01
		f3 := annuity.Factor(0.12, 3)
		pay := r / (1.0 - math.Pow(1.0+r, -3))
		if math.Abs(f3-pay) > 1e-15 {
			t.Fatalf("hand annuity factor n=3 mismatch: got %.16f want %.16f", f3, pay)
		}
		b := 1.0
		prinTot := 0.0
		for i := 1; i <= 3; i++ {
			fi := annuity.Factor(0.12, 4-i)
			p := b * fi
			sched := p - b*r
			prinTot += sched
			b -= sched
		}
		if math.Abs(prinTot-1.0) > 1e-15 || math.Abs(b) > 1e-15 {
			t.Fatalf("hand n=3 conservation failed: prin=%.16f bal=%.16e", prinTot, b)
		}
	}

	// Build Layer A lookup tables once for checks 4..9.
	tbl := psa.NewTables(grid.CBPGrid, grid.YBPGrid, grid.PSAGrid)
	ws := psa.NewWorkspace()

	// 4. Closed-form annuity (A1), 5. Par identity (A2), 6. Principal conservation (A3), 7. Yield round-trip (A4).
	for _, ci := range []int{0, 12, 24, 39} {
		for _, yi := range []int{0, 16, 32, 44} {
			for _, term := range grid.TermGrid {
				for _, age := range []int{0, 36, 120} {
					mAnn := psa.EvalCell(tbl, ci, term, yi, age, 0, 0, ws)
					n := term - age
					pay := tbl.Annuity.Factors[ci][n]
					pvClosed := annuity.AnnuityPVClosed(pay, float64(grid.YBPGrid[yi])*1e-4, n)
					if math.Abs(mAnn.Price-pvClosed) > 1e-12 {
						t.Fatalf("annuity closed-form mismatch: err=%.3e", math.Abs(mAnn.Price-pvClosed))
					}
					if math.Abs(mAnn.PrincipalSum-1.0) > 1e-12 || mAnn.MinBalance < -1e-15 {
						t.Fatalf("principal conservation failed: sum=%.15f minB=%.3e", mAnn.PrincipalSum, mAnn.MinBalance)
					}
					yTrue := float64(grid.YBPGrid[yi]) * 1e-4
					if !mAnn.NewtonOK || math.Abs(mAnn.YieldRT-yTrue) > 1e-10 {
						t.Fatalf("yield round-trip failed: ok=%v err=%.3e", mAnn.NewtonOK, math.Abs(mAnn.YieldRT-yTrue))
					}
				}
			}
		}
		// Par check across PSA speeds and servicing fees.
		for _, sbp := range grid.SBPGrid {
			netBP := grid.CBPGrid[ci] - sbp
			yi := (netBP - 200) / 25
			for _, pi := range []int{0, 10, 25, 44} {
				mPar := psa.EvalCell(tbl, ci, 360, yi, 24, sbp, pi, ws)
				if math.Abs(mPar.Price-1.0) > 1e-12 {
					t.Fatalf("par identity failed: c=%d s=%d psa=%d err=%.3e", grid.CBPGrid[ci], sbp, grid.PSAGrid[pi], math.Abs(mPar.Price-1.0))
				}
				if mPar.ModDur <= 0 || mPar.EffConv <= 0 {
					t.Fatalf("deterministic dur/conv not positive: dur=%g conv=%g", mPar.ModDur, mPar.EffConv)
				}
			}
		}
	}

	// 8. SMM lookup table vs direct formula.
	for pi, sp := range grid.PSAGrid {
		for _, mAge := range []int{1, 15, 30, 60, 360} {
			_, smmDir := psa.SMMDirect(sp, mAge)
			if math.Abs(tbl.SMM[pi][mAge]-smmDir) > 1e-15 {
				t.Fatalf("SMM table mismatch at psa=%d age=%d", sp, mAge)
			}
		}
	}

	// 9. Zero heap allocations in Layer A cell loop via testing.AllocsPerRun.
	allocs := testing.AllocsPerRun(50, func() {
		_ = psa.EvalCell(tbl, 12, 360, 16, 12, 50, 8, ws)
	})
	if allocs != 0 {
		t.Fatalf("Layer A EvalCell allocated %.1f times per run (want 0)", allocs)
	}

	// 10. Nelson–Siegel forward f(0, t) vs numerical derivative -d ln P(0, t)/dt.
	const hFD = 1e-6
	for _, L := range []float64{-0.02, 0.0, 0.02} {
		for _, tm := range []float64{0.25, 1.0, 5.0, 15.0, 30.0} {
			fExact := curve.ForwardRate(tm, L)
			fNum := (curve.NegLogP0(tm+hFD, L) - curve.NegLogP0(tm-hFD, L)) / (2.0 * hFD)
			if math.Abs(fExact-fNum) > 1e-9 {
				t.Fatalf("NS forward derivative mismatch at t=%.2f L=%.3f: err=%.3e", tm, L, math.Abs(fExact-fNum))
			}
		}
	}

	// 11. Exact Hull–White 1-step moments (small sample N = 20,000).
	{
		sp := hullwhite.NewStepParams(0.03, 0.015, hullwhite.DT)
		r := rng.NewXoshiro256PP(grid.Seed ^ 0x5E1F0001)
		const nM = 20000
		sx, si, sxx, sii, sxi := 0.0, 0.0, 0.0, 0.0, 0.0
		for k := 0; k < nM; k++ {
			z1, z2 := r.NormPair()
			xn, in := sp.Step(0.0, 0.0, z1, z2)
			sx += xn
			si += in
			sxx += xn * xn
			sii += in * in
			sxi += xn * in
		}
		nf := float64(nM)
		mx, mi := sx/nf, si/nf
		vx := (sxx - nf*mx*mx) / float64(nM-1)
		vi := (sii - nf*mi*mi) / float64(nM-1)
		cov := (sxi - nf*mx*mi) / float64(nM-1)
		zx := math.Abs(vx-sp.VarX) / (sp.VarX * math.Sqrt(2.0/float64(nM-1)))
		zi := math.Abs(vi-sp.VarDI) / (sp.VarDI * math.Sqrt(2.0/float64(nM-1)))
		zc := math.Abs(cov-sp.CovXDI) / math.Sqrt((sp.VarX*sp.VarDI+sp.CovXDI*sp.CovXDI)/float64(nM-1))
		if zx > 4.0 || zi > 4.0 || zc > 4.0 {
			t.Fatalf("HW small-sample moments z-score too large: zx=%.2f zi=%.2f zc=%.2f", zx, zi, zc)
		}
	}

	// 12. Affine bond price P(0, T; x=0) == P(0, T) within 1e-14.
	for _, T := range []float64{1.0, 5.0, 10.0, 20.0, 30.0} {
		p0 := curve.DiscountP0(T, 0.0)
		pAff := hullwhite.BondPriceAt(0.0, T, 0.0, 0.10, 0.010, 0.0)
		if math.Abs(pAff-p0) > 1e-14 {
			t.Fatalf("affine P(0, %.0f) mismatch: err=%.3e", T, math.Abs(pAff-p0))
		}
	}

	// 13. Discount factor martingale on small sample (2,000 paths, T = 10y).
	{
		sp := hullwhite.NewStepParams(0.10, 0.010, hullwhite.DT)
		T := 10.0
		p0 := curve.DiscountP0(T, 0.0)
		intPhi := curve.NegLogP0(T, 0.0) + 0.5*hullwhite.V(0.0, T, 0.10, 0.010)
		r := rng.NewXoshiro256PP(grid.Seed ^ 0x5E1F0002)
		const nP = 2000
		sum, sq := 0.0, 0.0
		for p := 0; p < nP; p++ {
			x, integ := 0.0, 0.0
			for mo := 0; mo < 120; mo++ {
				z1, z2 := r.NormPair()
				x, integ = sp.Step(x, integ, z1, z2)
			}
			d := math.Exp(-intPhi - integ)
			sum += d
			sq += d * d
		}
		mean := sum / nP
		se := math.Sqrt(((sq - nP*mean*mean) / float64(nP-1)) / nP)
		if z := math.Abs(mean-p0) / se; z > 4.0 {
			t.Fatalf("martingale small-sample z=%.2f > 4.0", z)
		}
	}

	// 14. 10-year par swap rate on flat curve equals flat annual-compounded rate.
	{
		yFlat := 0.0525
		var pk [10]float64
		for k := 1; k <= 10; k++ {
			pk[k-1] = math.Pow(1.0+yFlat, -float64(k))
		}
		par10 := curve.ParSwap10Y(pk)
		if math.Abs(par10-yFlat) > 1e-14 {
			t.Fatalf("flat-curve 10y par swap mismatch: got %.16f want %.16f", par10, yFlat)
		}
	}

	// 15. M0 path-independence, 16. IO+PO=PT, 17. OAS & Z-spread round-trip, 18. CRN identical normals.
	{
		nt1 := hullwhite.BuildNormalTable(grid.Seed, 16, mbs.PoolTerm)
		nt2 := hullwhite.BuildNormalTable(grid.Seed, 16, mbs.PoolTerm)
		for i := range nt1.Data {
			if nt1.Data[i] != nt2.Data[i] {
				t.Fatalf("CRN normal table not deterministic at %d", i)
			}
		}
		sp := hullwhite.NewStepParams(0.10, 0.010, hullwhite.DT)
		pb := hullwhite.SimulatePathBank(nt1, sp)
		tblMid := hullwhite.NewAffineTable(0.10, 0.010, -0.005, mbs.PoolTerm)
		cpMid := hullwhite.BuildCurvePaths(pb, tblMid)
		var annF [mbs.PoolTerm + 1]float64
		for k := 1; k <= mbs.PoolTerm; k++ {
			annF[k] = annuity.Factor(0.06, k)
		}
		sb := annuity.SchedBalanceCurve(0.06, mbs.PoolTerm)
		expOAS := mbs.PrecomputeOASDisc(mbs.OASBase)

		// M0 CPR independent of rate mPrev.
		if prepay.CPR(prepay.M0, 15, 0.06, 0.01, 0.5) != prepay.CPR(prepay.M0, 15, 0.06, 0.15, 1.0) {
			t.Fatalf("M0 depends on rate or burnout")
		}
		ev := mbs.EvalCurve(0.06, prepay.M1, tblMid, cpMid, &annF, sb, &expOAS, true)
		if ev.MaxStripCFDiff > 1e-12 || ev.StripPriceDiff > 1e-12 {
			t.Fatalf("IO+PO != PT: cf=%.3e price=%.3e", ev.MaxStripCFDiff, ev.StripPriceDiff)
		}
		oasRT, ok1 := spread.SolveOAS(ev.MeanDCFPT[:], ev.PricePT)
		zSp, zRes, ok2 := spread.SolveZSpread(ev.StaticCFPT[:], tblMid.P0, ev.PricePT)
		if !ok1 || math.Abs(oasRT-mbs.OASBase) > 1e-10 || !ok2 || zRes > 1e-10 || math.IsNaN(zSp) {
			t.Fatalf("OAS/Z-spread round-trip failed: oasErr=%.3e zRes=%.3e", math.Abs(oasRT-mbs.OASBase), zRes)
		}
		dur, conv := risk.EffectiveDurConv(1.0, 0.99, 1.0105, 0.0025)
		if math.IsNaN(dur) || math.IsNaN(conv) || dur <= 0 {
			t.Fatalf("EffectiveDurConv unexpected result: dur=%g conv=%g", dur, conv)
		}
	}

	// 19. Tree digest invariance, 20. Cell selection by ID, 21. Worker parity 1 vs 4 on mini grid.
	fullA := grid.BuildLayerASpecs()
	fullB := grid.BuildLayerBSpecs()
	fullC := convergence.BuildSpecs()
	if len(fullA) != 108000 || len(fullA)*len(grid.PSAGrid) != 4860000 || len(fullB) != 810 || len(fullC) != 12 {
		t.Fatalf("grid dimensions wrong: A=%d B=%d C=%d", len(fullA), len(fullB), len(fullC))
	}
	if fullB[0].ID != "HN_B_000" || fullB[809].ID != "HN_B_809" || fullC[11].ID != "HN_C_11" {
		t.Fatalf("cell ID format wrong")
	}
	mb := grid.BuildMiniBundle(fullA, fullB, fullC)
	chkW1 := grid.RunMiniChecksum(tbl, mb, 1, nil, nil)
	chkW4 := grid.RunMiniChecksum(tbl, mb, 4, nil, nil)
	if chkW1 == "" || chkW1 != chkW4 {
		t.Fatalf("worker parity mismatch: w1=%s w4=%s", chkW1, chkW4)
	}
	// Tree hash combinator sanity.
	if treehash.CombineThree(1, 2, 3) != treehash.CombineThree(1, 2, 3) {
		t.Fatalf("treehash non-deterministic")
	}

	// 22. NaN/Infinity rejected explicitly & 23. Vacuous hampa detector on synthetic cases.
	var flags []eval.VacuousFlag
	if st := eval.EvaluateCriterion("NAN_TEST", math.NaN(), 0.0, "<=", 1.0, 0.0, 0.0, false, &flags); st != "belum diketahui" {
		t.Fatalf("NaN was not rejected: got %s", st)
	}
	if st := eval.EvaluateCriterion("INF_TEST", math.Inf(1), 0.0, "<=", 1.0, 0.0, 0.0, false, &flags); st != "belum diketahui" {
		t.Fatalf("+Inf was not rejected: got %s", st)
	}
	if probes, ok := eval.CheckVacuousDetector(); !ok || probes != 3 {
		t.Fatalf("vacuous detector probes failed: %d/3", probes)
	}
}
