package fixedpoint

import (
	"hyangyak/internal/special"
	"math"
)

const invSqrt2 = 1.0 / math.Sqrt2

// Result holds the outcome of one KMV fixed-point solve.
type Result struct {
	Converged      bool
	Iters          int
	V              float64
	SigV           float64
	DD             float64
	PD             float64
	ContractionObs float64
}

// solveVFast solves E_obs = BS(V, sigV, D, r, T) for V > 0 via 1D Newton,
// switching automatically to log-domain erfcx Newton when d1 < -4 to avoid
// underflow or cancellation. Returns (v, nd1, d1, logNd1V, usedLogDomain).
func solveVFast(eObs, sigV, logD, r, t, dfD, sqrtT, vInit float64) (v, nd1, d1, logNd1V float64, usedLog bool) {
	vScale := eObs + dfD
	v = vInit
	if v <= 1e-12*vScale {
		v = vScale
	}
	vs := sigV * sqrtT
	invVS := 1.0 / vs
	drift := (r + 0.5*sigV*sigV) * t
	tol := 1e-14 * eObs
	logE := 0.0
	hasLogE := false

	for step := 0; step < 100; step++ {
		logV := math.Log(v)
		d1 = (logV - logD + drift) * invVS
		d2 := d1 - vs
		if d2 > 8.5 {
			f := (v - dfD) - eObs
			if math.Abs(f) <= tol {
				return v, 1.0, d1, 0, false
			}
			vNext := eObs + dfD
			if math.Abs(vNext-v) <= 1e-14*v {
				return vNext, 1.0, d1, 0, false
			}
			v = vNext
			continue
		}
		if d1 < -4.0 {
			if !hasLogE {
				logE = math.Log(eObs)
				hasLogE = true
			}
			u1 := special.Erfcx(-d1 * invSqrt2)
			u2 := special.Erfcx(-d2 * invSqrt2)
			du := u1 - u2
			if du <= 0 || math.IsNaN(du) {
				v *= 1.5
				continue
			}
			// log(BS) = logV - 0.5*d1^2 - ln(2) + log(u1 - u2), d(log BS)/d(logV) = u1/(u1-u2) >= 1
			logBS := logV - 0.5*d1*d1 - math.Ln2 + math.Log(du)
			fLog := logBS - logE
			if math.Abs(fLog) <= 1e-14 {
				logNd1V = logV - 0.5*d1*d1 - math.Ln2 + math.Log(u1)
				nd1 = 0.5 * math.Exp(-0.5*d1*d1) * u1
				return v, nd1, d1, logNd1V, true
			}
			deriv := u1 / du
			dLogV := fLog / deriv
			if dLogV > 2.0 {
				dLogV = 2.0
			} else if dLogV < -2.0 {
				dLogV = -2.0
			}
			logV -= dLogV
			v = math.Exp(logV)
			if math.Abs(dLogV) <= 1e-14 {
				d1 = (logV - logD + drift) * invVS
				u1 = special.Erfcx(-d1 * invSqrt2)
				logNd1V = logV - 0.5*d1*d1 - math.Ln2 + math.Log(u1)
				nd1 = 0.5 * math.Exp(-0.5*d1*d1) * u1
				return v, nd1, d1, logNd1V, true
			}
			continue
		}

		nd1 = special.NormCDF(d1)
		nd2 := special.NormCDF(d2)
		bsE := v*nd1 - dfD*nd2
		f := bsE - eObs
		if math.Abs(f) <= tol {
			return v, nd1, d1, 0, false
		}
		dv := f / nd1
		if math.Abs(dv) <= 1e-14*v {
			return v, nd1, d1, 0, false
		}
		vNext := v - dv
		if vNext <= 0 {
			v *= 0.5
		} else {
			v = vNext
		}
	}

	logV := math.Log(v)
	d1 = (logV - logD + drift) * invVS
	if d1 < -4.0 {
		u1 := special.Erfcx(-d1 * invSqrt2)
		logNd1V = logV - 0.5*d1*d1 - math.Ln2 + math.Log(u1)
		nd1 = 0.5 * math.Exp(-0.5*d1*d1) * u1
		return v, nd1, d1, logNd1V, true
	}
	nd1 = special.NormCDF(d1)
	return v, nd1, d1, 0, false
}

// SolveVGivenSigV solves E_obs = BS(V, sigV, D, r, T) for V > 0 via 1D Newton.
func SolveVGivenSigV(eObs, sigV, d, r, t, dfD, sqrtT, vInit float64) (float64, float64) {
	v, nd1, _, _, _ := solveVFast(eObs, sigV, math.Log(d), r, t, dfD, sqrtT, vInit)
	return v, nd1
}

// OneStep evaluates one KMV fixed-point map sigNext = g(sigV).
func OneStep(sigV, eObs, sigEObs, d, r, t, dfD, sqrtT, vInit float64) (sigNext, vOut float64) {
	vOut, nd1, _, logNd1V, usedLog := solveVFast(eObs, sigV, math.Log(d), r, t, dfD, sqrtT, vInit)
	if usedLog {
		sigNext = math.Exp(math.Log(sigEObs*eObs) - logNd1V)
		return sigNext, vOut
	}
	if nd1*vOut <= 0 {
		return math.NaN(), vOut
	}
	sigNext = (sigEObs * eObs) / (nd1 * vOut)
	return sigNext, vOut
}

