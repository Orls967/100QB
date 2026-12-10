package rng

import "math"

// SplitMix64 seeds Xoshiro256PP deterministically.
type SplitMix64 struct {
	state uint64
}

func NewSplitMix64(seed uint64) *SplitMix64 {
	return &SplitMix64{state: seed}
}

func (s *SplitMix64) Next() uint64 {
	s.state += 0x9e3779b97f4a7c15
	z := s.state
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb
	return z ^ (z >> 31)
}

// Xoshiro256PP is an isolated per-task PRNG (never shared across goroutines).
type Xoshiro256PP struct {
	s        [4]uint64
	hasSpare bool
	spare    float64
}

func NewXoshiro256PP(seed uint64) *Xoshiro256PP {
	sm := NewSplitMix64(seed)
	var x Xoshiro256PP
	for i := 0; i < 4; i++ {
		x.s[i] = sm.Next()
	}
	return &x
}

func rotl(x uint64, k int) uint64 {
	return (x << k) | (x >> (64 - k))
}

func (x *Xoshiro256PP) NextUint64() uint64 {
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

func (x *Xoshiro256PP) NextFloat64() float64 {
	u := x.NextUint64() >> 11
	return (float64(u) + 0.5) * 0x1p-53
}

// NextNormal generates a standard normal variate via Marsaglia polar method.
func (x *Xoshiro256PP) NextNormal() float64 {
	if x.hasSpare {
		x.hasSpare = false
		return x.spare
	}
	for {
		u := 2.0*x.NextFloat64() - 1.0
		v := 2.0*x.NextFloat64() - 1.0
		s := u*u + v*v
		if s >= 1.0 || s <= 0.0 {
			continue
		}
		mul := math.Sqrt(-2.0 * math.Log(s) / s)
		x.spare = v * mul
		x.hasSpare = true
		return u * mul
	}
}

// MulNoFMA prevents arm64 FMADDD contraction on threshold/hash-sensitive floating-point multiplications (GO-05).
//
//go:noinline
func MulNoFMA(a, b float64) float64 {
	return a * b
}

// MulAddNoFMA computes a*b + c without FMA contraction across architectures.
//
//go:noinline
func MulAddNoFMA(a, b, c float64) float64 {
	return MulNoFMA(a, b) + c
}
