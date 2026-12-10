package eval

import (
	"cynefin/internal/cos"
	"cynefin/internal/grid"
	"cynefin/internal/iv"
	"cynefin/internal/kou"
	"cynefin/internal/mc"
	"cynefin/internal/merton"
	"cynefin/internal/metrics"
	"cynefin/internal/pide"
	"cynefin/internal/special"
	"cynefin/internal/transform"
	"fmt"
	"math"
	"math/cmplx"
)

const SeFloor = 1e-12

type VacuousFlag struct {
	Criterion string
	Trigger   string
}

type AnchorEntry struct {
	ID          string
	Title       string
	Method      string
	AnchorValue float64
	Estimate    float64
	AbsError    float64
	Tolerance   float64
	Status      string
}

type HypothesisEntry struct {
	ID           string
	Title        string
	Status       string
	Measured     float64
	Threshold    float64
	SE           float64
	TStat        float64
	CohenD       float64
	IsStochastic bool
}

type CriterionEntry struct {
	ID           string
	Title        string
	Status       string
	Measured     string
	Threshold    string
	IsAnchor     bool
	Method       string
	AnchorValue  float64
	Estimate     float64
	AbsError     float64
	Tolerance    float64
	IsStochastic bool
	SE           float64
	SEFloor      float64
	TStat        float64
	CohenD       float64
}

type Summary struct {
	Total           int
	Tercapai        int
	Sebagian        int
	BelumTercapai   int
	Hampa           int
	BelumDiketahui  int
}

type Bundle struct {
	Anchors      []AnchorEntry
	Hypotheses   []HypothesisEntry
	Criteria     []CriterionEntry
	Summary      Summary
	VacuousFlags []VacuousFlag
	ZCrit        float64
	ZCritA       float64
	PideOrder    float64
	FailureMode  bool
}

func EvaluateCriterion(
	conditionMet, partialMet, isStochastic bool,
	se, seFloor, tStat, cohenD float64,
	id string,
	vacuousFlags *[]VacuousFlag,
) string {
	if isStochastic {
		if math.IsNaN(se) || math.IsInf(se, 0) || math.IsNaN(tStat) || math.IsInf(tStat, 0) || math.IsNaN(cohenD) || math.IsInf(cohenD, 0) {
			*vacuousFlags = append(*vacuousFlags, VacuousFlag{Criterion: id, Trigger: "non_finite_metric"})
			return "hampa"
		}
		if se < seFloor {
			*vacuousFlags = append(*vacuousFlags, VacuousFlag{Criterion: id, Trigger: "se < se_floor"})
			return "hampa"
		}
		if math.Abs(tStat) > 1000.0 {
			*vacuousFlags = append(*vacuousFlags, VacuousFlag{Criterion: id, Trigger: "|t_stat| > 1e3"})
			return "hampa"
		}
		if math.Abs(cohenD) > 50.0 {
			*vacuousFlags = append(*vacuousFlags, VacuousFlag{Criterion: id, Trigger: "|cohen_d| > 50"})
			return "hampa"
		}
	}
	if conditionMet {
		return "tercapai"
	}
	if partialMet {
		return "sebagian"
	}
	return "belum tercapai"
}

func findCell(cells []grid.CellResult, lam, p, eta1, eta2, m, t float64) grid.CellResult {
	for _, c := range cells {
		if math.Abs(c.Lambda-lam) < 1e-9 &&
			math.Abs(c.P-p) < 1e-9 &&
			math.Abs(c.Eta1-eta1) < 1e-9 &&
			math.Abs(c.Eta2-eta2) < 1e-9 &&
			math.Abs(c.Moneyness-m) < 1e-9 &&
			math.Abs(c.T-t) < 1e-9 {
			return c
		}
	}
	panic(fmt.Sprintf("cell not found: lam=%.2f p=%.2f eta=(%.1f,%.1f) m=%.2f T=%.2f", lam, p, eta1, eta2, m, t))
}

