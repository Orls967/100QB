package rng

import (
	"math"
	"math/bits"
)

const (
	FnvOffset64 uint64 = 14695981039346656037
	FnvPrime64  uint64 = 1099511628211
)

// Xoshiro256 implements SplitMix64-seeded xoshiro256++ PRNG per scenario/worker.
type Xoshiro256 struct {
	s      [4]uint64
	hasZ   bool
	spareZ float64
}

// SplitMix64Next advances a SplitMix64 state and returns a 64-bit value.
func SplitMix64Next(state *uint64) uint64 {
	*state += 0x9E3779B97F4A7C15
	z := *state
	z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9
	z = (z ^ (z >> 27)) * 0x94D049BB133111EB
	return z ^ (z >> 31)
}

// NewXoshiro256 seeds xoshiro256++ from a 64-bit seed via SplitMix64.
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

// Next returns the next uniformly distributed uint64.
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

// NextFloat64 returns a uniform float64 in [0, 1).
func (x *Xoshiro256) NextFloat64() float64 {
	return float64(x.Next()>>11) * 0x1.0p-53
}

// RangeInt32 returns a uniform int32 in [lo, hi].
func (x *Xoshiro256) RangeInt32(lo, hi int32) int32 {
	if hi <= lo {
		return lo
	}
	span := uint64(hi - lo + 1)
	return lo + int32(x.Next()%span)
}

// Normal returns a standard normal variate using Box-Muller.
func (x *Xoshiro256) Normal() float64 {
	if x.hasZ {
		x.hasZ = false
		return x.spareZ
	}
	u1 := x.NextFloat64()
	if u1 < 1e-12 {
		u1 = 1e-12
	}
	u2 := x.NextFloat64()
	r := math.Sqrt(-2.0 * math.Log(u1))
	theta := 2.0 * math.Pi * u2
	x.spareZ = r * math.Sin(theta)
	x.hasZ = true
	return r * math.Cos(theta)
}

// Poisson returns a Poisson(lambda) draw using Knuth's algorithm for small lambda
// or normal approximation for larger lambda.
func (x *Xoshiro256) Poisson(lambda float64) int {
	if lambda <= 0 {
		return 0
	}
	if lambda > 25.0 {
		v := math.Round(lambda + math.Sqrt(lambda)*x.Normal())
		if v < 0 {
			return 0
		}
		return int(v)
	}
	l := math.Exp(-lambda)
	k := 0
	p := 1.0
	for {
		k++
		p *= x.NextFloat64()
		if p <= l {
			return k - 1
		}
	}
}

// Lognormal returns exp(mu + sigma * Z).
func (x *Xoshiro256) Lognormal(mu, sigma float64) float64 {
	return math.Exp(mu + sigma*x.Normal())
}

// Gamma returns a Gamma(shape, scale) variate for shape >= 1 via Marsaglia-Tsang.
func (x *Xoshiro256) Gamma(shape, scale float64) float64 {
	if shape < 1.0 {
		u := x.NextFloat64()
		if u < 1e-12 {
			u = 1e-12
		}
		return x.Gamma(shape+1.0, scale) * math.Pow(u, 1.0/shape)
	}
	d := shape - 1.0/3.0
	c := 1.0 / math.Sqrt(9.0*d)
	for {
		z := x.Normal()
		v := 1.0 + c*z
		if v <= 0 {
			continue
		}
		v = v * v * v
		u := x.NextFloat64()
		if u < 1.0-0.0331*(z*z)*(z*z) {
			return d * v * scale
		}
		if math.Log(u) < 0.5*z*z+d*(1.0-v+math.Log(v)) {
			return d * v * scale
		}
	}
}

// DeriveScenarioSeed derives a deterministic scenario seed.
func DeriveScenarioSeed(master uint64, scID uint32) uint64 {
	x := master ^ (uint64(scID+1) * 0xD6E8FEB86659FD93)
	return SplitMix64Next(&x)
}

// DeriveEntitySeed derives a deterministic entity seed.
func DeriveEntitySeed(master uint64, entID uint32) uint64 {
	x := master ^ (uint64(entID+101) * 0xA5A3564E27F8862D)
	return SplitMix64Next(&x)
}

// PairHash returns a deterministic 64-bit hash for directed pair (i, j) in scenario scID.
func PairHash(scID uint32, i, j uint16) uint64 {
	x := (uint64(scID+1) * 0x9E3779B97F4A7C15) ^ (uint64(i+1) * 0xBF58476D1CE4E5B9) ^ (uint64(j+1) * 0x94D049BB133111EB)
	return SplitMix64Next(&x)
}

// Fnv1aBytes updates an FNV-1a 64-bit hash with data.
func Fnv1aBytes(data []byte, h uint64) uint64 {
	for _, b := range data {
		h ^= uint64(b)
		h *= FnvPrime64
	}
	return h
}

// MulNoFMA prevents arm64 FMADDD contraction on threshold/hash-path products.
//
//go:noinline
func MulNoFMA(a, b float64) float64 {
	return a * b
}

// MulAddNoFMA computes a*b + c without FMA contraction on arm64.
//
//go:noinline
func MulAddNoFMA(a, b, c float64) float64 {
	prod := MulNoFMA(a, b)
	return prod + c
}
