package rng

import (
	"fmt"
	"math"
	"math/bits"
)

const (
	// FNV1aOffsetBasis is the standard 64-bit FNV-1a offset basis.
	FNV1aOffsetBasis uint64 = 14695981039346656037
	// FNV1aPrime is the standard 64-bit FNV-1a prime.
	FNV1aPrime uint64 = 1099511628211
)

// FNV1a computes streaming 64-bit FNV-1a hashes over raw bytes.
type FNV1a struct {
	state uint64
}

// NewFNV1a initializes a 64-bit FNV-1a hasher.
func NewFNV1a() FNV1a {
	return FNV1a{state: FNV1aOffsetBasis}
}

// WriteBytes folds a byte slice into the FNV-1a state.
func (f *FNV1a) WriteBytes(b []byte) {
	h := f.state
	for _, c := range b {
		h ^= uint64(c)
		h *= FNV1aPrime
	}
	f.state = h
}

// WriteString folds a string into the FNV-1a state.
func (f *FNV1a) WriteString(s string) {
	h := f.state
	for i := 0; i < len(s); i++ {
		h ^= uint64(s[i])
		h *= FNV1aPrime
	}
	f.state = h
}

// Sum64 returns the 64-bit FNV-1a digest.
func (f FNV1a) Sum64() uint64 {
	return f.state
}

// Hex returns the lowercase 16-char hex digest.
func (f FNV1a) Hex() string {
	return fmt.Sprintf("%016x", f.state)
}

// HashBytes returns the 64-bit FNV-1a digest of a byte slice.
func HashBytes(b []byte) uint64 {
	h := NewFNV1a()
	h.WriteBytes(b)
	return h.Sum64()
}

// MulNoFMA computes a*b + c without fused multiply-add contraction on arm64.
//
//go:noinline
func MulNoFMA(a, b, c float64) float64 {
	prod := a * b
	return prod + c
}

// SplitMix64Step advances a 64-bit SplitMix64 state and returns the mixed value.
func SplitMix64Step(state *uint64) uint64 {
	*state += 0x9e3779b97f4a7c15
	z := *state
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb
	return z ^ (z >> 31)
}

// SplitMix64Hash hashes a single uint64 deterministically.
func SplitMix64Hash(x uint64) uint64 {
	s := x
	return SplitMix64Step(&s)
}

// PairNoise returns deterministic signed noise in [-1, 1] for directed pair (i, j) and scenario.
func PairNoise(i, j, scenario uint64) float64 {
	key := (i+1)*0x9e3779b97f4a7c15 ^ (j+1)*0xbf58476d1ce4e5b9 ^ (scenario+1)*0x94d049bb133111eb
	h := SplitMix64Hash(key)
	u := float64(h>>11) * (1.0 / 9007199254740992.0)
	return MulNoFMA(u, 2.0, -1.0)
}

// Xoshiro256pp is a per-scenario/per-worker deterministic PRNG.
type Xoshiro256pp struct {
	s [4]uint64
}

// NewXoshiro256pp seeds a xoshiro256++ generator using SplitMix64.
func NewXoshiro256pp(seed uint64) Xoshiro256pp {
	sm := seed ^ 0x6c8e9cf570932bd5
	var g Xoshiro256pp
	g.s[0] = SplitMix64Step(&sm)
	g.s[1] = SplitMix64Step(&sm)
	g.s[2] = SplitMix64Step(&sm)
	g.s[3] = SplitMix64Step(&sm)
	if (g.s[0] | g.s[1] | g.s[2] | g.s[3]) == 0 {
		g.s[0] = 0x9e3779b97f4a7c15
	}
	return g
}

// NextU64 returns the next 64-bit unsigned integer.
func (g *Xoshiro256pp) NextU64() uint64 {
	res := bits.RotateLeft64(g.s[0]+g.s[3], 23) + g.s[0]
	t := g.s[1] << 17
	g.s[2] ^= g.s[0]
	g.s[3] ^= g.s[1]
	g.s[1] ^= g.s[2]
	g.s[0] ^= g.s[3]
	g.s[2] ^= t
	g.s[3] = bits.RotateLeft64(g.s[3], 45)
	return res
}

