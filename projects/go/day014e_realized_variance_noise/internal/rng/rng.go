package rng

import "math"

// SplitMix64 is a deterministic 64-bit mixing PRNG.
type SplitMix64 struct {
	state uint64
}

func NewSplitMix64(seed uint64) *SplitMix64 {
	return &SplitMix64{state: seed}
}

func (s *SplitMix64) NextU64() uint64 {
	s.state += 0x9e3779b97f4a7c15
	z := s.state
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb
	return z ^ (z >> 31)
}

// Xoshiro256Pp is a 256-bit state PRNG seeded from SplitMix64.
type Xoshiro256Pp struct {
	s            [4]uint64
	hasCached    bool
	cachedNormal float64
}

func NewXoshiro256Pp(seed uint64) *Xoshiro256Pp {
	sm := NewSplitMix64(seed)
	return &Xoshiro256Pp{
		s: [4]uint64{sm.NextU64(), sm.NextU64(), sm.NextU64(), sm.NextU64()},
	}
}

func rotl(x uint64, k int) uint64 {
	return (x << k) | (x >> (64 - k))
}

func (x *Xoshiro256Pp) NextU64() uint64 {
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

// NextFloat64Open returns a uniform variate in (0, 1), strictly avoiding 0 and 1.
func (x *Xoshiro256Pp) NextFloat64Open() float64 {
	const scale = 1.0 / float64(uint64(1)<<53)
	u := float64(x.NextU64()>>11) * scale
	if u <= 0.0 {
		return 0.5 * scale
	}
	if u >= 1.0 {
		return 1.0 - 0.5*scale
	}
	return u
}

// NextNormal returns a standard normal N(0,1) variate via Box-Muller.
func (x *Xoshiro256Pp) NextNormal() float64 {
	if x.hasCached {
		x.hasCached = false
		return x.cachedNormal
	}
	u1 := x.NextFloat64Open()
	u2 := x.NextFloat64Open()
	r := math.Sqrt(-2.0 * math.Log(u1))
	theta := 2.0 * math.Pi * u2
	z0 := r * math.Cos(theta)
	z1 := r * math.Sin(theta)
	x.cachedNormal = z1
	x.hasCached = true
	return z0
}

// NextPoisson returns an exact Poisson(mean) variate using Knuth's algorithm.
func (x *Xoshiro256Pp) NextPoisson(mean float64) int {
	if mean <= 0.0 {
		return 0
	}
	l := math.Exp(-mean)
	k := 0
	p := 1.0
	for {
		k++
		p *= x.NextFloat64Open()
		if p <= l {
			return k - 1
		}
	}
}

// PathSeed derives a deterministic per-path seed independent of worker count.
func PathSeed(baseSeed, scenarioTag uint64, pathIdx int) uint64 {
	sm := NewSplitMix64(baseSeed ^ (scenarioTag * 0x9e3779b97f4a7c15) ^ (uint64(pathIdx) * 0xbf58476d1ce4e5b9))
	return sm.NextU64()
}

// FNV1aBytes computes the 64-bit FNV-1a checksum of a byte slice.
func FNV1aBytes(b []byte) uint64 {
	var h uint64 = 0xcbf29ce484222325
	for _, v := range b {
		h ^= uint64(v)
		h *= 0x0100000001b3
	}
	return h
}
