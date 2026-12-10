package merton

import (
	"cynefin/internal/kou"
	"cynefin/internal/special"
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
	MuJ    float64
	SigmaJ float64
	T      float64
}

// FromKouMoments matches 1st and 2nd jump moments (hard rule: variance identical, mean differs by -lambda*T*(zeta_K - zeta_M)).
func FromKouMoments(k kou.Params) Params {
	m1, m2, _, _ := k.JumpMoments()
	varJ := math.Max(0.0, m2-m1*m1)
	return Params{
		S0:     k.S0,
		K:      k.K,
		R:      k.R,
		Q:      k.Q,
		Sigma:  k.Sigma,
		Lambda: k.Lambda,
		MuJ:    m1,
		SigmaJ: math.Sqrt(varJ),
		T:      k.T,
	}
}

func (p Params) Zeta() float64 {
	return math.Exp(p.MuJ+0.5*p.SigmaJ*p.SigmaJ) - 1.0
}

func (p Params) Drift() float64 {
	return p.R - p.Q - 0.5*p.Sigma*p.Sigma - p.Lambda*p.Zeta()
}

func (p Params) CharExponent(u complex128) complex128 {
	iu := 1i * u
	mu := complex(p.Drift(), 0)
	sig2 := complex(p.Sigma*p.Sigma, 0)
	mj := complex(p.MuJ, 0)
	sj2 := complex(p.SigmaJ*p.SigmaJ, 0)
	jump := cmplx.Exp(iu*mj-0.5*sj2*u*u) - 1.0
	return iu*mu - 0.5*sig2*u*u + complex(p.Lambda, 0)*jump
}

func (p Params) CharFunc(u complex128) complex128 {
	return cmplx.Exp(complex(p.T, 0) * p.CharExponent(u))
}

func (p Params) Cumulants() (c1, c2, c3, c4, skew, excessKurt float64) {
	m1 := p.MuJ
	s2 := p.SigmaJ * p.SigmaJ
	m2 := m1*m1 + s2
	m3 := m1*m1*m1 + 3.0*m1*s2
	m4 := m1*m1*m1*m1 + 6.0*m1*m1*s2 + 3.0*s2*s2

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

func (p Params) SeriesPrice(isCall bool) (price, tailBound float64) {
	if p.Lambda <= 0.0 {
		if isCall {
			return special.BSCall(p.S0, p.K, p.R, p.Q, p.Sigma, p.T), 0.0
		}
		return special.BSPut(p.S0, p.K, p.R, p.Q, p.Sigma, p.T), 0.0
	}
	lamPrime := p.Lambda * (1.0 + p.Zeta())
	lamT := lamPrime * p.T
	w := math.Exp(-lamT)
	wSum := 0.0
	sum := 0.0
	for n := 0; n < 80; n++ {
		if n > 0 {
			w *= lamT / float64(n)
		}
		wSum += w
		sigmaN := math.Sqrt(p.Sigma*p.Sigma + float64(n)*p.SigmaJ*p.SigmaJ/p.T)
		rN := p.R - p.Lambda*p.Zeta() + float64(n)*(p.MuJ+0.5*p.SigmaJ*p.SigmaJ)/p.T
		var bs float64
		if isCall {
			bs = special.BSCall(p.S0, p.K, rN, p.Q, sigmaN, p.T)
		} else {
			bs = special.BSPut(p.S0, p.K, rN, p.Q, sigmaN, p.T)
		}
		sum += w * bs
		if 1.0-wSum < 1e-14 && n >= 10 {
			break
		}
	}
	return sum, math.Max(0.0, 1.0-wSum)
}
