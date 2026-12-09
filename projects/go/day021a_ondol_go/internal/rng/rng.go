package rng

import (
	"fmt"
	"math"
	"math/bits"
)

const (
	// FNV1aOffsetBasis is the standard 64-bit FNV-1a offset basis matching C.
	FNV1aOffsetBasis uint64 = 14695981039346656037
	// FNV1aPrime is the standard 64-bit FNV-1a prime matching C.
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
	z := key + 0x9e3779b97f4a7c15
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb
	h := z ^ (z >> 31)
	u := float64(h>>11) * (1.0 / 9007199254740992.0)
	return MulNoFMA(u, 2.0, -1.0)
}

// Xoshiro256pp is a per-scenario/per-worker deterministic PRNG.
type Xoshiro256pp struct {
	s [4]uint64
}

// NewXoshiro256pp seeds a xoshiro256++ generator using SplitMix64.
func NewXoshiro256pp(seed uint64) Xoshiro256pp {
	sm := seed ^ 0x517cc1b727220a95
	var g Xoshiro256pp
	for i := 0; i < 4; i++ {
		g.s[i] = SplitMix64Step(&sm)
	}
	return g
}

// NextU64 returns the next uniform 64-bit unsigned integer.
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

// Normal returns a standard normal sample via Box-Muller transform.
func (g *Xoshiro256pp) Normal() float64 {
	u1 := g.NextFloat64()
	if u1 < 1e-12 {
		u1 = 1e-12
	}
	u2 := g.NextFloat64()
	return math.Sqrt(-2.0*math.Log(u1)) * math.Cos(2.0*math.Pi*u2)
}

// Poisson returns a Poisson(lambda) sample using Knuth's algorithm for small lambda or normal approx for large.
func (g *Xoshiro256pp) Poisson(lambda float64) int {
	if lambda <= 0 {
		return 0
	}
	if lambda > 30.0 {
		v := MulNoFMA(math.Sqrt(lambda), g.Normal(), lambda)
		if v < 0 {
			return 0
		}
		return int(math.Round(v))
	}
	l := math.Exp(-lambda)
	k := 0
	p := 1.0
	for p > l {
		k++
		p *= g.NextFloat64()
	}
	return k - 1
}

// Gamma returns a Gamma(shape, scale) sample using Marsaglia-Tsang.
func (g *Xoshiro256pp) Gamma(shape, scale float64) float64 {
	if shape <= 0 || scale <= 0 {
		return 0
	}
	if shape < 1.0 {
		u := g.NextFloat64()
		if u < 1e-12 {
			u = 1e-12
		}
		return g.Gamma(shape+1.0, scale) * math.Pow(u, 1.0/shape)
	}
	d := shape - 1.0/3.0
	c := 1.0 / math.Sqrt(9.0*d)
	for {
		x := g.Normal()
		v := MulNoFMA(c, x, 1.0)
		if v <= 0 {
			continue
		}
		v3 := v * v * v
		u := g.NextFloat64()
		if u < 1.0-0.0331*(x*x)*(x*x) {
			return d * v3 * scale
		}
		if math.Log(u) < 0.5*x*x+d*(1.0-v3+math.Log(v3)) {
			return d * v3 * scale
		}
	}
}

// Beta returns a Beta(alpha, beta) sample via two Gamma variates.
func (g *Xoshiro256pp) Beta(alpha, beta float64) float64 {
	x := g.Gamma(alpha, 1.0)
	y := g.Gamma(beta, 1.0)
	if x+y <= 0 {
		return 0.5
	}
	return x / (x + y)
}

// Weibull returns a Weibull(shape, scale) sample.
func (g *Xoshiro256pp) Weibull(shape, scale float64) float64 {
	u := g.NextFloat64()
	if u < 1e-12 {
		u = 1e-12
	}
	return scale * math.Pow(-math.Log(u), 1.0/shape)
}

// AppendInt64 appends a base-10 integer deterministically to buf without allocations.
func AppendInt64(buf []byte, v int64) []byte {
	if v == 0 {
		return append(buf, '0')
	}
	if v < 0 {
		buf = append(buf, '-')
		v = -v
	}
	var tmp [24]byte
	i := len(tmp)
	for v > 0 {
		i--
		tmp[i] = byte('0' + v%10)
		v /= 10
	}
	return append(buf, tmp[i:]...)
}

// AppendFloatFixed appends a fixed-precision float64 deterministically to buf.
func AppendFloatFixed(buf []byte, v float64, decimals int) []byte {
	if math.IsNaN(v) || math.IsInf(v, 0) {
		return append(buf, '0', '.', '0')
	}
	if v < 0 {
		buf = append(buf, '-')
		v = -v
	}
	pow10 := 1.0
	for i := 0; i < decimals; i++ {
		pow10 *= 10.0
	}
	scaled := int64(math.Round(v * pow10))
	intPart := scaled / int64(pow10)
	fracPart := scaled % int64(pow10)
	buf = AppendInt64(buf, intPart)
	if decimals <= 0 {
		return buf
	}
	buf = append(buf, '.')
	var tmp [16]byte
	for i := decimals - 1; i >= 0; i-- {
		tmp[i] = byte('0' + fracPart%10)
		fracPart /= 10
	}
	return append(buf, tmp[:decimals]...)
}
