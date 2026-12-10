package rng

import "math"

// SplitMix64 is used exclusively to seed Xoshiro256PP and derive independent task/rep seeds.
type SplitMix64 struct {
	state uint64
}

func NewSplitMix64(seed uint64) *SplitMix64 {
	return &SplitMix64{state: seed}
}

func (s *SplitMix64) Next() uint64 {
	s.state += 0x9e3779b97f4a7c15
	z := s.state
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb
	return z ^ (z >> 31)
}

// Xoshiro256PP is a per-replication PRNG (never shared across goroutines).
type Xoshiro256PP struct {
	s [4]uint64
}

func NewXoshiro256PP(seed uint64) *Xoshiro256PP {
	sm := NewSplitMix64(seed)
	return &Xoshiro256PP{
		s: [4]uint64{sm.Next(), sm.Next(), sm.Next(), sm.Next()},
	}
}

func rotl(x uint64, k int) uint64 {
	return (x << k) | (x >> (64 - k))
}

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

func (x *Xoshiro256PP) NextUniform() float64 {
	u := x.NextU64() >> 11
	return (float64(u) + 0.5) * 0x1.0p-53
}

func (x *Xoshiro256PP) NextNormal() float64 {
	for {
		u1 := 2.0*x.NextUniform() - 1.0
		u2 := 2.0*x.NextUniform() - 1.0
		r2 := u1*u1 + u2*u2
		if r2 > 0.0 && r2 < 1.0 {
			scale := math.Sqrt(-2.0 * math.Log(r2) / r2)
			return u1 * scale
		}
	}
}

func (x *Xoshiro256PP) NextExp(rate float64) float64 {
	return -math.Log(x.NextUniform()) / rate
}

// NextPoisson draws Poisson(mean) using Knuth for mean <= 30 and Atkinson PTRS for mean > 30.
func (x *Xoshiro256PP) NextPoisson(mean float64) int {
	if mean <= 0.0 {
		return 0
	}
	if mean <= 30.0 {
		L := math.Exp(-mean)
		k := 0
		p := 1.0
		for p > L {
			k++
			p *= x.NextUniform()
		}
		return k - 1
	}
	// Atkinson's PTRS algorithm for large lambda
	smu := math.Sqrt(mean)
	b := 0.931 + 2.53*smu
	a := -0.059 + 0.02483*b
	invalpha := 1.1239 + 1.1328/(b-3.4)
	vr := 0.9277 - 3.6224/(b-2.0)
	logMu := math.Log(mean)
	for {
		u := x.NextUniform() - 0.5
		v := x.NextUniform()
		us := 0.5 - math.Abs(u)
		k := int(math.Floor((2.0*a/us+b)*u + mean + 0.43))
		if k < 0 {
			continue
		}
		if us >= 0.07 && v <= vr {
			return k
		}
		if us < 0.013 && v > us {
			continue
		}
		lg, _ := math.Lgamma(float64(k + 1))
		if math.Log(v)+math.Log(invalpha)-math.Log(a/(us*us)+b) <= -mean+float64(k)*logMu-lg {
			return k
		}
	}
}

func DeriveSeed(base uint64, taskID, repID, salt uint64) uint64 {
	sm1 := NewSplitMix64(base ^ (taskID * 0x9e3779b97f4a7c15))
	h := sm1.Next() ^ (repID * 0xbf58476d1ce4e5b9)
	sm2 := NewSplitMix64(h ^ (salt * 0x94d049bb133111eb))
	return sm2.Next()
}

// MulNoFMA prevents arm64 FMA contraction in threshold/hash-sensitive arithmetic.
//go:noinline
func MulNoFMA(a, b float64) float64 {
	return a * b
}

// MulAddNoFMA computes a*b + c without FMA contraction.
//go:noinline
func MulAddNoFMA(a, b, c float64) float64 {
	p := MulNoFMA(a, b)
	return p + c
}

func FNV1a64(data []byte) uint64 {
	var h uint64 = 14695981039346656037
	const prime uint64 = 1099511628211
	for _, b := range data {
		h ^= uint64(b)
		h *= prime
	}
	return h
}
