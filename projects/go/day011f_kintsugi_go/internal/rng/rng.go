package rng

import "math/bits"

const (
	FnvOffset64 uint64 = 14695981039346656037
	FnvPrime64  uint64 = 1099511628211
)

// Xoshiro256 implements SplitMix64-seeded xoshiro256++ PRNG.
type Xoshiro256 struct {
	s [4]uint64
}

func SplitMix64Next(state *uint64) uint64 {
	*state += 0x9E3779B97F4A7C15
	z := *state
	z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9
	z = (z ^ (z >> 27)) * 0x94D049BB133111EB
	return z ^ (z >> 31)
}

func NewXoshiro256(seed uint64) Xoshiro256 {
	sm := seed
	return Xoshiro256{
		s: [4]uint64{
			SplitMix64Next(&sm),
			SplitMix64Next(&sm),
			SplitMix64Next(&sm),
			SplitMix64Next(&sm),
		},
	}
}

func (x *Xoshiro256) Next() uint64 {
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

func (x *Xoshiro256) RangeInt32(lo, hi int32) int32 {
	if hi <= lo {
		return lo
	}
	span := uint64(hi - lo + 1)
	return lo + int32(x.Next()%span)
}

func DeriveScenarioSeed(master uint64, scID uint32) uint64 {
	x := master ^ (uint64(scID+1) * 0xD6E8FEB86659FD93)
	return SplitMix64Next(&x)
}

func DeriveEntitySeed(master uint64, entID uint32) uint64 {
	x := master ^ (uint64(entID+101) * 0xA5A3564E27F8862D)
	return SplitMix64Next(&x)
}

func Fnv1aBytes(data []byte, h uint64) uint64 {
	for _, b := range data {
		h ^= uint64(b)
		h *= FnvPrime64
	}
	return h
}

// MulNoFMA prevents arm64 FMA contraction by forcing explicit float64 conversion.
func MulNoFMA(a, b float64) float64 {
	return float64(a * b)
}
