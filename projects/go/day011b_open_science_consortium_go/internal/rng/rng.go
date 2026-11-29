package rng

import (
	"fmt"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
)

const (
	FnvOffset uint64 = 14695981039346656037
	FnvPrime  uint64 = 1099511628211
)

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

func (s *SplitMix64) NextFpUnit() int64 {
	return int64(s.NextU64() % uint64(config.FpScale+1))
}

func (s *SplitMix64) NextFpRange(lo, hi int64) int64 {
	if hi <= lo {
		return lo
	}
	span := uint64(hi-lo) + 1
	return lo + int64(s.NextU64()%span)
}

func (s *SplitMix64) NextInt(lo, hi int) int {
	if hi <= lo {
		return lo
	}
	span := uint64(hi-lo) + 1
	return lo + int(s.NextU64()%span)
}

func Fnv1aBytes(data []byte, seed uint64) uint64 {
	h := seed
	for _, b := range data {
		h ^= uint64(b)
		h *= FnvPrime
	}
	return h
}

func Fnv1aStr(s string, seed uint64) uint64 {
	h := seed
	for i := 0; i < len(s); i++ {
		h ^= uint64(s[i])
		h *= FnvPrime
	}
	return h
}

func HexU64(v uint64) string {
	return fmt.Sprintf("%016x", v)
}

func FpMul(a, b int64) int64 {
	prod := a * b
	if prod >= 0 {
		return (prod + config.FpScale/2) / config.FpScale
	}
	return (prod - config.FpScale/2) / config.FpScale
}

func FpDiv(a, b int64) int64 {
	if b == 0 {
		return 0
	}
	num := a * config.FpScale
	neg := (num < 0) != (b < 0)
	if num < 0 {
		num = -num
	}
	if b < 0 {
		b = -b
	}
	q := (num + b/2) / b
	if neg {
		return -q
	}
	return q
}

func FpClamp(v, lo, hi int64) int64 {
	if v < lo {
		return lo
	}
	if v > hi {
		return hi
	}
	return v
}

func FmtFp4(v int64) string {
	neg := v < 0
	if neg {
		v = -v
	}
	whole := v / config.FpScale
	frac := v % config.FpScale
	if neg {
		return fmt.Sprintf("-%d.%04d", whole, frac)
	}
	return fmt.Sprintf("%d.%04d", whole, frac)
}
