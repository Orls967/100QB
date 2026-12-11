package rng

import (
	"math"
	"strconv"
)

// SplitMix64 advances state and returns a 64-bit mixed value.
func SplitMix64(state *uint64) uint64 {
	*state += 0x9e3779b97f4a7c15
	z := *state
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb
	return z ^ (z >> 31)
}

// Xoshiro256PP implements the xoshiro256++ PRNG as a value type for zero-alloc hot loops.
type Xoshiro256PP struct {
	s [4]uint64
}

// New creates a Xoshiro256PP seeded via SplitMix64.
func New(seed uint64) Xoshiro256PP {
	st := seed
	return Xoshiro256PP{
		s: [4]uint64{
			SplitMix64(&st),
			SplitMix64(&st),
			SplitMix64(&st),
			SplitMix64(&st),
		},
	}
}

// SeedFrom4 derives an independent stream from (base, setIdx, nuIdx, repIdx).
func SeedFrom4(base uint64, setIdx, nuIdx, repIdx int) Xoshiro256PP {
	st := base ^
		(uint64(setIdx+1) * 0x9e3779b97f4a7c15) ^
		(uint64(nuIdx+1) * 0xbf58476d1ce4e5b9) ^
		(uint64(repIdx+1) * 0x94d049bb133111eb)
	mix := SplitMix64(&st)
	return New(mix)
}

func rotl(x uint64, k int) uint64 {
	return (x << k) | (x >> (64 - k))
}

// NextU64 returns the next uniform 64-bit integer.
func (x *Xoshiro256PP) NextU64() uint64 {
	res := rotl(x.s[0]+x.s[3], 23) + x.s[0]
	t := x.s[1] << 17
	x.s[2] ^= x.s[0]
	x.s[3] ^= x.s[1]
	x.s[1] ^= x.s[2]
	x.s[0] ^= x.s[3]
	x.s[2] ^= t
	x.s[3] = rotl(x.s[3], 45)
	return res
}

// Float64 returns a uniform float64 in [0, 1).
func (x *Xoshiro256PP) Float64() float64 {
	return float64(x.NextU64()>>11) * 0x1.0p-53
}

// NormPair generates two independent standard normal variates via Box-Muller.
func (x *Xoshiro256PP) NormPair() (float64, float64) {
	u1 := 1.0 - x.Float64()
	if u1 < 1e-300 {
		u1 = 1e-300
	}
	u2 := x.Float64()
	r := math.Sqrt(-2.0 * math.Log(u1))
	th := 2.0 * math.Pi * u2
	s, c := math.Sincos(th)
	return r * c, r * s
}

// MulNoFMA prevents arm64 FMADDD contraction on sensitive a*b + c expressions.
//
//go:noinline
func MulNoFMA(a, b, c float64) float64 {
	p := a * b
	return p + c
}

// InvNormCDF computes the standard normal inverse CDF via Acklam + Halley refinement.
func InvNormCDF(p float64) float64 {
	if p <= 0 || p >= 1 || math.IsNaN(p) {
		return math.NaN()
	}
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
	var x float64
	if p < 0.02425 {
		q := math.Sqrt(-2.0 * math.Log(p))
		x = (((((c1*q+c2)*q+c3)*q+c4)*q+c5)*q + c6) / ((((d1*q+d2)*q+d3)*q+d4)*q + 1.0)
	} else if p <= 1.0-0.02425 {
		q := p - 0.5
		r := q * q
		x = (((((a1*r+a2)*r+a3)*r+a4)*r+a5)*r + a6) * q / (((((b1*r+b2)*r+b3)*r+b4)*r+b5)*r + 1.0)
	} else {
		q := math.Sqrt(-2.0 * math.Log(1.0-p))
		x = -(((((c1*q+c2)*q+c3)*q+c4)*q+c5)*q + c6) / ((((d1*q+d2)*q+d3)*q+d4)*q + 1.0)
	}
	e := 0.5*math.Erfc(-x/math.Sqrt2) - p
	u := e * math.Sqrt(2.0*math.Pi) * math.Exp(0.5*x*x)
	return x - u/(1.0+0.5*x*u)
}

// FNVOffset64 is the FNV-1a 64-bit initial offset basis.
const FNVOffset64 uint64 = 14695981039346656037

// FNV1a64 updates an FNV-1a 64-bit hash with b.
func FNV1a64(h uint64, b []byte) uint64 {
	const prime = 1099511628211
	for _, c := range b {
		h ^= uint64(c)
		h *= prime
	}
	return h
}

// FormatFloatDet formats a float64 deterministically for CSV and checksums.
func FormatFloatDet(v float64) string {
	if math.IsNaN(v) {
		return "NaN"
	}
	if math.IsInf(v, 1) {
		return "Inf"
	}
	if math.IsInf(v, -1) {
		return "-Inf"
	}
	if v == 0 {
		return "0"
	}
	return strconv.FormatFloat(v, 'g', 10, 64)
}
