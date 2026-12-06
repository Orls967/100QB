package rng

import (
	"math"
	"math/bits"
)

// SplitMix64 implements the deterministic 64-bit SplitMix64 PRNG.
type SplitMix64 struct {
	state uint64
}

// NewSplitMix64 creates a SplitMix64 seeded with s.
func NewSplitMix64(s uint64) SplitMix64 {
	return SplitMix64{state: s}
}

// Next returns the next 64-bit unsigned integer.
func (sm *SplitMix64) Next() uint64 {
	sm.state += 0x9e3779b97f4a7c15
	z := sm.state
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb
	return z ^ (z >> 31)
}

// Xoshiro256PP implements the deterministic 256-bit xoshiro256++ PRNG.
type Xoshiro256PP struct {
	s [4]uint64
}

// NewXoshiro256PP seeds xoshiro256++ using SplitMix64.
func NewXoshiro256PP(seed uint64) Xoshiro256PP {
	sm := NewSplitMix64(seed)
	var x Xoshiro256PP
	x.s[0] = sm.Next()
	x.s[1] = sm.Next()
	x.s[2] = sm.Next()
	x.s[3] = sm.Next()
	if (x.s[0] | x.s[1] | x.s[2] | x.s[3]) == 0 {
		x.s[0] = 0x9e3779b97f4a7c15
	}
	return x
}

// Next returns the next 64-bit pseudo-random integer.
func (x *Xoshiro256PP) Next() uint64 {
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

// Float64 returns a uniform float64 in [0, 1).
func (x *Xoshiro256PP) Float64() float64 {
	return float64(x.Next()>>11) * (1.0 / 9007199254740992.0)
}

// Intn returns a uniform integer in [0, n) for n > 0.
func (x *Xoshiro256PP) Intn(n int) int {
	if n <= 1 {
		return 0
	}
	return int(x.Next() % uint64(n))
}

// Normal returns an approximate standard normal variate via Box-Muller.
func (x *Xoshiro256PP) Normal() float64 {
	u1 := x.Float64()
	if u1 < 1e-12 {
		u1 = 1e-12
	}
	u2 := x.Float64()
	return math.Sqrt(-2.0*math.Log(u1)) * math.Cos(2.0*math.Pi*u2)
}

// Poisson returns a synthetic Poisson(lambda) draw.
func (x *Xoshiro256PP) Poisson(lambda float64) int64 {
	if lambda <= 0 {
		return 0
	}
	if lambda > 30.0 {
		v := lambda + math.Sqrt(lambda)*x.Normal()
		if v < 0 {
			return 0
		}
		return int64(math.Round(v))
	}
	l := math.Exp(-lambda)
	var k int64
	p := 1.0
	for {
		k++
		p *= x.Float64()
		if p <= l {
			return k - 1
		}
	}
}

// LogNormal returns a log-normal variate with underlying normal mean mu and std sigma.
func (x *Xoshiro256PP) LogNormal(mu, sigma float64) float64 {
	return math.Exp(mu + sigma*x.Normal())
}

// Beta returns a Beta(alpha, beta) variate using Gamma ratio (integer/simple shape).
func (x *Xoshiro256PP) Beta(alpha, beta float64) float64 {
	g1 := x.gammaSimple(alpha)
	g2 := x.gammaSimple(beta)
	sum := g1 + g2
	if sum <= 0 {
		return 0.5
	}
	return g1 / sum
}

func (x *Xoshiro256PP) gammaSimple(shape float64) float64 {
	if shape < 1.0 {
		u := x.Float64()
		if u < 1e-12 {
			u = 1e-12
		}
		return x.gammaSimple(shape+1.0) * math.Pow(u, 1.0/shape)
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
		u := x.Float64()
		if u < 1.0-0.0331*z*z*z*z {
			return d * v
		}
		if math.Log(u) < 0.5*z*z+d*(1.0-v+math.Log(v)) {
			return d * v
		}
	}
}

// Categorical samples an index from unnormalized non-negative weights.
func (x *Xoshiro256PP) Categorical(weights []float64) int {
	total := 0.0
	for _, w := range weights {
		if w > 0 {
			total += w
		}
	}
	if total <= 0 {
		return 0
	}
	r := x.Float64() * total
	acc := 0.0
	for i, w := range weights {
		if w > 0 {
			acc += w
			if r <= acc {
				return i
			}
		}
	}
	return len(weights) - 1
}

// PairHash computes a fast deterministic 64-bit hash for directed pair (i, j) and scenario scID.
func PairHash(scID uint32, i, j uint16) uint64 {
	k := (uint64(scID) << 32) | (uint64(i) << 16) | uint64(j)
	k ^= k >> 33
	k *= 0xff51afd7ed558ccd
	k ^= k >> 33
	k *= 0xc4ceb9fe1a85ec53
	k ^= k >> 33
	return k
}

// MulNoFMA prevents fused multiply-add contraction on a*b in portable hash/audit paths.
//
//go:noinline
func MulNoFMA(a, b float64) float64 {
	return a * b
}

// AddMulNoFMA computes MulNoFMA(a, b) + c without FMA contraction.
//
//go:noinline
func AddMulNoFMA(a, b, c float64) float64 {
	p := MulNoFMA(a, b)
	return p + c
}

// FNV1aUpdate updates an FNV-1a 64-bit hash with raw bytes.
func FNV1aUpdate(h uint64, data []byte) uint64 {
	const prime = 1099511628211
	for _, b := range data {
		h ^= uint64(b)
		h *= prime
	}
	return h
}