// NextFloat64 returns a uniform float64 in [0, 1).
func (g *Xoshiro256pp) NextFloat64() float64 {
	return float64(g.NextU64()>>11) * (1.0 / 9007199254740992.0)
}

// NextNormal returns a standard normal variate via Box-Muller transform.
func (g *Xoshiro256pp) NextNormal() float64 {
	u1 := g.NextFloat64()
	if u1 < 1e-12 {
		u1 = 1e-12
	}
	u2 := g.NextFloat64()
	return math.Sqrt(-2.0*math.Log(u1)) * math.Cos(2.0*math.Pi*u2)
}

// NextLogNormal returns exp(mu + sigma * Z).
func (g *Xoshiro256pp) NextLogNormal(mu, sigma float64) float64 {
	z := g.NextNormal()
	return math.Exp(MulNoFMA(sigma, z, mu))
}

// NextWeibull returns a Weibull(shape, scale) variate for perishable shelf-life modeling.
func (g *Xoshiro256pp) NextWeibull(shape, scale float64) float64 {
	u := g.NextFloat64()
	if u < 1e-12 {
		u = 1e-12
	}
	if shape <= 0 {
		shape = 1.0
	}
	return scale * math.Pow(-math.Log(1.0-u), 1.0/shape)
}

// NextPoisson returns a Poisson(lambda) variate.
func (g *Xoshiro256pp) NextPoisson(lambda float64) int {
	if lambda <= 0 {
		return 0
	}
	if lambda > 30.0 {
		z := g.NextNormal()
		v := math.Round(MulNoFMA(math.Sqrt(lambda), z, lambda))
		if v < 0 {
			return 0
		}
		return int(v)
	}
	limit := math.Exp(-lambda)
	k := 0
	p := 1.0
	for p > limit {
		k++
		p *= g.NextFloat64()
	}
	return k - 1
}

// NextZeroInflatedPoisson returns 0 with probability zeroProb, else Poisson(lambda).
func (g *Xoshiro256pp) NextZeroInflatedPoisson(zeroProb, lambda float64) int {
	if g.NextFloat64() < zeroProb {
		return 0
	}
	return g.NextPoisson(lambda)
}

// NextGamma returns a Gamma(alpha, 1) variate using Marsaglia-Tsang.
func (g *Xoshiro256pp) NextGamma(alpha float64) float64 {
	if alpha <= 0 {
		return 0
	}
	if alpha < 1.0 {
		u := g.NextFloat64()
		if u < 1e-12 {
			u = 1e-12
		}
		return g.NextGamma(alpha+1.0) * math.Pow(u, 1.0/alpha)
	}
	d := alpha - 1.0/3.0
	c := 1.0 / math.Sqrt(9.0*d)
	for {
		x := g.NextNormal()
		v := 1.0 + c*x
		if v <= 0 {
			continue
		}
		v = v * v * v
		u := g.NextFloat64()
		if u < 1.0-0.0331*(x*x)*(x*x) {
			return d * v
		}
		if math.Log(u) < 0.5*x*x+d*(1.0-v+math.Log(v)) {
			return d * v
		}
	}
}

// NextBeta returns a Beta(alpha, beta) variate in [0, 1].
func (g *Xoshiro256pp) NextBeta(alpha, beta float64) float64 {
	x := g.NextGamma(alpha)
	y := g.NextGamma(beta)
	if x+y <= 0 {
		return 0.5
	}
	return x / (x + y)
}

// NextCategorical returns an index in [0, len(probs)-1] sampled from probs.
func (g *Xoshiro256pp) NextCategorical(probs []float64) int {
	u := g.NextFloat64()
	cum := 0.0
	for i, p := range probs {
		cum += p
		if u <= cum {
			return i
		}
	}
	return len(probs) - 1
}
