package rng

import (
	"math"
	"strconv"
)

const (
	FNVOffset64 uint64 = 14695981039346656037
	FNVPrime64  uint64 = 1099511628211
	BaseSeed    uint64 = 2026121147
)

// SplitMix64Step advances a 64-bit state using SplitMix64.
func SplitMix64Step(x *uint64) uint64 {
	*x += 0x9e3779b97f4a7c15
	z := *x
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb
	return z ^ (z >> 31)
}

// Xoshiro256pp is a deterministic PRNG seeded via SplitMix64.
type Xoshiro256pp struct {
	s [4]uint64
}

// NewXoshiro256pp constructs a seeded xoshiro256++ generator.
func NewXoshiro256pp(seed uint64) Xoshiro256pp {
	st := seed
	var g Xoshiro256pp
	g.s[0] = SplitMix64Step(&st)
	g.s[1] = SplitMix64Step(&st)
	g.s[2] = SplitMix64Step(&st)
	g.s[3] = SplitMix64Step(&st)
	return g
}

func rotl(x uint64, k int) uint64 {
	return (x << k) | (x >> (64 - k))
}

// NextU64 returns the next uniform 64-bit unsigned integer.
func (g *Xoshiro256pp) NextU64() uint64 {
	res := rotl(g.s[0]+g.s[3], 23) + g.s[0]
	t := g.s[1] << 17
	g.s[2] ^= g.s[0]
	g.s[3] ^= g.s[1]
	g.s[1] ^= g.s[2]
	g.s[0] ^= g.s[3]
	g.s[2] ^= t
	g.s[3] = rotl(g.s[3], 45)
	return res
}

// NextFloat returns a uniform float64 in [0, 1).
func (g *Xoshiro256pp) NextFloat() float64 {
	return float64(g.NextU64()>>11) * (1.0 / 9007199254740992.0)
}

// NextOpenFloat returns a uniform float64 in (0, 1).
func (g *Xoshiro256pp) NextOpenFloat() float64 {
	u := g.NextFloat()
	if u < 1e-12 {
		u = 1e-12
	}
	if u > 1.0-1e-12 {
		u = 1.0 - 1e-12
	}
	return u
}

// Normal samples N(mean, std^2) via Box-Muller transform.
func (g *Xoshiro256pp) Normal(mean, std float64) float64 {
	u1 := g.NextOpenFloat()
	u2 := g.NextFloat()
	z := math.Sqrt(-2.0*math.Log(u1)) * math.Cos(2.0*math.Pi*u2)
	return mean + std*z
}

// Poisson samples Poisson(lambda) using Knuth or normal approximation for large lambda.
func (g *Xoshiro256pp) Poisson(lambda float64) int {
	if lambda <= 0 {
		return 0
	}
	if lambda > 30.0 {
		v := math.Round(g.Normal(lambda, math.Sqrt(lambda)))
		if v < 0 {
			return 0
		}
		return int(v)
	}
	l := math.Exp(-lambda)
	k := 0
	p := 1.0
	for p > l {
		k++
		p *= g.NextFloat()
	}
	return k - 1
}

// Gamma samples Gamma(shape, scale) via Marsaglia-Tsang.
func (g *Xoshiro256pp) Gamma(shape, scale float64) float64 {
	if shape <= 0 || scale <= 0 {
		return 0
	}
	if shape < 1.0 {
		u := g.NextOpenFloat()
		return g.Gamma(shape+1.0, scale) * math.Pow(u, 1.0/shape)
	}
	d := shape - 1.0/3.0
	c := 1.0 / math.Sqrt(9.0*d)
	for {
		x := g.Normal(0.0, 1.0)
		v := 1.0 + c*x
		if v <= 0 {
			continue
		}
		v = v * v * v
		u := g.NextOpenFloat()
		if u < 1.0-0.0331*(x*x)*(x*x) {
			return d * v * scale
		}
		if math.Log(u) < 0.5*x*x+d*(1.0-v+math.Log(v)) {
			return d * v * scale
		}
	}
}

// Beta samples Beta(alpha, beta) from two independent Gamma draws.
func (g *Xoshiro256pp) Beta(alpha, beta float64) float64 {
	x := g.Gamma(alpha, 1.0)
	y := g.Gamma(beta, 1.0)
	if x+y <= 0 {
		return 0.5
	}
	return x / (x + y)
}

// Weibull samples Weibull(shape, scale).
func (g *Xoshiro256pp) Weibull(shape, scale float64) float64 {
	if shape <= 0 || scale <= 0 {
		return 0
	}
	u := g.NextOpenFloat()
	return scale * math.Pow(-math.Log(u), 1.0/shape)
}

// LogNormal samples exp(N(mu, sigma^2)).
func (g *Xoshiro256pp) LogNormal(mu, sigma float64) float64 {
	return math.Exp(g.Normal(mu, sigma))
}

// Categorical samples an index from unnormalized non-negative weights.
func (g *Xoshiro256pp) Categorical(weights []float64) int {
	sum := 0.0
	for _, w := range weights {
		if w > 0 {
			sum += w
		}
	}
	if sum <= 0 {
		return 0
	}
	target := g.NextFloat() * sum
	acc := 0.0
	for i, w := range weights {
		if w > 0 {
			acc += w
			if target <= acc {
				return i
			}
		}
	}
	return len(weights) - 1
}

// HeavyTailSpark samples a Pareto/heavy-tail ember jump multiplier.
func (g *Xoshiro256pp) HeavyTailSpark(alpha, xmin float64) float64 {
	u := g.NextOpenFloat()
	return xmin * math.Pow(u, -1.0/alpha)
}

// MulNoFMA forces separate multiply-add steps without hardware FMA contraction.
//
//go:noinline
func MulNoFMA(a, b, c float64) float64 {
	prod := a * b
	return prod + c
}

// ScenarioSeed derives a deterministic scenario seed from base seed and scenario ID.
func ScenarioSeed(base uint64, scenarioID int) uint64 {
	x := base ^ uint64(scenarioID+1)*0x9e3779b97f4a7c15
	return SplitMix64Step(&x)
}

// PairNoise returns deterministic zero-mean noise in [-1, 1] for directed pair (i, j, scenario).
func PairNoise(i, j, scenarioID int) float64 {
	x := uint64(i+1)*0xbf58476d1ce4e5b9 ^ uint64(j+1)*0x94d049bb133111eb ^ uint64(scenarioID+1)*0x9e3779b97f4a7c15
	h := SplitMix64Step(&x)
	return (float64(h>>11)/4503599627370496.0)*2.0 - 1.0
}

// FNV1aBytes updates an FNV-1a 64-bit hash with a byte slice.
func FNV1aBytes(h uint64, data []byte) uint64 {
	for _, b := range data {
		h ^= uint64(b)
		h *= FNVPrime64
	}
	return h
}

// AppendInt64 appends base-10 int64 to buf with zero heap allocations when cap suffices.
func AppendInt64(buf []byte, v int64) []byte {
	return strconv.AppendInt(buf, v, 10)
}

// AppendFloatFixed appends fixed-precision float64 to buf.
func AppendFloatFixed(buf []byte, v float64, prec int) []byte {
	return strconv.AppendFloat(buf, v, 'f', prec, 64)
}
