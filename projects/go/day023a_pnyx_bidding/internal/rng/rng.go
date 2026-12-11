package rng

import (
	"math"
	"math/bits"
	"strconv"
)

// FNV-1a 64-bit constants.
const (
	FNVOffset64 uint64 = 14695981039346656037
	FNVPrime64  uint64 = 1099511628211
)

// SplitMix64 advances a 64-bit seed deterministically.
func SplitMix64(state *uint64) uint64 {
	*state += 0x9e3779b97f4a7c15
	z := *state
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb
	return z ^ (z >> 31)
}

// Xoshiro256PP is a deterministic xoshiro256++ generator seeded via SplitMix64.
type Xoshiro256PP struct {
	s [4]uint64
}

// New initializes Xoshiro256PP from a 64-bit seed.
func New(seed uint64) *Xoshiro256PP {
	st := seed
	var r Xoshiro256PP
	r.s[0] = SplitMix64(&st)
	r.s[1] = SplitMix64(&st)
	r.s[2] = SplitMix64(&st)
	r.s[3] = SplitMix64(&st)
	return &r
}

// SeedFrom3 derives an independent deterministic stream from (seed, a, b).
func SeedFrom3(seed uint64, a, b int) *Xoshiro256PP {
	st := seed ^ (uint64(a+1) * 0x9e3779b97f4a7c15) ^ (uint64(b+1) * 0xbf58476d1ce4e5b9)
	mix := SplitMix64(&st) ^ SplitMix64(&st)
	return New(mix)
}

// NextU64 returns the next pseudorandom uint64.
func (r *Xoshiro256PP) NextU64() uint64 {
	res := bits.RotateLeft64(r.s[0]+r.s[3], 23) + r.s[0]
	t := r.s[1] << 17
	r.s[2] ^= r.s[0]
	r.s[3] ^= r.s[1]
	r.s[1] ^= r.s[2]
	r.s[0] ^= r.s[3]
	r.s[2] ^= t
	r.s[3] = bits.RotateLeft64(r.s[3], 45)
	return res
}

// Float64 returns a uniform float64 in (0, 1) strictly positive to prevent log(0).
func (r *Xoshiro256PP) Float64() float64 {
	const scale = 1.0 / (1 << 53)
	u := float64(r.NextU64()>>11) * scale
	if u <= 0 {
		return 0.5 * scale
	}
	return u
}

// Exp1 returns a standard Exponential(1) variate via -ln(U).
func (r *Xoshiro256PP) Exp1() float64 {
	return -math.Log(r.Float64())
}

// Intn returns a uniform integer in [0, n) using rejection sampling.
func (r *Xoshiro256PP) Intn(n int) int {
	if n <= 1 {
		return 0
	}
	un := uint64(n)
	limit := (^uint64(0) / un) * un
	for {
		v := r.NextU64()
		if v < limit {
			return int(v % un)
		}
	}
}

// MulNoFMA computes a*b + c without fused multiply-add contraction (GO-05).
//
//go:noinline
func MulNoFMA(a, b, c float64) float64 {
	p := a * b
	return p + c
}

// FNV1aUpdate feeds bytes into a running FNV-1a 64-bit hash.
func FNV1aUpdate(h uint64, data []byte) uint64 {
	for _, b := range data {
		h ^= uint64(b)
		h *= FNVPrime64
	}
	return h
}

// FormatFloatDet formats a float64 deterministically for canonical hashing and CSV output.
func FormatFloatDet(buf []byte, v float64) []byte {
	if math.IsNaN(v) {
		return append(buf, "NaN"...)
	}
	if math.IsInf(v, 1) {
		return append(buf, "+Inf"...)
	}
	if math.IsInf(v, -1) {
		return append(buf, "-Inf"...)
	}
	if v == 0 {
		v = 0.0 // canonicalize -0.0 to +0.0
	}
	return strconv.AppendFloat(buf, v, 'e', 9, 64)
}

// InvNormCDF computes the Acklam rational approximation to Phi^{-1}(p) refined with Halley step.
func InvNormCDF(p float64) float64 {
	if p <= 0 || p >= 1 {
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

		pLow  = 0.02425
		pHigh = 1.0 - pLow
	)
	var x float64
	if p < pLow {
		q := math.Sqrt(-2.0 * math.Log(p))
		x = (((((c1*q+c2)*q+c3)*q+c4)*q+c5)*q + c6) / ((((d1*q+d2)*q+d3)*q+d4)*q + 1.0)
	} else if p <= pHigh {
		q := p - 0.5
		r := q * q
		x = (((((a1*r+a2)*r+a3)*r+a4)*r+a5)*r + a6) * q / (((((b1*r+b2)*r+b3)*r+b4)*r+b5)*r + 1.0)
	} else {
		q := math.Sqrt(-2.0 * math.Log(1.0-p))
		x = -(((((c1*q+c2)*q+c3)*q+c4)*q+c5)*q + c6) / ((((d1*q+d2)*q+d3)*q+d4)*q + 1.0)
	}
	// One Halley refinement step for full float64 precision
	e := 0.5*math.Erfc(-x/math.Sqrt2) - p
	u := e * math.Sqrt(2.0*math.Pi) * math.Exp(0.5*x*x)
	x -= u / (1.0 + 0.5*x*u)
	return x
}
