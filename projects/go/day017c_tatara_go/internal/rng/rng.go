// Package rng implements deterministic SplitMix64 -> xoshiro256++,
// anti-FMA multiplication guards (//go:noinline), FNV-1a 64-bit hashing,
// statistical samplers, and locale-independent CSV formatting.
package rng

import (
	"fmt"
	"math"
	"math/bits"
	"strconv"
	"strings"
)

const (
	FNV1AOffsetBasis uint64 = 14695981039346656037
	FNV1APrime       uint64 = 1099511628211
	inv2Pow53        float64 = 1.0 / 9007199254740992.0
)

// MulNoFMA prevents arm64 FMADDD contraction when chained with addition.
//
//go:noinline
func MulNoFMA(a, b float64) float64 {
	return a * b
}

// AddMulNoFMA computes a*b + c without fused multiply-add contraction.
//
//go:noinline
func AddMulNoFMA(a, b, c float64) float64 {
	return MulNoFMA(a, b) + c
}

type SplitMix64 struct {
	state uint64
}

func NewSplitMix64(seed uint64) SplitMix64 {
	return SplitMix64{state: seed}
}

func (s *SplitMix64) Next() uint64 {
	s.state += 0x9e3779b97f4a7c15
	z := s.state
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb
	return z ^ (z >> 31)
}

type Xoshiro256Pp struct {
	s [4]uint64
}

func NewXoshiro256Pp(seed uint64) Xoshiro256Pp {
	sm := NewSplitMix64(seed)
	st := [4]uint64{sm.Next(), sm.Next(), sm.Next(), sm.Next()}
	if st[0] == 0 && st[1] == 0 && st[2] == 0 && st[3] == 0 {
		st[0] = 0x9e3779b97f4a7c15
	}
	return Xoshiro256Pp{s: st}
}

func (x *Xoshiro256Pp) NextUint64() uint64 {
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

func (x *Xoshiro256Pp) NextFloat64() float64 {
	return float64(x.NextUint64()>>11) * inv2Pow53
}

func (x *Xoshiro256Pp) NextOpenFloat64() float64 {
	u := x.NextFloat64()
	if u < 1e-12 {
		return 1e-12
	}
	if u > 1.0-1e-12 {
		return 1.0 - 1e-12
	}
	return u
}

func (x *Xoshiro256Pp) NextNormal() float64 {
	u1 := x.NextOpenFloat64()
	u2 := x.NextFloat64()
	r := math.Sqrt(-2.0 * math.Log(u1))
	theta := 2.0 * math.Pi * u2
	return r * math.Cos(theta)
}

func (x *Xoshiro256Pp) NextGamma(shape, scale float64) float64 {
	if shape <= 0 || scale <= 0 {
		return 0
	}
	if shape < 1.0 {
		g := x.NextGamma(shape+1.0, 1.0)
		u := x.NextOpenFloat64()
		return scale * g * math.Pow(u, 1.0/shape)
	}
	d := shape - 1.0/3.0
	c := 1.0 / math.Sqrt(9.0*d)
	for {
		z := x.NextNormal()
		vBase := 1.0 + c*z
		if vBase <= 0 {
			continue
		}
		v := vBase * vBase * vBase
		u := x.NextOpenFloat64()
		z2 := z * z
		if u < 1.0-0.0331*z2*z2 {
			return scale * d * v
		}
		if math.Log(u) < 0.5*z2+d*(1.0-v+math.Log(v)) {
			return scale * d * v
		}
	}
}

func (x *Xoshiro256Pp) NextBeta(alpha, beta float64) float64 {
	if alpha < 0.05 {
		alpha = 0.05
	}
	if beta < 0.05 {
		beta = 0.05
	}
	g1 := x.NextGamma(alpha, 1.0)
	g2 := x.NextGamma(beta, 1.0)
	sum := g1 + g2
	if sum <= 0 {
		return 0.5
	}
	v := g1 / sum
	if v < 0 {
		return 0
	}
	if v > 1 {
		return 1
	}
	return v
}

func (x *Xoshiro256Pp) NextLognormal(mu, sigma float64) float64 {
	return math.Exp(AddMulNoFMA(sigma, x.NextNormal(), mu))
}

func (x *Xoshiro256Pp) NextPoisson(lambda float64) int {
	if lambda <= 0 {
		return 0
	}
	if lambda > 25.0 {
		v := math.Round(lambda + math.Sqrt(lambda)*x.NextNormal())
		if v < 0 {
			return 0
		}
		return int(v)
	}
	limit := math.Exp(-lambda)
	k := 0
	prod := 1.0
	for {
		k++
		prod *= x.NextOpenFloat64()
		if prod <= limit {
			return k - 1
		}
	}
}

func (x *Xoshiro256Pp) NextCategorical(weights []float64) int {
	total := 0.0
	for _, w := range weights {
		if w > 0 {
			total += w
		}
	}
	if total <= 0 {
		return 0
	}
	target := x.NextFloat64() * total
	acc := 0.0
	for idx, w := range weights {
		if w > 0 {
			acc += w
			if target <= acc {
				return idx
			}
		}
	}
	return len(weights) - 1
}

func PairHashU64(i, j int, pairSeed uint32) uint64 {
	x := (uint64(i) * 0x9e3779b97f4a7c15) ^
		(uint64(j) * 0xbf58476d1ce4e5b9) ^
		(uint64(pairSeed) * 0x94d049bb133111eb)
	x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9
	x = (x ^ (x >> 27)) * 0x94d049bb133111eb
	return x ^ (x >> 31)
}

func PairHashNoise(i, j int, pairSeed uint32) float64 {
	h := PairHashU64(i, j, pairSeed) >> 11
	return float64(int64(h)-(1<<52)) * inv2Pow53
}

type Fnv1a64 struct {
	hash uint64
}

func NewFnv1a64() Fnv1a64 {
	return Fnv1a64{hash: FNV1AOffsetBasis}
}

func (f *Fnv1a64) Update(data []byte) {
	h := f.hash
	for _, b := range data {
		h ^= uint64(b)
		h *= FNV1APrime
	}
	f.hash = h
}

func (f *Fnv1a64) Sum64() uint64 {
	return f.hash
}

func (f *Fnv1a64) Hex() string {
	return fmt.Sprintf("%016x", f.hash)
}

func Fnv1aBytes(data []byte) uint64 {
	h := NewFnv1a64()
	h.Update(data)
	return h.Sum64()
}

func FormatFixed(val float64, decimals int) string {
	if math.IsNaN(val) || math.IsInf(val, 0) {
		return "0.0000"
	}
	mult := 1.0
	for i := 0; i < decimals; i++ {
		mult *= 10.0
	}
	scaled := int64(math.Round(val * mult))
	if scaled == 0 {
		scaled = 0
	}
	var sb strings.Builder
	if scaled < 0 {
		sb.WriteByte('-')
		scaled = -scaled
	}
	div := int64(mult)
	whole := scaled / div
	frac := scaled % div
	sb.WriteString(strconv.FormatInt(whole, 10))
	if decimals > 0 {
		sb.WriteByte('.')
		fs := strconv.FormatInt(frac, 10)
		for pad := len(fs); pad < decimals; pad++ {
			sb.WriteByte('0')
		}
		sb.WriteString(fs)
	}
	return sb.String()
}
