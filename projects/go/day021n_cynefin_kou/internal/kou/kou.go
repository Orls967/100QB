package kou

import (
	"math"
	"math/cmplx"
)

type Params struct {
	S0     float64
	K      float64
	R      float64
	Q      float64
	Sigma  float64
	Lambda float64
	P      float64
	Eta1   float64
	Eta2   float64
	T      float64
}

func NewParams(S0, K, r, q, sigma, lambda, p, eta1, eta2, T float64) Params {
	return Params{S0: S0, K: K, R: r, Q: q, Sigma: sigma, Lambda: lambda, P: p, Eta1: eta1, Eta2: eta2, T: T}
}

func (p Params) Zeta() float64 {
	return p.P*p.Eta1/(p.Eta1-1.0) + (1.0-p.P)*p.Eta2/(p.Eta2+1.0) - 1.0
}

func (p Params) Drift() float64 {
	return p.R - p.Q - 0.5*p.Sigma*p.Sigma - p.Lambda*p.Zeta()
}

func (p Params) CharExponent(u complex128) complex128 {
	iu := 1i * u
	mu := complex(p.Drift(), 0)
	sig2 := complex(p.Sigma*p.Sigma, 0)
	jump := complex(p.P*p.Eta1, 0)/(complex(p.Eta1, 0)-iu) +
		complex((1.0-p.P)*p.Eta2, 0)/(complex(p.Eta2, 0)+iu) - 1.0
	return iu*mu - 0.5*sig2*u*u + complex(p.Lambda, 0)*jump
}

// CharFunc returns phi_T(u) = E[exp(i * u * ln(S_T / S_0))].
func (p Params) CharFunc(u complex128) complex128 {
	return cmplx.Exp(complex(p.T, 0) * p.CharExponent(u))
}

func (p Params) JumpMoments() (m1, m2, m3, m4 float64) {
	e1 := p.Eta1
	e2 := p.Eta2
	m1 = p.P/e1 - (1.0-p.P)/e2
	m2 = 2.0*p.P/(e1*e1) + 2.0*(1.0-p.P)/(e2*e2)
	m3 = 6.0*p.P/(e1*e1*e1) - 6.0*(1.0-p.P)/(e2*e2*e2)
	m4 = 24.0*p.P/(e1*e1*e1*e1) + 24.0*(1.0-p.P)/(e2*e2*e2*e2)
	return
}

func (p Params) Cumulants() (c1, c2, c3, c4, skew, excessKurt float64) {
	m1, m2, m3, m4 := p.JumpMoments()
	c1 = (p.Drift() + p.Lambda*m1) * p.T
	c2 = (p.Sigma*p.Sigma + p.Lambda*m2) * p.T
	c3 = p.Lambda * p.T * m3
	c4 = p.Lambda * p.T * m4
	if c2 > 0 {
		skew = c3 / math.Pow(c2, 1.5)
		excessKurt = c4 / (c2 * c2)
	}
	return
}

// PStarZeroSkew returns p* = eta1^3 / (eta1^3 + eta2^3) where Kou skewness equals zero.
func PStarZeroSkew(eta1, eta2 float64) float64 {
	e1 := eta1 * eta1 * eta1
	e2 := eta2 * eta2 * eta2
	return e1 / (e1 + e2)
}
