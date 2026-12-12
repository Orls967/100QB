package rng

import (
	"math"
	"math/bits"
	"strconv"
)

// SplitMix64 generates 64-bit mixing words used to seed xoshiro256++ streams.
type SplitMix64 struct {
	state uint64
}

// NewSplitMix64 returns a SplitMix64 generator initialized with seed.
func NewSplitMix64(seed uint64) *SplitMix64 {
	return &SplitMix64{state: seed}
}

// Next advances the SplitMix64 state and returns the next 64-bit unsigned integer.
func (s *SplitMix64) Next() uint64 {
	s.state += 0x9e3779b97f4a7c15
	z := s.state
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb
	return z ^ (z >> 31)
}

// Xoshiro256PP implements the xoshiro256++ PRNG with polar normal state.
type Xoshiro256PP struct {
	s        [4]uint64
	hasSpare bool
	spare    float64
}

// NewXoshiro256PP seeds a xoshiro256++ stream from a 64-bit seed via SplitMix64.
func NewXoshiro256PP(seed uint64) *Xoshiro256PP {
	sm := NewSplitMix64(seed)
	return &Xoshiro256PP{
		s: [4]uint64{sm.Next(), sm.Next(), sm.Next(), sm.Next()},
	}
}

// Next returns the next uniformly distributed uint64 word.
func (x *Xoshiro256PP) Next() uint64 {
	res := bits.RotateLeft64(x.s[0]+x.s[3], 23) + x.s[0]
	t := x.s[1] << 17
	x.s[2] ^= x.s[0]
	x.s[3] ^= x.s[1]
	x.s[1] ^= x.s[2]
	x.s[0] ^= x.s[3]
	x.s[2] ^= t
	x.s[3] = bits.RotateLeft64(x.s[3], 45)
	return res
}

// UnitOpen returns a uniform float64 strictly inside (0, 1).
func (x *Xoshiro256PP) UnitOpen() float64 {
	const scale = 1.0 / float64(uint64(1)<<53)
	return (float64(x.Next()>>11) + 0.5) * scale
}

// NormPair returns two independent standard normal N(0, 1) variates via Marsaglia polar method.
func (x *Xoshiro256PP) NormPair() (float64, float64) {
	for {
		u := 2.0*x.UnitOpen() - 1.0
		v := 2.0*x.UnitOpen() - 1.0
		s := u*u + v*v
		if s > 0.0 && s < 1.0 {
			m := math.Sqrt(-2.0 * math.Log(s) / s)
			return u * m, v * m
		}
	}
}

// NormFloat64 returns one standard normal N(0, 1) variate using Marsaglia polar method.
func (x *Xoshiro256PP) NormFloat64() float64 {
	if x.hasSpare {
		x.hasSpare = false
		return x.spare
	}
	z1, z2 := x.NormPair()
	x.spare = z2
	x.hasSpare = true
	return z1
}

// mulOnly prevents Go arm64 from contracting a*b with an outer addition into FMADDD (GO-05).
//
//go:noinline
func mulOnly(a, b float64) float64 {
	return a * b
}

// MulNoFMA computes a*b + c without fused multiply-add contraction on arm64 (GO-05).
//
//go:noinline
func MulNoFMA(a, b, c float64) float64 {
	return mulOnly(a, b) + c
}

// FormatFloat formats a float64 deterministically for canonical hashing and CSV output.
func FormatFloat(v float64) string {
	if v == 0 {
		return "0"
	}
	return strconv.FormatFloat(v, 'g', 12, 64)
}

// AppendFloat appends the deterministic canonical float representation to dst without heap allocation.
func AppendFloat(dst []byte, v float64) []byte {
	if v == 0 {
		return append(dst, '0')
	}
	return strconv.AppendFloat(dst, v, 'g', 12, 64)
}

// InvNormCDF computes the standard normal quantile Phi^{-1}(p) for p in (0, 1) using
// Acklam's rational approximation refined by one Halley step.
func InvNormCDF(p float64) float64 {
	const (
		a1 = -3.969683028665376e+01
		a2 = 2.209460984245205e+02
		a3 = -2.759285104469687e+02
		a4 = 1.383577518672690e+02
		a5 = -3.066479806614716e+01
		a6 = 2.506628277459239e+00

		b1 = -5.447609879822406e+01
		b2 = 1.615858368580409e+02
		b3 = -1.556989798598866e+02
		b4 = 6.680131188771972e+01
		b5 = -1.328068155288572e+01

		c1 = -7.784894002430293e-03
		c2 = -3.223964580411365e-01
		c3 = -2.400758277161838e+00
		c4 = -2.549732539343734e+00
		c5 = 4.374664141464968e+00
		c6 = 2.938163982698783e+00

		d1 = 7.784695709041462e-03
		d2 = 3.224671290700398e-01
		d3 = 2.445134137142996e+00
		d4 = 3.754408661907416e+00
	)
	const pLow = 0.02425
	const pHigh = 1.0 - pLow
	var x float64
	switch {
	case p < pLow:
		q := math.Sqrt(-2.0 * math.Log(p))
		x = (((((c1*q+c2)*q+c3)*q+c4)*q+c5)*q + c6) / ((((d1*q+d2)*q+d3)*q+d4)*q + 1.0)
	case p <= pHigh:
		q := p - 0.5
		r := q * q
		x = (((((a1*r+a2)*r+a3)*r+a4)*r+a5)*r + a6) * q / (((((b1*r+b2)*r+b3)*r+b4)*r+b5)*r + 1.0)
	default:
		q := math.Sqrt(-2.0 * math.Log(1.0-p))
		x = -(((((c1*q+c2)*q+c3)*q+c4)*q+c5)*q + c6) / ((((d1*q+d2)*q+d3)*q+d4)*q + 1.0)
	}
	e := 0.5*math.Erfc(-x/math.Sqrt2) - p
	u := e * math.Sqrt(2.0*math.Pi) * math.Exp(0.5*x*x)
	return x - u/(1.0+0.5*x*u)
}
