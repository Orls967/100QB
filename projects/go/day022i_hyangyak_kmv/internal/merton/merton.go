package merton

import (
	"hyangyak/internal/special"
	"math"
)

const invSqrt2 = 1.0 / math.Sqrt2

// Forward computes exact Merton equity value E, equity volatility sigE,
// delta N(d1), distance-to-default d2, and risk-neutral PD = N(-d2).
// Uses scaled erfcx for d1 < -4 to avoid catastrophic cancellation and underflow.
func Forward(v, sigV, d, r, t float64) (e, sigE, nd1, dd, pd float64) {
	sqrtT := math.Sqrt(t)
	vs := sigV * sqrtT
	d1 := (math.Log(v/d) + (r+0.5*sigV*sigV)*t) / vs
	d2 := d1 - vs
	dd = d2
	pd = special.NormCDF(-d2)
	if d1 < -4.0 {
		u1 := special.Erfcx(-d1 * invSqrt2)
		u2 := special.Erfcx(-d2 * invSqrt2)
		du := u1 - u2
		fac := 0.5 * v * math.Exp(-0.5*d1*d1)
		nd1 = 0.5 * math.Exp(-0.5*d1*d1) * u1
		e = fac * du
		if du > 0 {
			sigE = sigV * (u1 / du)
		}
		return e, sigE, nd1, dd, pd
	}
	nd1 = special.NormCDF(d1)
	nd2 := special.NormCDF(d2)
	dfD := d * math.Exp(-r*t)
	e = v*nd1 - dfD*nd2
	if e > 0 {
		sigE = (nd1 * sigV * v) / e
	}
	return e, sigE, nd1, dd, pd
}

// BSCall computes BS call price and delta N(d1) using precomputed dfD = D*exp(-rT) and sqrtT.
func BSCall(v, sigV, d, r, t, dfD, sqrtT float64) (e, nd1 float64) {
	vs := sigV * sqrtT
	d1 := (math.Log(v/d) + (r+0.5*sigV*sigV)*t) / vs
	d2 := d1 - vs
	if d2 > 8.5 {
		return v - dfD, 1.0
	}
	if d1 < -4.0 {
		u1 := special.Erfcx(-d1 * invSqrt2)
		u2 := special.Erfcx(-d2 * invSqrt2)
		expH := 0.5 * math.Exp(-0.5*d1*d1)
		nd1 = expH * u1
		e = v * expH * (u1 - u2)
		return e, nd1
	}
	nd1 = special.NormCDF(d1)
	nd2 := special.NormCDF(d2)
	e = v*nd1 - dfD*nd2
	return e, nd1
}
