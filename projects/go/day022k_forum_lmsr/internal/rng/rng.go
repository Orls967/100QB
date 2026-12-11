package rng

import (
	"math"
	"math/bits"
	"strconv"
)

const (
	FNVOffset64 uint64 = 14695981039346656037
	FNVPrime64  uint64 = 1099511628211
)

// SplitMix64 advances a 64-bit state and returns a well-mixed uint64.
func SplitMix64(state *uint64) uint64 {
	*state += 0x9e3779b97f4a7c15
	z := *state
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb
	return z ^ (z >> 31)
}

// Xoshiro256PP is a deterministic per-stream PRNG seeded by SplitMix64.
type Xoshiro256PP struct {
	s [4]uint64
}

// New creates a Xoshiro256PP stream from a 64-bit seed.
func New(seed uint64) *Xoshiro256PP {
	st := seed
	var r Xoshiro256PP
	r.s[0] = SplitMix64(&st)
	r.s[1] = SplitMix64(&st)
	r.s[2] = SplitMix64(&st)
	r.s[3] = SplitMix64(&st)
	return &r
}

// SeedFrom3 derives an isolated PRNG stream from (baseSeed, groupIdx, pathIdx).
func SeedFrom3(baseSeed uint64, a, b int) *Xoshiro256PP {
	st := baseSeed ^ (uint64(a)*0x9e3779b97f4a7c15 + 0x517cc1b727220a95)
	st = SplitMix64(&st) ^ (uint64(b)*0xbf58476d1ce4e5b9 + 0x94d049bb133111eb)
	return New(SplitMix64(&st))
}

// NextU64 returns the next 64-bit pseudorandom word.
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

// Float64 returns a uniform float64 in (0, 1) with 53-bit resolution.
func (r *Xoshiro256PP) Float64() float64 {
	u := float64(r.NextU64()>>11) * (1.0 / 9007199254740992.0)
	if u <= 0.0 {
		return 1e-16
	}
	if u >= 1.0 {
		return 1.0 - 1e-16
	}
	return u
}

// NormPair returns two independent N(0, 1) variates via Box-Muller.
func (r *Xoshiro256PP) NormPair() (float64, float64) {
	u1 := r.Float64()
	u2 := r.Float64()
	rad := math.Sqrt(-2.0 * math.Log(u1))
	th := 2.0 * math.Pi * u2
	return rad * math.Cos(th), rad * math.Sin(th)
}

// MulNoFMA prevents arm64 FMADDD contraction on threshold/hash-sensitive a*b + c expressions.
//
//go:noinline
func MulNoFMA(a, b, c float64) float64 {
	prod := mulOnly(a, b)
	return addOnly(prod, c)
}

//go:noinline
func mulOnly(a, b float64) float64 { return a * b }

//go:noinline
func addOnly(a, b float64) float64 { return a + b }

// InvNormCDF computes the standard normal quantile via Acklam approximation + Halley refinement.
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
	invSqrt2 := 1.0 / math.Sqrt2
	invSqrt2Pi := 1.0 / math.Sqrt(2.0*math.Pi)
	for i := 0; i < 2; i++ {
		cdf := 0.5 * math.Erfc(-x*invSqrt2)
		pdf := invSqrt2Pi * math.Exp(-0.5*x*x)
		u := (cdf - p) / pdf
		x -= u / (1.0 + 0.5*x*u)
	}
	return x
}

// FNV1a64 updates a 64-bit FNV-1a hash with raw bytes.
func FNV1a64(h uint64, data []byte) uint64 {
	for _, b := range data {
		h ^= uint64(b)
		h *= FNVPrime64
	}
	return h
}

// AppendFloatDet appends a deterministic 9-decimal scientific/fixed representation to dst.
func AppendFloatDet(dst []byte, v float64) []byte {
	if math.IsNaN(v) {
		return append(dst, "NaN"...)
	}
	if math.IsInf(v, 1) {
		return append(dst, "+Inf"...)
	}
	if math.IsInf(v, -1) {
		return append(dst, "-Inf"...)
	}
	if v == 0 {
		return append(dst, "0.000000000e+00"...)
	}
	return strconv.AppendFloat(dst, v, 'e', 9, 64)
}

// FormatFloatDet formats v deterministically using AppendFloatDet.
func FormatFloatDet(v float64) string {
	var buf [32]byte
	return string(AppendFloatDet(buf[:0], v))
}