func EvaluateAll(
	cells []grid.CellResult,
	parityOK, pkgIndepOK, raceVetOK, schemaOK, vacDetOK bool,
	seed uint64,
) Bundle {
	var b Bundle
	b.ZCrit = special.InvNormCDF(1.0 - 0.05/(2.0*12.0))
	b.ZCritA = special.InvNormCDF(1.0 - 0.05/(2.0*540.0))

	// Heavy reference cell: lambda=4.0, p=0.20, (6,4), T=0.25
	heavyPut := findCell(cells, 4.0, 0.20, 6.0, 4.0, 0.75, 0.25)
	heavyCall := findCell(cells, 4.0, 0.20, 6.0, 4.0, 1.25, 0.25)
	heavyAtm := findCell(cells, 4.0, 0.20, 6.0, 4.0, 1.00, 0.25)

	// A1: phi(0)=1 and psi(-i)=r-q for Kou & Merton
	kpRef := kou.NewParams(100, 100, 0.05, 0.01, 0.16, 4.0, 0.20, 6.0, 4.0, 0.25)
	mpRef := merton.FromKouMoments(kpRef)
	a1Err := math.Max(
		math.Max(cmplx.Abs(kpRef.CharFunc(0)-1.0), cmplx.Abs(mpRef.CharFunc(0)-1.0)),
		math.Max(cmplx.Abs(kpRef.CharExponent(-1i)-complex(0.04, 0)), cmplx.Abs(mpRef.CharExponent(-1i)-complex(0.04, 0))),
	)
	a1St := EvaluateCriterion(a1Err <= 1e-12, a1Err <= 1e-9, false, 0, SeFloor, 0, 0, "K02", &b.VacuousFlags)
	b.Anchors = append(b.Anchors, AnchorEntry{"A1_CharFunc_Martingale", "phi(0)=1 dan martingale psi(-i)=r-q (Kou & Merton)", "exact", 0.0, a1Err, a1Err, 1e-12, a1St})

	// A2: Put-Call parity on COS, Transform, Merton Series, and PIDE
	discDiff := kpRef.S0*math.Exp(-kpRef.Q*kpRef.T) - kpRef.K*math.Exp(-kpRef.R*kpRef.T)
	parCos := math.Abs((cos.PriceKou(kpRef, grid.CosN, grid.CosL, "call") - cos.PriceKou(kpRef, grid.CosN, grid.CosL, "put")) - discDiff)
	parTr := math.Abs((transform.PriceKouOption(kpRef, true) - transform.PriceKouOption(kpRef, false)) - discDiff)
	mSerC, _ := mpRef.SeriesPrice(true)
	mSerP, _ := mpRef.SeriesPrice(false)
	parMer := math.Abs((mSerC - mSerP) - discDiff)
	pideC := pide.PriceKouPIDE(100, 100, 0.05, 0.01, 0.16, 4.0, 0.20, 6.0, 4.0, 0.25, true, grid.PideNx, grid.PideNt)
	pideP := pide.PriceKouPIDE(100, 100, 0.05, 0.01, 0.16, 4.0, 0.20, 6.0, 4.0, 0.25, false, grid.PideNx, grid.PideNt)
	parPide := math.Abs((pideC - pideP) - discDiff)
	a2AnErr := math.Max(parCos, math.Max(parTr, parMer))
	a2St := EvaluateCriterion(a2AnErr <= 1e-10 && parPide <= 1e-4, a2AnErr <= 1e-8 && parPide <= 1e-3, false, 0, SeFloor, 0, 0, "K02", &b.VacuousFlags)
	a2Err, a2Tol := a2AnErr, 1e-10
	if a2St != "tercapai" {
		a2Err, a2Tol = parPide, 1e-4
	}
	b.Anchors = append(b.Anchors, AnchorEntry{"A2_PutCall_Parity", "Paritas Put-Call COS/Transform/Merton (<=1e-10) & PIDE (<=1e-4)", "exact", 0.0, math.Max(a2AnErr, parPide), a2Err, a2Tol, a2St})

	// A3: lambda=0 limit to Black-Scholes
	kpBS := kou.NewParams(100, 100, 0.05, 0.01, 0.16, 0.0, 0.20, 6.0, 4.0, 0.50)
	bsRef := special.BSCall(100, 100, 0.05, 0.01, 0.16, 0.50)
	errCosBS := math.Abs(cos.PriceKou(kpBS, grid.CosN, grid.CosL, "call") - bsRef)
	errTrBS := math.Abs(transform.PriceKouCall(kpBS) - bsRef)
	errPideBS := math.Abs(pide.PriceKouPIDE(100, 100, 0.05, 0.01, 0.16, 0.0, 0.20, 6.0, 4.0, 0.50, true, grid.PideNx, grid.PideNt) - bsRef)
	a3MaxAn := math.Max(errCosBS, errTrBS)
	a3St := EvaluateCriterion(a3MaxAn <= 1e-8 && errPideBS <= 5e-3, a3MaxAn <= 1e-6 && errPideBS <= 1e-2, false, 0, SeFloor, 0, 0, "K03", &b.VacuousFlags)
	b.Anchors = append(b.Anchors, AnchorEntry{"A3_Limit_BS", "Limit lambda=0 ke Black-Scholes (COS/Transform <=1e-8, PIDE <=5e-3)", "exact", bsRef, bsRef + a3MaxAn, a3MaxAn, 1e-8, a3St})

	// A4: Merton COS vs Poisson-BS Series
	var a4MaxErr float64
	for _, c := range cells {
		if !c.IsPlacebo {
			d := math.Abs(c.CosMerton - c.SeriesMerton)
			if d > a4MaxErr {
				a4MaxErr = d
			}
		}
	}
	a4St := EvaluateCriterion(a4MaxErr <= 1e-8, a4MaxErr <= 1e-6, false, 0, SeFloor, 0, 0, "K03", &b.VacuousFlags)
	b.Anchors = append(b.Anchors, AnchorEntry{"A4_Merton_COS_vs_Series", "Merton COS vs Deret Poisson-BS di 360 sel nontrivial", "analytic", 0.0, a4MaxErr, a4MaxErr, 1e-8, a4St})

	// A5: Kou COS vs Transform (Engine 1)
	var a5MaxErr float64
	for _, c := range cells {
		d := math.Abs(c.CosKou - c.TransKou)
		if d > a5MaxErr {
			a5MaxErr = d
		}
	}
	a5St := EvaluateCriterion(a5MaxErr <= 1e-6, a5MaxErr <= 1e-4, false, 0, SeFloor, 0, 0, "K04", &b.VacuousFlags)
	b.Anchors = append(b.Anchors, AnchorEntry{"A5_Kou_COS_vs_Transform", "Kou COS vs Mesin 1 Transformasi (" + transform.RouteUsed + ")", "independent_method", 0.0, a5MaxErr, a5MaxErr, 1e-6, a5St})

	// A6: Kou COS vs PIDE + empirical PIDE convergence order
	var a6MaxErr float64
	for _, c := range cells {
		d := math.Abs(c.CosKou - c.PideKou)
		if d > a6MaxErr {
			a6MaxErr = d
		}
	}
	pideRef := cos.PriceKou(kpRef, grid.CosN, grid.CosL, "call")
	nxs := []float64{101, 201, 401}
	nts := []int{30, 60, 120}
	errsPide := make([]float64, 3)
	for i := 0; i < 3; i++ {
		pv := pide.PriceKouPIDE(100, 100, 0.05, 0.01, 0.16, 4.0, 0.20, 6.0, 4.0, 0.25, true, int(nxs[i]), nts[i])
		errsPide[i] = math.Abs(pv - pideRef)
	}
	b.PideOrder = -metrics.OLSSlopeLogLog(nxs, errsPide)
	a6St := EvaluateCriterion(a6MaxErr <= 5e-3, a6MaxErr <= 1e-2, false, 0, SeFloor, 0, 0, "K04", &b.VacuousFlags)
	b.Anchors = append(b.Anchors, AnchorEntry{"A6_Kou_COS_vs_PIDE", "Kou COS vs PIDE 1D IMEX (<= 5e-3) & orde konvergensi", "independent_method", 0.0, a6MaxErr, a6MaxErr, 5e-3, a6St})

	// A7: MC exact vs COS across nontrivial cells (check |z| < z_crit_A on cells with SE >= SeFloor)
	var maxZA7 float64
	var minSEA7 float64 = 1.0
	for _, c := range cells {
		if c.MCKouSE >= SeFloor {
			z := math.Abs(c.MCKouMean-c.CosKou) / c.MCKouSE
			if z > maxZA7 {
				maxZA7 = z
			}
			if c.MCKouSE < minSEA7 {
				minSEA7 = c.MCKouSE
			}
		}
	}
	a7St := EvaluateCriterion(maxZA7 < b.ZCritA, maxZA7 < b.ZCritA+1.0, true, minSEA7, SeFloor, maxZA7, 0.0, "K05", &b.VacuousFlags)
	b.Anchors = append(b.Anchors, AnchorEntry{"A7_MC_vs_COS", "MC eksak vs COS (max |z| < z_crit_A)", "independent_method", 0.0, maxZA7, maxZA7, b.ZCritA, a7St})

	// A8: COS Greeks vs central finite differences
	gCos := cos.GreeksKou(kpRef, grid.CosN, grid.CosL, true)
	hS := 1e-4 * kpRef.S0
	hSig := 1e-5
	p0 := cos.PriceKou(kpRef, grid.CosN, grid.CosL, "call")
	pSp := cos.PriceKou(kou.NewParams(kpRef.S0+hS, kpRef.K, kpRef.R, kpRef.Q, kpRef.Sigma, kpRef.Lambda, kpRef.P, kpRef.Eta1, kpRef.Eta2, kpRef.T), grid.CosN, grid.CosL, "call")
	pSm := cos.PriceKou(kou.NewParams(kpRef.S0-hS, kpRef.K, kpRef.R, kpRef.Q, kpRef.Sigma, kpRef.Lambda, kpRef.P, kpRef.Eta1, kpRef.Eta2, kpRef.T), grid.CosN, grid.CosL, "call")
	pVp := cos.PriceKou(kou.NewParams(kpRef.S0, kpRef.K, kpRef.R, kpRef.Q, kpRef.Sigma+hSig, kpRef.Lambda, kpRef.P, kpRef.Eta1, kpRef.Eta2, kpRef.T), grid.CosN, grid.CosL, "call")
	pVm := cos.PriceKou(kou.NewParams(kpRef.S0, kpRef.K, kpRef.R, kpRef.Q, kpRef.Sigma-hSig, kpRef.Lambda, kpRef.P, kpRef.Eta1, kpRef.Eta2, kpRef.T), grid.CosN, grid.CosL, "call")
	rel := func(x, y float64) float64 {
		return math.Abs(x-y) / math.Max(1e-6, math.Max(math.Abs(x), math.Abs(y)))
	}
	a8Err := math.Max(rel(gCos.Delta, (pSp-pSm)/(2*hS)), math.Max(rel(gCos.Gamma, (pSp-2*p0+pSm)/(hS*hS)), rel(gCos.Vega, (pVp-pVm)/(2*hSig))))
	a8St := EvaluateCriterion(a8Err <= 1e-5, a8Err <= 1e-4, false, 0, SeFloor, 0, 0, "K05", &b.VacuousFlags)
	b.Anchors = append(b.Anchors, AnchorEntry{"A8_COS_Greeks_FD", "Greeks COS (Delta, Gamma, Vega) vs beda hingga sentral", "analytic", 0.0, a8Err, a8Err, 1e-5, a8St})

	// A9: Analytic moments: var equal, mean diff = -lambda*T*(zeta_K - zeta_M), cumulants vs psi num diff
	c1K, c2K, _, c4K, _, _ := kpRef.Cumulants()
	c1M, c2M, _, _, _, _ := mpRef.Cumulants()
	varDiff := math.Abs(c2K - c2M)
	meanDiffAnal := -kpRef.Lambda * kpRef.T * (kpRef.Zeta() - mpRef.Zeta())
	meanDiffErr := math.Abs((c1K - c1M) - meanDiffAnal)
	// Numerical 4th derivative of psi(u) at u=0 with Richardson extrapolation
	psi := func(x float64) complex128 { return complex(kpRef.T, 0) * kpRef.CharExponent(complex(x, 0)) }
	d4At := func(h float64) float64 {
		return real(psi(2*h)-4*psi(h)+6*psi(0)-4*psi(-h)+psi(-2*h)) / (h * h * h * h)
	}
	du := 0.05
	d4 := (4.0*d4At(0.5*du) - d4At(du)) / 3.0
	cumErr := math.Abs(d4 - c4K)
	a9St := EvaluateCriterion(varDiff <= 1e-12 && meanDiffErr <= 1e-12 && cumErr <= 1e-6, varDiff <= 1e-10, false, 0, SeFloor, 0, 0, "K06", &b.VacuousFlags)
	b.Anchors = append(b.Anchors, AnchorEntry{"A9_Moments_Cumulants", "Varians sama, selisih mean=-lam*T*(zetaK-zetaM), kumulan", "exact", meanDiffAnal, c1K - c1M, math.Max(varDiff, meanDiffErr), 1e-12, a9St})

	// A10: IV round-trip & lambda=0 -> sigma
	ivBS := iv.ImpliedVol(100, 100, 0.05, 0.01, 0.50, bsRef, true)
	ivErr := math.Abs(ivBS - 0.16)
	a10St := EvaluateCriterion(ivErr <= 1e-10, ivErr <= 1e-8, false, 0, SeFloor, 0, 0, "K03", &b.VacuousFlags)
	b.Anchors = append(b.Anchors, AnchorEntry{"A10_IV_RoundTrip", "Solver IV bolak-balik & limit lambda=0 == sigma", "exact", 0.16, ivBS, ivErr, 1e-10, a10St})

	// Hypotheses H1..H12
	// H1: Heavy cell K=75 put Kou != Merton
	h1 := metrics.PairedTTest(heavyPut.RepKouOpt, heavyPut.RepMerOpt)
	h1St := EvaluateCriterion(math.Abs(h1.TStat) >= b.ZCrit && math.Abs(heavyPut.CosKou-heavyPut.CosMerton) > 1e-6, math.Abs(h1.TStat) >= 2.0, true, h1.SE, SeFloor, h1.TStat, h1.CohenD, "K07", &b.VacuousFlags)
	b.Hypotheses = append(b.Hypotheses, HypothesisEntry{"H1_Heavy_WingPut75", "Sel berat put K=75: Kou != Merton", h1St, h1.MeanDiff, 0.0, h1.SE, h1.TStat, h1.CohenD, true})

	// H2: Heavy cell K=125 call Kou != Merton
	h2 := metrics.PairedTTest(heavyCall.RepKouOpt, heavyCall.RepMerOpt)
	h2St := EvaluateCriterion(math.Abs(h2.TStat) >= b.ZCrit, math.Abs(h2.TStat) >= 2.0, true, h2.SE, SeFloor, h2.TStat, h2.CohenD, "K07", &b.VacuousFlags)
	b.Hypotheses = append(b.Hypotheses, HypothesisEntry{"H2_Heavy_WingCall125", "Sel berat call K=125: Kou != Merton", h2St, h2.MeanDiff, 0.0, h2.SE, h2.TStat, h2.CohenD, true})

	// H3: Excess kurtosis Kou > Merton on heavy cell
	h3 := metrics.PairedTTest(heavyAtm.RepKouKurt, heavyAtm.RepMerKurt)
	h3St := EvaluateCriterion(h3.TStat >= b.ZCrit && heavyAtm.KouKurtAnal > heavyAtm.MerKurtAnal, h3.MeanDiff > 0, true, h3.SE, SeFloor, h3.TStat, h3.CohenD, "K08", &b.VacuousFlags)
	b.Hypotheses = append(b.Hypotheses, HypothesisEntry{"H3_ExcessKurtosis", "Excess kurtosis Kou > Merton pada sel berat", h3St, h3.MeanDiff, 0.0, h3.SE, h3.TStat, h3.CohenD, true})

	// H4: Left-tail CVaR 1% Kou more extreme (more negative) than Merton -> MertonCVaR1 - KouCVaR1 > 0
	h4 := metrics.PairedTTest(heavyAtm.RepMerCVaR1, heavyAtm.RepKouCVaR1)
	h4St := EvaluateCriterion(h4.TStat >= b.ZCrit, h4.MeanDiff > 0, true, h4.SE, SeFloor, h4.TStat, h4.CohenD, "K08", &b.VacuousFlags)
	b.Hypotheses = append(b.Hypotheses, HypothesisEntry{"H4_CVaR1_LeftTail", "CVaR 1% sisi kiri Kou lebih ekstrem daripada Merton", h4St, h4.MeanDiff, 0.0, h4.SE, h4.TStat, h4.CohenD, true})

	// H5: Skewness Kou increases monotonically with p (0.2 -> 0.4 -> 0.7) and stays negative across all p
	cP2 := findCell(cells, 4.0, 0.20, 6.0, 4.0, 1.00, 0.25)
	cP4 := findCell(cells, 4.0, 0.40, 6.0, 4.0, 1.00, 0.25)
	cP7 := findCell(cells, 4.0, 0.70, 6.0, 4.0, 1.00, 0.25)
	allNegSkew := true
	for _, c := range cells {
		if !c.IsPlacebo && c.KouSkewAnal >= 0.0 {
			allNegSkew = false
		}
	}
	monoSkew := cP2.KouSkewAnal < cP4.KouSkewAnal && cP4.KouSkewAnal < cP7.KouSkewAnal
	h5 := metrics.TwoSampleTTest(cP7.RepKouSkew, cP2.RepKouSkew)
	h5St := EvaluateCriterion(allNegSkew && monoSkew && h5.TStat >= b.ZCrit, allNegSkew && monoSkew, true, h5.SE, SeFloor, h5.TStat, h5.CohenD, "K09", &b.VacuousFlags)
	b.Hypotheses = append(b.Hypotheses, HypothesisEntry{"H5_Skewness_MonotoneNeg", "Skewness Kou naik dengan p namun tetap negatif di seluruh grid", h5St, h5.MeanDiff, 0.0, h5.SE, h5.TStat, h5.CohenD, true})

	// H6: IV slope IV(K=75) - IV(K=125) greater at p=0.2 than p=0.7
	p2Put := findCell(cells, 4.0, 0.20, 6.0, 4.0, 0.75, 0.25)
	p2Call := findCell(cells, 4.0, 0.20, 6.0, 4.0, 1.25, 0.25)
	p7Put := findCell(cells, 4.0, 0.70, 6.0, 4.0, 0.75, 0.25)
	p7Call := findCell(cells, 4.0, 0.70, 6.0, 4.0, 1.25, 0.25)
	slopeP2 := p2Put.IVKou - p2Call.IVKou
	slopeP7 := p7Put.IVKou - p7Call.IVKou
	// Approximate replication-level IV slope via MC price differences vs vega
	s2Arr := make([]float64, len(p2Put.RepKouOpt))
	s7Arr := make([]float64, len(p7Put.RepKouOpt))
	for i := range s2Arr {
		s2Arr[i] = iv.ImpliedVol(100, 75, 0.05, 0.01, 0.25, p2Put.RepKouOpt[i], false) - iv.ImpliedVol(100, 125, 0.05, 0.01, 0.25, p2Call.RepKouOpt[i], true)
		s7Arr[i] = iv.ImpliedVol(100, 75, 0.05, 0.01, 0.25, p7Put.RepKouOpt[i], false) - iv.ImpliedVol(100, 125, 0.05, 0.01, 0.25, p7Call.RepKouOpt[i], true)
	}
	h6 := metrics.TwoSampleTTest(s2Arr, s7Arr)
	h6St := EvaluateCriterion(slopeP2 > slopeP7 && h6.TStat >= b.ZCrit, slopeP2 > slopeP7, true, h6.SE, SeFloor, h6.TStat, h6.CohenD, "K09", &b.VacuousFlags)
	b.Hypotheses = append(b.Hypotheses, HypothesisEntry{"H6_IVSlope_p02_gt_p07", "Kemiringan IV (K=75 - K=125) lebih besar pada p=0.2 vs p=0.7", h6St, slopeP2 - slopeP7, 0.0, h6.SE, h6.TStat, h6.CohenD, true})

	// H7: Heavier tails (15,10) -> (6,4) increases |C_Kou - C_Merton| on put K=75, lam=4, p=0.2, T=0.25
	thinPut := findCell(cells, 4.0, 0.20, 15.0, 10.0, 0.75, 0.25)
	absDiffHeavy := make([]float64, len(heavyPut.RepKouOpt))
	absDiffThin := make([]float64, len(thinPut.RepKouOpt))
	for i := range absDiffHeavy {
		absDiffHeavy[i] = math.Abs(heavyPut.RepKouOpt[i] - heavyPut.RepMerOpt[i])
		absDiffThin[i] = math.Abs(thinPut.RepKouOpt[i] - thinPut.RepMerOpt[i])
	}
	h7 := metrics.TwoSampleTTest(absDiffHeavy, absDiffThin)
	h7St := EvaluateCriterion(h7.TStat >= b.ZCrit, h7.MeanDiff > 0, true, h7.SE, SeFloor, h7.TStat, h7.CohenD, "K10", &b.VacuousFlags)
	b.Hypotheses = append(b.Hypotheses, HypothesisEntry{"H7_TailThickness_Divergence", "Penebalan ekor (15,10)->(6,4) memperbesar |Kou-Merton| put K=75", h7St, h7.MeanDiff, 0.0, h7.SE, h7.TStat, h7.CohenD, true})

	// H8: Increasing lambda 1.5 -> 4.0 increases |C_Kou - C_Merton| on put K=75
	lam15Put := findCell(cells, 1.5, 0.20, 6.0, 4.0, 0.75, 0.25)
	absDiffLam15 := make([]float64, len(lam15Put.RepKouOpt))
	for i := range absDiffLam15 {
		absDiffLam15[i] = math.Abs(lam15Put.RepKouOpt[i] - lam15Put.RepMerOpt[i])
	}
	h8 := metrics.TwoSampleTTest(absDiffHeavy, absDiffLam15)
	h8St := EvaluateCriterion(h8.TStat >= b.ZCrit, h8.MeanDiff > 0, true, h8.SE, SeFloor, h8.TStat, h8.CohenD, "K10", &b.VacuousFlags)
	b.Hypotheses = append(b.Hypotheses, HypothesisEntry{"H8_Intensity_Divergence", "Kenaikan lambda 1.5 -> 4.0 memperbesar |Kou-Merton| put K=75", h8St, h8.MeanDiff, 0.0, h8.SE, h8.TStat, h8.CohenD, true})

	// H9: Relative divergence |Kou - Merton|/Merton on put K=75 larger at T=0.10 than T=1.00
	t01Put := findCell(cells, 4.0, 0.20, 6.0, 4.0, 0.75, 0.10)
	t10Put := findCell(cells, 4.0, 0.20, 6.0, 4.0, 0.75, 1.00)
	relT01 := make([]float64, len(t01Put.RepKouOpt))
	relT10 := make([]float64, len(t10Put.RepKouOpt))
	for i := range relT01 {
		relT01[i] = math.Abs(t01Put.RepKouOpt[i]-t01Put.RepMerOpt[i]) / math.Max(1e-6, t01Put.CosMerton)
		relT10[i] = math.Abs(t10Put.RepKouOpt[i]-t10Put.RepMerOpt[i]) / math.Max(1e-6, t10Put.CosMerton)
	}
	h9 := metrics.TwoSampleTTest(relT01, relT10)
	h9St := EvaluateCriterion(h9.TStat >= b.ZCrit, h9.MeanDiff > 0, true, h9.SE, SeFloor, h9.TStat, h9.CohenD, "K10", &b.VacuousFlags)
	b.Hypotheses = append(b.Hypotheses, HypothesisEntry{"H9_Tenor_Smoothing", "Rasio |Kou-Merton|/Merton lebih besar pada T=0.10 vs T=1.00", h9St, h9.MeanDiff, 0.0, h9.SE, h9.TStat, h9.CohenD, true})

	// H10: Digital call K=125 on heavy cell: Kou != Merton
	h10 := metrics.PairedTTest(heavyCall.RepKouDig, heavyCall.RepMerDig)
	h10St := EvaluateCriterion(math.Abs(h10.TStat) >= b.ZCrit, math.Abs(h10.TStat) >= 2.0, true, h10.SE, SeFloor, h10.TStat, h10.CohenD, "K07", &b.VacuousFlags)
	b.Hypotheses = append(b.Hypotheses, HypothesisEntry{"H10_DigitalCall125", "Digital call K=125 pada sel berat: Kou != Merton", h10St, h10.MeanDiff, 0.0, h10.SE, h10.TStat, h10.CohenD, true})

	// H11 (Placebo): lambda=0 -> |CosKou - CosMerton| <= 1e-12 across all 180 placebo cells
	var maxPlbDiff float64
	for _, c := range cells {
		if c.IsPlacebo {
			d := math.Abs(c.CosKou - c.CosMerton)
			if d > maxPlbDiff {
				maxPlbDiff = d
			}
		}
	}
	h11St := EvaluateCriterion(maxPlbDiff <= 1e-12, maxPlbDiff <= 1e-9, false, 0, SeFloor, 0, 0, "K11", &b.VacuousFlags)
	b.Hypotheses = append(b.Hypotheses, HypothesisEntry{"H11_Placebo_AnalyticEqual", "Plasebo lambda=0: |Kou-Merton| <= 1e-12 di 180 sel", h11St, maxPlbDiff, 1e-12, 0, 0, 0, false})

	// H12 (Placebo): lambda=0 -> MC vs BS does not reject H0 & excess kurtosis consistent with 0
	plbAtm := findCell(cells, 0.0, 0.20, 6.0, 4.0, 1.00, 0.25)
	bsAtm := special.BSCall(100, 100, 0.05, 0.01, 0.16, 0.25)
	h12Price := metrics.OneSampleTTest(plbAtm.RepKouOpt, bsAtm)
	h12Kurt := metrics.OneSampleTTest(plbAtm.RepKouKurt, 0.0)
	maxAbsT12 := math.Max(math.Abs(h12Price.TStat), math.Abs(h12Kurt.TStat))
	h12St := EvaluateCriterion(maxAbsT12 < b.ZCrit, maxAbsT12 < 3.5, true, math.Min(h12Price.SE, h12Kurt.SE), SeFloor, maxAbsT12, 0.0, "K11", &b.VacuousFlags)
	b.Hypotheses = append(b.Hypotheses, HypothesisEntry{"H12_Placebo_MC_BS", "Plasebo lambda=0: MC vs BS & excess kurtosis ~ 0", h12St, maxAbsT12, b.ZCrit, math.Min(h12Price.SE, h12Kurt.SE), maxAbsT12, 0.0, true})

	// CRN Placebo: Kou - Kou bit-by-bit exact 0
	crnPlb := mc.SimulateCRNRep(100, 75, 0.05, 0.01, 0.16, 4.0, 0.20, 6.0, 4.0, 0.25, false, 64, seed^777, true)
	crnExactZero := (crnPlb.KouOpt - crnPlb.MertonOpt) == 0.0

	// Build K01..K14 criteria
	nontriv := 0
	plbCount := 0
	allFinite := len(cells) == 540
	for _, c := range cells {
		if c.IsPlacebo {
			plbCount++
		} else {
			nontriv++
		}
		if math.IsNaN(c.CosKou) || math.IsNaN(c.CosMerton) || math.IsNaN(c.TransKou) || math.IsNaN(c.PideKou) || math.IsNaN(c.MCKouMean) {
			allFinite = false
		}
	}
	k01St := EvaluateCriterion(allFinite && nontriv == 360 && plbCount == 180, false, false, 0, SeFloor, 0, 0, "K01", &b.VacuousFlags)
	b.Criteria = append(b.Criteria, CriterionEntry{ID: "K01", Title: "Struktur grid: 540 sel (360 nontrivial, 180 plasebo), R=480", Status: k01St, Measured: fmt.Sprintf("%d sel (%d/%d)", len(cells), nontriv, plbCount), Threshold: "540 (360/180)"})

	k02St := EvaluateCriterion(a1St == "tercapai" && a2St == "tercapai", a1St != "belum tercapai" && a2St != "belum tercapai", false, 0, SeFloor, 0, 0, "K02", &b.VacuousFlags)
	k02Err, k02Tol := math.Max(a1Err, a2AnErr), 1e-10
	if k02St != "tercapai" {
		k02Err, k02Tol = parPide, 1e-4
	}
	b.Criteria = append(b.Criteria, CriterionEntry{ID: "K02", Title: "Jangkar A1 & A2: Karakteristik, martingale, paritas put-call", Status: k02St, Measured: fmt.Sprintf("a1=%.2e, a2_an=%.2e, a2_pide=%.2e", a1Err, a2AnErr, parPide), Threshold: "a1<=1e-12, a2_an<=1e-10, pide<=1e-4", IsAnchor: true, Method: "exact", AnchorValue: 0.0, Estimate: k02Err, AbsError: k02Err, Tolerance: k02Tol})

	k03St := EvaluateCriterion(a3St == "tercapai" && a4St == "tercapai" && a10St == "tercapai", false, false, 0, SeFloor, 0, 0, "K03", &b.VacuousFlags)
	b.Criteria = append(b.Criteria, CriterionEntry{ID: "K03", Title: "Jangkar A3, A4, A10: Limit BS, Merton COS vs deret, solver IV", Status: k03St, Measured: fmt.Sprintf("bs=%.2e, mer=%.2e, iv=%.2e", a3MaxAn, a4MaxErr, ivErr), Threshold: "<=1e-8 / <=1e-10", IsAnchor: true, Method: "analytic", AnchorValue: 0.0, Estimate: math.Max(a3MaxAn, a4MaxErr), AbsError: math.Max(a3MaxAn, a4MaxErr), Tolerance: 1e-8})

	k04St := EvaluateCriterion(a5St == "tercapai" && a6St == "tercapai", a5St == "tercapai" || a6St == "tercapai", false, 0, SeFloor, 0, 0, "K04", &b.VacuousFlags)
	b.Criteria = append(b.Criteria, CriterionEntry{ID: "K04", Title: "Jangkar A5 & A6: Kesepakatan Transform, COS, PIDE + orde PIDE", Status: k04St, Measured: fmt.Sprintf("tr=%.2e, pide=%.2e, ord=%.2f", a5MaxErr, a6MaxErr, b.PideOrder), Threshold: "tr<=1e-6, pide<=5e-3", IsAnchor: true, Method: "independent_method", AnchorValue: 0.0, Estimate: a5MaxErr, AbsError: a5MaxErr, Tolerance: 1e-6})

	k05St := EvaluateCriterion(a7St == "tercapai" && a8St == "tercapai", false, true, minSEA7, SeFloor, maxZA7, 0.0, "K05", &b.VacuousFlags)
	b.Criteria = append(b.Criteria, CriterionEntry{ID: "K05", Title: "Jangkar A7 & A8: MC vs COS (|z|<z_crit_A) & Greeks beda hingga", Status: k05St, Measured: fmt.Sprintf("max|z|=%.2f (<%.2f), greek=%.2e", maxZA7, b.ZCritA, a8Err), Threshold: fmt.Sprintf("|z|<%.3f & rel<=1e-5", b.ZCritA), IsAnchor: true, Method: "independent_method", AnchorValue: 0.0, Estimate: maxZA7, AbsError: maxZA7, Tolerance: b.ZCritA, IsStochastic: true, SE: minSEA7, SEFloor: SeFloor, TStat: maxZA7, CohenD: 0.0})

	k06St := EvaluateCriterion(a9St == "tercapai", false, false, 0, SeFloor, 0, 0, "K06", &b.VacuousFlags)
	b.Criteria = append(b.Criteria, CriterionEntry{ID: "K06", Title: "Jangkar A9: Pencocokan momen (varians sama, selisih mean) & kumulan", Status: k06St, Measured: fmt.Sprintf("var_err=%.2e, mean_err=%.2e, d4_err=%.2e", varDiff, meanDiffErr, cumErr), Threshold: "var/mean<=1e-12, cum<=1e-6", IsAnchor: true, Method: "exact", AnchorValue: meanDiffAnal, Estimate: c1K - c1M, AbsError: meanDiffErr, Tolerance: 1e-12})

	k07St := EvaluateCriterion(h1St == "tercapai" && h2St == "tercapai" && h10St == "tercapai", h1St == "tercapai" || h2St == "tercapai", true, math.Min(h1.SE, math.Min(h2.SE, h10.SE)), SeFloor, math.Min(math.Abs(h1.TStat), math.Min(math.Abs(h2.TStat), math.Abs(h10.TStat))), 0.0, "K07", &b.VacuousFlags)
	b.Criteria = append(b.Criteria, CriterionEntry{ID: "K07", Title: "H1, H2, H10: Divergensi harga sayap (put75, call125) & digital125", Status: k07St, Measured: fmt.Sprintf("t1=%.2f, t2=%.2f, t10=%.2f", h1.TStat, h2.TStat, h10.TStat), Threshold: fmt.Sprintf("|t|>=%.4f", b.ZCrit), IsStochastic: true, SE: math.Min(h1.SE, math.Min(h2.SE, h10.SE)), SEFloor: SeFloor, TStat: math.Min(math.Abs(h1.TStat), math.Min(math.Abs(h2.TStat), math.Abs(h10.TStat))), CohenD: h1.CohenD})

	k08St := EvaluateCriterion(h3St == "tercapai" && h4St == "tercapai", h3St == "tercapai" || h4St == "tercapai", true, math.Min(h3.SE, h4.SE), SeFloor, math.Min(h3.TStat, h4.TStat), math.Min(h3.CohenD, h4.CohenD), "K08", &b.VacuousFlags)
	b.Criteria = append(b.Criteria, CriterionEntry{ID: "K08", Title: "H3 & H4: Excess kurtosis & CVaR 1% sisi kiri Kou vs Merton", Status: k08St, Measured: fmt.Sprintf("t_kurt=%.2f, t_cvar=%.2f", h3.TStat, h4.TStat), Threshold: fmt.Sprintf("t>=%.4f", b.ZCrit), IsStochastic: true, SE: math.Min(h3.SE, h4.SE), SEFloor: SeFloor, TStat: math.Min(h3.TStat, h4.TStat), CohenD: math.Min(h3.CohenD, h4.CohenD)})

	k09St := EvaluateCriterion(h5St == "tercapai" && h6St == "tercapai", h5St == "tercapai" || h6St == "tercapai", true, math.Min(h5.SE, h6.SE), SeFloor, math.Min(h5.TStat, h6.TStat), math.Min(h5.CohenD, h6.CohenD), "K09", &b.VacuousFlags)
	b.Criteria = append(b.Criteria, CriterionEntry{ID: "K09", Title: "H5 & H6: Skewness negatif & kemiringan IV terhadap p", Status: k09St, Measured: fmt.Sprintf("t_skew=%.2f, t_iv=%.2f, all_neg=%v", h5.TStat, h6.TStat, allNegSkew), Threshold: fmt.Sprintf("t>=%.4f & all_neg", b.ZCrit), IsStochastic: true, SE: math.Min(h5.SE, h6.SE), SEFloor: SeFloor, TStat: math.Min(h5.TStat, h6.TStat), CohenD: math.Min(h5.CohenD, h6.CohenD)})

	k10St := EvaluateCriterion(h7St == "tercapai" && h8St == "tercapai" && h9St == "tercapai", h7St == "tercapai" || h8St == "tercapai", true, math.Min(h7.SE, math.Min(h8.SE, h9.SE)), SeFloor, math.Min(h7.TStat, math.Min(h8.TStat, h9.TStat)), math.Min(h7.CohenD, math.Min(h8.CohenD, h9.CohenD)), "K10", &b.VacuousFlags)
	b.Criteria = append(b.Criteria, CriterionEntry{ID: "K10", Title: "H7, H8, H9: Efek ekor, intensitas lambda, dan agregasi tenor T", Status: k10St, Measured: fmt.Sprintf("t7=%.2f, t8=%.2f, t9=%.2f", h7.TStat, h8.TStat, h9.TStat), Threshold: fmt.Sprintf("t>=%.4f", b.ZCrit), IsStochastic: true, SE: math.Min(h7.SE, math.Min(h8.SE, h9.SE)), SEFloor: SeFloor, TStat: math.Min(h7.TStat, math.Min(h8.TStat, h9.TStat)), CohenD: math.Min(h7.CohenD, math.Min(h8.CohenD, h9.CohenD))})

	k11St := EvaluateCriterion(h11St == "tercapai" && h12St == "tercapai" && crnExactZero, false, false, 0, SeFloor, 0, 0, "K11", &b.VacuousFlags)
	b.Criteria = append(b.Criteria, CriterionEntry{ID: "K11", Title: "H11, H12 & Plasebo CRN: Kontrol negatif lambda=0 & CRN identik", Status: k11St, Measured: fmt.Sprintf("an=%.2e, |t|=%.2f, crn0=%v", maxPlbDiff, maxAbsT12, crnExactZero), Threshold: "an<=1e-12, |t|<z_crit, crn=0"})

	// K12: Unique part & explicit failure conditions (a)-(c)
	failA := math.Abs(h1.TStat) < b.ZCrit && math.Abs(h2.TStat) < b.ZCrit
	failB := a5St != "tercapai" || a6St != "tercapai" || a7St != "tercapai"
	failC := varDiff > 1e-12
	b.FailureMode = failA || failB || failC
	k12St := EvaluateCriterion(!b.FailureMode && nontriv == 360, false, false, 0, SeFloor, 0, 0, "K12", &b.VacuousFlags)
	b.Criteria = append(b.Criteria, CriterionEntry{ID: "K12", Title: "Bagian unik: Peta 360 sel nontrivial & syarat gagal (a)-(c)", Status: k12St, Measured: fmt.Sprintf("360/360 mapped, fail=%v", b.FailureMode), Threshold: "360 nontrivial & fail=false"})

	// K13: Vacuous (hampa) detector & wing SE floor check
	lowSECount := 0
	for _, c := range cells {
		if c.MCKouSE < SeFloor {
			lowSECount++
			b.VacuousFlags = append(b.VacuousFlags, VacuousFlag{Criterion: fmt.Sprintf("CELL_%d", c.CellID), Trigger: "se < se_floor"})
		}
	}
	k13St := EvaluateCriterion(vacDetOK, false, false, 0, SeFloor, 0, 0, "K13", &b.VacuousFlags)
	b.Criteria = append(b.Criteria, CriterionEntry{ID: "K13", Title: "Detektor hampa (QNT-14) teruji & lantai SE pada sel sayap", Status: k13St, Measured: fmt.Sprintf("vacDet=%v, lowSE_cells=%d", vacDetOK, lowSECount), Threshold: "vacDet=true"})

	// K14: Determinism, parity, package independence, standards
	k14OK := parityOK && pkgIndepOK && raceVetOK && schemaOK
	k14Partial := parityOK && pkgIndepOK && schemaOK
	vetLabel := "selftest_only"
	if raceVetOK {
		vetLabel = "true"
	}
	k14St := EvaluateCriterion(k14OK, k14Partial, false, 0, SeFloor, 0, 0, "K14", &b.VacuousFlags)
	b.Criteria = append(b.Criteria, CriterionEntry{ID: "K14", Title: "Determinisme, paritas 1/2/4/8, independensi paket & standar Go", Status: k14St, Measured: fmt.Sprintf("parity=%v, indep=%v, vet=%s", parityOK, pkgIndepOK, vetLabel), Threshold: "all true"})

	b.Summary.Total = len(b.Criteria)
	for _, cr := range b.Criteria {
		switch cr.Status {
		case "tercapai":
			b.Summary.Tercapai++
		case "sebagian":
			b.Summary.Sebagian++
		case "belum tercapai":
			b.Summary.BelumTercapai++
		case "hampa":
			b.Summary.Hampa++
		default:
			b.Summary.BelumDiketahui++
		}
	}
	return b
}
