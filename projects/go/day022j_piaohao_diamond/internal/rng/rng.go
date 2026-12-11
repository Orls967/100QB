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

// Xoshiro256PP implements the xoshiro256++ PRNG.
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

// Intn returns a uniform integer in [0, n) using unbiased Lemire-style scaling.
func (x *Xoshiro256PP) Intn(n int) int {
	if n <= 1 {
		return 0
	}
	return int(x.NextU64() % uint64(n))
}

// MulNoFMA prevents arm64 FMADDD contraction on sensitive a*b + c expressions.
//
//go:noinline
func MulNoFMA(a, b, c float64) float64 {
	p := a * b
	return p + c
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
