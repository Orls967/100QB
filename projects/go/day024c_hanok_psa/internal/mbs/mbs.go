package mbs

import (
	"day024c_hanok_psa/internal/curve"
	"day024c_hanok_psa/internal/hullwhite"
	"day024c_hanok_psa/internal/prepay"
	"math"
)

const (
	// OASBase is the reference market OAS of 50 bp (0.005).
	OASBase = 0.005
	// ServicingFee is the Layer B pool servicing fee of 50 bp (0.005).
	ServicingFee = 0.005
	// PoolTerm is the Layer B new pool maturity (360 months, age = 0).
	PoolTerm = 360
)

// CurveEval holds pass-through and IO/PO strip pricing and diagnostic results on one curve L.
type CurveEval struct {
	PricePT         float64
	PriceIO         float64
	PricePO         float64
	SEPricePT       float64
	MeanDCFPT       [PoolTerm]float64
	StaticCFPT      [PoolTerm]float64
	MaxStripCFDiff  float64
	StripPriceDiff  float64
	BoundsViolCount int
	NonFiniteCount  int
}

// PrecomputeOASDisc returns exp(-oas * (i+1)/12) for i = 0..PoolTerm-1.
func PrecomputeOASDisc(oas float64) [PoolTerm]float64 {
	var out [PoolTerm]float64
	for i := 0; i < PoolTerm; i++ {
		out[i] = math.Exp(-oas * float64(i+1) * hullwhite.DT)
	}
	return out
}

// EvalCurve evaluates PT, IO, and PO prices, antithetic SE, monthly mean discounted cash flows,
// static x == 0 cash flows, and strip decomposition errors across all paths on one (a, sigma, L).
func EvalCurve(
	c float64,
	model prepay.Model,
	tbl *hullwhite.AffineTable,
	cp *hullwhite.CurvePaths,
	annFactors *[PoolTerm + 1]float64,
	schedBal []float64,
	expOAS *[PoolTerm]float64,
	computeStatic bool,
) CurveEval {
	var res CurveEval
	paths := cp.Paths
	pairs := paths / 2
	months := cp.Months
	rGross := c / 12.0
	rNet := (c - ServicingFee) / 12.0

	var sumDCFPT, sumDCFIO, sumDCFPO [PoolTerm]float64
	var pairSum, pairSqSum float64
	var prevPV float64

	// Precompute baseline SMM for M0 so M0 stays concise while still evaluating every path and checking A7.
	var m0SMM [PoolTerm]float64
	if model == prepay.M0 {
		for i := 0; i < months; i++ {
			m0SMM[i] = prepay.SMMFromCPR(prepay.CPRBaseline(i + 1))
		}
	}

	for p := 0; p < paths; p++ {
		off := p * months
		bal := 1.0
		pvPT := 0.0
		for i := 0; i < months; i++ {
			var smm float64
			if model == prepay.M0 {
				smm = m0SMM[i]
			} else {
				cpr := prepay.CPR(model, i+1, c, cp.M[off+i], bal/schedBal[i])
				smm = prepay.SMMFromCPR(cpr)
			}
			if smm < 0.0 || smm > 1.0 || math.IsNaN(smm) {
				res.BoundsViolCount++
			}
			pay := bal * annFactors[months-i]
			sched := pay - bal*rGross
			pre := (bal - sched) * smm
			cfIO := bal * rNet
			cfPO := sched + pre
			cfPT := cfIO + cfPO
			if d := math.Abs((cfIO + cfPO) - cfPT); d > res.MaxStripCFDiff {
				res.MaxStripCFDiff = d
			}
			bal -= cfPO
			if bal < -1e-15 || math.IsNaN(bal) {
				res.BoundsViolCount++
			}
			df := cp.D[off+i]
			if df <= 0.0 || math.IsNaN(df) || math.IsInf(df, 0) {
				res.BoundsViolCount++
			}
			dcfPT := cfPT * df
			dcfIO := cfIO * df
			dcfPO := cfPO * df
			sumDCFPT[i] += dcfPT
			sumDCFIO[i] += dcfIO
			sumDCFPO[i] += dcfPO
			pvPT += dcfPT * expOAS[i]
		}
		if p%2 == 0 {
			prevPV = pvPT
		} else {
			pairAvg := 0.5 * (prevPV + pvPT)
			pairSum += pairAvg
			pairSqSum += pairAvg * pairAvg
		}
	}

	invPaths := 1.0 / float64(paths)
	for i := 0; i < months; i++ {
		mPT := sumDCFPT[i] * invPaths
		mIO := sumDCFIO[i] * invPaths
		mPO := sumDCFPO[i] * invPaths
		res.MeanDCFPT[i] = mPT
		e := expOAS[i]
		res.PricePT += mPT * e
		res.PriceIO += mIO * e
		res.PricePO += mPO * e
	}
	res.StripPriceDiff = math.Abs((res.PriceIO + res.PricePO) - res.PricePT)

	if pairs > 1 {
		pf := float64(pairs)
		meanPair := pairSum / pf
		varPair := (pairSqSum - pf*meanPair*meanPair) / float64(pairs-1)
		if varPair < 0.0 {
			varPair = 0.0
		}
		res.SEPricePT = math.Sqrt(varPair / pf)
	}

	if computeStatic {
		bal := 1.0
		for i := 0; i < months; i++ {
			mt := curve.ParSwap10Y(tbl.Ak[i]) + curve.MortgageSpread
			cpr := prepay.CPR(model, i+1, c, mt, bal/schedBal[i])
			smm := prepay.SMMFromCPR(cpr)
			pay := bal * annFactors[months-i]
			sched := pay - bal*rGross
			pre := (bal - sched) * smm
			cfIO := bal * rNet
			cfPO := sched + pre
			res.StaticCFPT[i] = cfIO + cfPO
			bal -= cfPO
		}
	}

	if res.PricePT <= 0.0 || res.PriceIO < 0.0 || res.PricePO <= 0.0 {
		res.BoundsViolCount++
	}
	vals := [4]float64{res.PricePT, res.PriceIO, res.PricePO, res.SEPricePT}
	for _, v := range vals {
		if math.IsNaN(v) || math.IsInf(v, 0) {
			res.NonFiniteCount++
		}
	}
	return res
}