// SolvePrecomp runs KMV fixed-point iteration up to maxIter using precomputed df = exp(-rT), sqrtT.
// Internally normalizes by D (u = V/D, eNorm = E/D, df = exp(-rT)) for exact scale invariance.
func SolvePrecomp(eObs, sigEObs, d, r, t, df, sqrtT float64, maxIter int) Result {
	eNorm := eObs / d
	u := eNorm + df
	target := sigEObs * eNorm
	sigV := target / u
	if sigV < 1e-8 {
		sigV = 1e-8
	}
	var logTarget float64
	hasLogTarget := false

	var prevDiff, lastDiff, lastRatio, fallbackRatio float64
	for iter := 1; iter <= maxIter; iter++ {
		uNew, nd1, d1, logNd1U, usedLog := solveVFast(eNorm, sigV, 0.0, r, t, df, sqrtT, u)
		var sigNext float64
		if usedLog {
			if !hasLogTarget {
				logTarget = math.Log(target)
				hasLogTarget = true
			}
			sigNext = math.Exp(logTarget - logNd1U)
		} else if nd1*uNew <= 0 {
			return Result{Converged: false, Iters: iter, V: uNew * d, SigV: sigV}
		} else {
			sigNext = target / (nd1 * uNew)
		}
		if math.IsNaN(sigNext) || math.IsInf(sigNext, 0) || sigNext <= 0 {
			return Result{Converged: false, Iters: iter, V: uNew * d, SigV: sigV}
		}

		diff := math.Abs(sigNext - sigV)
		if iter >= 2 {
			prevDiff = lastDiff
			if prevDiff > 1e-9 && diff > 1e-10 {
				lastRatio = diff / prevDiff
			} else if prevDiff > 1e-12 && diff > 1e-15 {
				fallbackRatio = diff / prevDiff
			}
		}
		lastDiff = diff
		if diff <= 1e-12 {
			vs := sigNext * sqrtT
			dd := (math.Log(uNew) + (r-0.5*sigNext*sigNext)*t) / vs
			pd := special.NormCDF(-dd)
			obsRatio := lastRatio
			if obsRatio == 0 {
				obsRatio = fallbackRatio
			}
			return Result{
				Converged:      true,
				Iters:          iter,
				V:              uNew * d,
				SigV:           sigNext,
				DD:             dd,
				PD:             pd,
				ContractionObs: obsRatio,
			}
		}

		// 1st-order tangent warm-start predictor for u at sigNext: du/dSig = -u*sqrt(T)*phi(d1)/N(d1)
		uPred := uNew
		if !usedLog && nd1 > 1e-6 && d1 < 8.0 {
			duPred := -(uNew * sqrtT * special.NormPDF(d1) / nd1) * (sigNext - sigV)
			cand := uNew + duPred
			if cand > 0.5*uNew && cand < 1.5*uNew {
				uPred = cand
			}
		} else if usedLog {
			h1 := special.InvMills(d1)
			dLogU := -(sqrtT * h1) * (sigNext - sigV)
			if dLogU > -0.5 && dLogU < 0.5 {
				uPred = uNew * math.Exp(dLogU)
			}
		}
		u = uPred
		sigV = sigNext
	}

	vs := sigV * sqrtT
	dd := (math.Log(u) + (r-0.5*sigV*sigV)*t) / vs
	pd := special.NormCDF(-dd)
	obsRatio := lastRatio
	if obsRatio == 0 {
		obsRatio = fallbackRatio
	}
	return Result{
		Converged:      false,
		Iters:          maxIter,
		V:              u * d,
		SigV:           sigV,
		DD:             dd,
		PD:             pd,
		ContractionObs: obsRatio,
	}
}

// Solve runs the KMV fixed-point iteration up to 1000 iterations (SPEC limit).
func Solve(eObs, sigEObs, d, r, t float64) Result {
	return SolvePrecomp(eObs, sigEObs, d, r, t, math.Exp(-r*t), math.Sqrt(t), 1000)
}

// SolveWithMaxIter runs the KMV fixed-point iteration with a custom iteration budget (for diagnostics).
func SolveWithMaxIter(eObs, sigEObs, d, r, t float64, maxIter int) Result {
	return SolvePrecomp(eObs, sigEObs, d, r, t, math.Exp(-r*t), math.Sqrt(t), maxIter)
}

// ContractionRateAnalytic computes exact analytic |g'(sigStar)| = h(d1)*(h(d1)+d1),
// where h(x) = phi(x)/N(x) is the inverse Mills ratio.
func ContractionRateAnalytic(vStar, sigStar, d, r, t float64) float64 {
	vs := sigStar * math.Sqrt(t)
	d1 := (math.Log(vStar/d) + (r+0.5*sigStar*sigStar)*t) / vs
	h1 := special.InvMills(d1)
	g := h1 * (h1 + d1)
	if g < 0 {
		return -g
	}
	return g
}

// ContractionRateTheory computes exact analytic |g'(sigStar)| along E_obs = BS(V(sigStar), sigStar).
func ContractionRateTheory(sigStar, eObs, sigEObs, d, r, t float64) float64 {
	_ = sigEObs
	dfD := d * math.Exp(-r*t)
	sqrtT := math.Sqrt(t)
	vStar, _, d1, _, _ := solveVFast(eObs, sigStar, math.Log(d), r, t, dfD, sqrtT, eObs+dfD)
	_ = vStar
	h1 := special.InvMills(d1)
	g := h1 * (h1 + d1)
	if g < 0 {
		return -g
	}
	return g
}
