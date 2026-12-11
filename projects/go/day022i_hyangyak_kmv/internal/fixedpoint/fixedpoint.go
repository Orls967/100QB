package fixedpoint

import (
	"hyangyak/internal/merton"
	"math"
)

// Result holds the outcome of one KMV fixed-point solve.
type Result struct {
	Converged       bool
	Iters           int
	V               float64
	SigV            float64
	DD              float64
	PD              float64
	ContractionObs  float64
}

// SolveVGivenSigV solves E_obs = BS(V, sigV, D, r, T) for V > 0 via 1D Newton.
func SolveVGivenSigV(eObs, sigV, d, r, t, dfD, sqrtT, vInit float64) (float64, float64) {
	v := vInit
	if v <= 1e-12 {
		v = eObs + dfD
	}
	tol := 1e-13 * eObs
	var bsE, nd1 float64
	for step := 0; step < 100; step++ {
		bsE, nd1 = merton.BSCall(v, sigV, d, r, t, dfD, sqrtT)
		f := bsE - eObs
		if math.Abs(f) <= tol {
			return v, nd1
		}
		if nd1 < 1e-12 {
			if f < 0 {
				v *= 2.0
			} else {
				v *= 0.5
			}
			continue
		}
		vNext := v - f/nd1
		if vNext <= 0 {
			v *= 0.5
		} else {
			v = vNext
		}
	}
	_, nd1 = merton.BSCall(v, sigV, d, r, t, dfD, sqrtT)
	return v, nd1
}

// OneStep evaluates one KMV fixed-point map sigNext = g(sigV).
func OneStep(sigV, eObs, sigEObs, d, r, t, dfD, sqrtT, vInit float64) (sigNext, vOut float64) {
	vOut, nd1 := SolveVGivenSigV(eObs, sigV, d, r, t, dfD, sqrtT, vInit)
	if nd1*vOut <= 0 {
		return sigV, vOut
	}
	sigNext = (sigEObs * eObs) / (nd1 * vOut)
	return sigNext, vOut
}

// Solve runs the KMV fixed-point iteration up to 1000 iterations.
func Solve(eObs, sigEObs, d, r, t float64) Result {
	dfD := d * math.Exp(-r*t)
	sqrtT := math.Sqrt(t)
	v := eObs + dfD
	sigV := (sigEObs * eObs) / v
	if sigV < 1e-8 {
		sigV = 1e-8
	}

	var prevDiff, lastDiff, lastRatio float64
	for iter := 1; iter <= 1000; iter++ {
		sigNext, vNew := OneStep(sigV, eObs, sigEObs, d, r, t, dfD, sqrtT, v)
		v = vNew
		if math.IsNaN(sigNext) || math.IsInf(sigNext, 0) || sigNext <= 0 {
			return Result{Converged: false, Iters: iter, V: v, SigV: sigV}
		}
		diff := math.Abs(sigNext - sigV)
		if iter >= 2 {
			prevDiff = lastDiff
			if prevDiff > 1e-12 && diff > 1e-15 {
				lastRatio = diff / prevDiff
			}
		}
		lastDiff = diff
		if diff <= 1e-12 {
			vs := sigNext * sqrtT
			dd := (math.Log(v/d) + (r-0.5*sigNext*sigNext)*t) / vs
			_, _, _, _, pd := merton.Forward(v, sigNext, d, r, t)
			return Result{
				Converged:      true,
				Iters:          iter,
				V:              v,
				SigV:           sigNext,
				DD:             dd,
				PD:             pd,
				ContractionObs: lastRatio,
			}
		}
		sigV = sigNext
	}
	return Result{Converged: false, Iters: 1000, V: v, SigV: sigV}
}

// ContractionRateTheory computes |g'(sigStar)| via central finite difference.
func ContractionRateTheory(sigStar, eObs, sigEObs, d, r, t float64) float64 {
	dfD := d * math.Exp(-r*t)
	sqrtT := math.Sqrt(t)
	h := 1e-6 * sigStar
	if h < 1e-9 {
		h = 1e-9
	}
	gp, _ := OneStep(sigStar+h, eObs, sigEObs, d, r, t, dfD, sqrtT, eObs+dfD)
	gm, _ := OneStep(sigStar-h, eObs, sigEObs, d, r, t, dfD, sqrtT, eObs+dfD)
	return math.Abs((gp - gm) / (2.0 * h))
}
