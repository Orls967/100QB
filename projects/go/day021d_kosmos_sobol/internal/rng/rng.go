package rng

// SplitMix64 is a 64-bit mixing generator used to seed Xoshiro256PP and initial Sobol direction numbers.
type SplitMix64 struct {
	state uint64
}

// NewSplitMix64 creates a SplitMix64 instance with the given seed.
func NewSplitMix64(seed uint64) *SplitMix64 {
	return &SplitMix64{state: seed}
}

// Next returns the next pseudorandom uint64.
func (s *SplitMix64) Next() uint64 {
	s.state += 0x9e3779b97f4a7c15
	z := s.state
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb
	return z ^ (z >> 31)
}

// Xoshiro256PP implements the xoshiro256++ PRNG (per-path / per-worker, never shared across goroutines).
type Xoshiro256PP struct {
	s [4]uint64
}

// NewXoshiro256PP seeds a Xoshiro256PP generator using SplitMix64.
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

// NextUint64 returns the next 64-bit unsigned integer.
func (x *Xoshiro256PP) NextUint64() uint64 {
	result := rotl(x.s[0]+x.s[3], 23) + x.s[0]
	t := x.s[1] << 17

	x.s[2] ^= x.s[0]
	x.s[3] ^= x.s[1]
	x.s[1] ^= x.s[2]
	x.s[0] ^= x.s[3]

	x.s[2] ^= t
	x.s[3] = rotl(x.s[3], 45)
	return result
}

// NextFloat64 returns a uniform float64 in (0, 1) with 53-bit precision (midpoint-shifted to avoid exact 0).
func (x *Xoshiro256PP) NextFloat64() float64 {
	u := x.NextUint64() >> 11
	return (float64(u) + 0.5) * 0x1p-53
}

// MulNoFMA prevents arm64 FMADDD contraction on threshold/hash-sensitive floating-point multiplications.
//
//go:noinline
func MulNoFMA(a, b float64) float64 {
	return a * b
}

// MulAddNoFMA computes a*b + c without FMA contraction across platforms.
//
//go:noinline
func MulAddNoFMA(a, b, c float64) float64 {
	p := MulNoFMA(a, b)
	return p + c
}
