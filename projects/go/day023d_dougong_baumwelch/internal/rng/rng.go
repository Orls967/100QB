package rng

import (
	"math"
	"math/bits"
)

// RNG implements SplitMix64 seeding followed by xoshiro256++ (GO-05, GO-06).
type RNG struct {
	s [4]uint64
}

func splitMix64(x *uint64) uint64 {
	*x += 0x9e3779b97f4a7c15
	z := *x
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb
	return z ^ (z >> 31)
}

// New initializes a deterministic xoshiro256++ stream from a 64-bit seed.
func New(seed uint64) *RNG {
	x := seed
	return &RNG{s: [4]uint64{splitMix64(&x), splitMix64(&x), splitMix64(&x), splitMix64(&x)}}
}

// New4 creates a stream derived deterministically from (seed, a, b, c).
func New4(seed uint64, a, b, c int) *RNG {
	x := seed ^ uint64(a)*0x9e3779b97f4a7c15 ^ uint64(b)*0xbf58476d1ce4e5b9 ^ uint64(c)*0x94d049bb133111eb
	return New(splitMix64(&x))
}

// NextU64 returns a uniform 64-bit unsigned integer.
func (r *RNG) NextU64() uint64 {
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

// Float64 returns a uniform float64 in (0, 1).
func (r *RNG) Float64() float64 {
	u := (r.NextU64() >> 11)
	if u == 0 {
		u = 1
	}
	return float64(u) * (1.0 / 9007199254740992.0)
}

// Intn returns a uniform integer in [0, n).
func (r *RNG) Intn(n int) int {
	return int(r.NextU64() % uint64(n))
}

// Exp1 returns an Exponential(1) variate via -ln(U).
func (r *RNG) Exp1() float64 {
	return -math.Log(r.Float64())
}

// SampleDirichlet3 fills dst with a sample from Dirichlet(3, ..., 3).
func (r *RNG) SampleDirichlet3(dst []float64) {
	sum := 0.0
	for i := range dst {
		g := r.Exp1() + r.Exp1() + r.Exp1()
		dst[i] = g
		sum += g
	}
	inv := 1.0 / sum
	for i := range dst {
		dst[i] *= inv
	}
}

// SampleDiscrete draws an index in [0, len(probs)) using categorical probabilities.
func (r *RNG) SampleDiscrete(probs []float64) int {
	u := r.Float64()
	acc := 0.0
	for i := 0; i < len(probs)-1; i++ {
		acc += probs[i]
		if u < acc {
			return i
		}
	}
	return len(probs) - 1
}

// MulNoFMA prevents fused multiply-add contraction on hash/threshold paths.
//
//go:noinline
func MulNoFMA(a, b, c float64) float64 {
	prod := a * b
	return prod + c
}

// InvNormCDF computes the standard normal inverse CDF (Acklam rational approximation).
func InvNormCDF(p float64) float64 {
	if p <= 0.0 || p >= 1.0 {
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
	const pLow = 0.02425
	const pHigh = 1.0 - pLow
	var q, r float64
	if p < pLow {
		q = math.Sqrt(-2.0 * math.Log(p))
		return (((((c1*q+c2)*q+c3)*q+c4)*q+c5)*q + c6) / ((((d1*q+d2)*q+d3)*q+d4)*q + 1.0)
	}
	if p <= pHigh {
		q = p - 0.5
		r = q * q
		return (((((a1*r+a2)*r+a3)*r+a4)*r+a5)*r + a6) * q / (((((b1*r+b2)*r+b3)*r+b4)*r+b5)*r + 1.0)
	}
	q = math.Sqrt(-2.0 * math.Log(1.0-p))
	return -(((((c1*q+c2)*q+c3)*q+c4)*q+c5)*q + c6) / ((((d1*q+d2)*q+d3)*q+d4)*q + 1.0)
}
