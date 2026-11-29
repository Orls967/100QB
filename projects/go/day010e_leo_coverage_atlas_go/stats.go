package main

import (
	"math"
	"sort"
	"strings"
)

const (
	FNVOffset uint64 = 0xcbf29ce484222325
	FNVPrime  uint64 = 0x00000100000001b3
)

func FNV1aBytes(b []byte, seed uint64) uint64 {
	h := seed
	for _, c := range b {
		h ^= uint64(c)
		h *= FNVPrime
	}
	return h
}

func Mean(xs []float64) float64 {
	if len(xs) == 0 {
		return 0.0
	}
	s := 0.0
	for _, v := range xs {
		s += v
	}
	return s / float64(len(xs))
}

func SD(xs []float64) float64 {
	if len(xs) < 2 {
		return 0.0
	}
	m := Mean(xs)
	v := 0.0
	for _, x := range xs {
		d := x - m
		v += d * d
	}
	return math.Sqrt(v / float64(len(xs)-1))
}

func SE(xs []float64) float64 {
	if len(xs) < 2 {
		return 0.0
	}
	return SD(xs) / math.Sqrt(float64(len(xs)))
}

func CI95(xs []float64) (float64, float64, float64) {
	m := Mean(xs)
	hw := 1.96 * SE(xs)
	return m, m - hw, m + hw
}

func Quantile(sorted []float64, p float64) float64 {
	if len(sorted) == 0 {
		return 0.0
	}
	if p < 0 {
		p = 0
	}
	if p > 1 {
		p = 1
	}
	idx := p * float64(len(sorted)-1)
	lo := int(math.Floor(idx))
	hi := int(math.Ceil(idx))
	if lo == hi {
		return sorted[lo]
	}
	frac := idx - float64(lo)
	return sorted[lo]*(1.0-frac) + sorted[hi]*frac
}

func MedianIQR(xs []float64) (float64, float64) {
	if len(xs) == 0 {
		return 0.0, 0.0
	}
	s := append([]float64(nil), xs...)
	sort.Float64s(s)
	return Quantile(s, 0.5), Quantile(s, 0.75) - Quantile(s, 0.25)
}

func JainEquity(xs []float64) float64 {
	if len(xs) == 0 {
		return 1.0
	}
	sum := 0.0
	sum2 := 0.0
	for _, x := range xs {
		sum += x
		sum2 += x * x
	}
	if sum2 <= 1e-18 {
		return 1.0
	}
	return (sum * sum) / (float64(len(xs)) * sum2)
}

func GiniCoeff(xs []float64) float64 {
	n := len(xs)
	if n == 0 {
		return 0.0
	}
	sum := 0.0
	for _, x := range xs {
		sum += x
	}
	if sum <= 1e-18 {
		return 0.0
	}
	s := append([]float64(nil), xs...)
	sort.Float64s(s)
	acc := 0.0
	for i, v := range s {
		acc += (2.0*float64(i+1) - float64(n) - 1.0) * v
	}
	return acc / (float64(n) * sum)
}

func EscapeXML(s string) string {
	r := strings.NewReplacer(
		"&", "&amp;",
		"<", "&lt;",
		">", "&gt;",
		"\"", "&quot;",
		"'", "&apos;",
	)
	return r.Replace(s)
}

func RLERoundtrip(vals []int64) (int, int, bool) {
	if len(vals) == 0 {
		return 0, 0, true
	}
	type pair struct {
		v int64
		c int
	}
	enc := make([]pair, 0, len(vals)/2+1)
	prev := vals[0]
	cnt := 1
	for _, v := range vals[1:] {
		if v == prev {
			cnt++
		} else {
			enc = append(enc, pair{prev, cnt})
			prev = v
			cnt = 1
		}
	}
	enc = append(enc, pair{prev, cnt})
	dec := make([]int64, 0, len(vals))
	for _, p := range enc {
		for k := 0; k < p.c; k++ {
			dec = append(dec, p.v)
		}
	}
	if len(dec) != len(vals) {
		return len(vals) * 8, len(enc) * 12, false
	}
	for i := range vals {
		if dec[i] != vals[i] {
			return len(vals) * 8, len(enc) * 12, false
		}
	}
	return len(vals) * 8, len(enc) * 12, true
}
