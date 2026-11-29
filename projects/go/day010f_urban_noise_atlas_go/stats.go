package main

import (
	"math"
	"sort"
)

func Mean(xs []float64) float64 {
	if len(xs) == 0 {
		return 0
	}
	s := 0.0
	for _, x := range xs {
		s += x
	}
	return s / float64(len(xs))
}

func SD(xs []float64) float64 {
	if len(xs) < 2 {
		return 0
	}
	m := Mean(xs)
	s := 0.0
	for _, x := range xs {
		d := x - m
		s += d * d
	}
	return math.Sqrt(s / float64(len(xs)-1))
}

func SE(xs []float64) float64 {
	if len(xs) == 0 {
		return 0
	}
	return SD(xs) / math.Sqrt(float64(len(xs)))
}

func CI95(xs []float64) (mean, lo, hi float64) {
	mean = Mean(xs)
	se := SE(xs)
	return mean, mean - 1.96*se, mean + 1.96*se
}

func Quantile(sorted []float64, q float64) float64 {
	if len(sorted) == 0 {
		return 0
	}
	if q <= 0 {
		return sorted[0]
	}
	if q >= 1 {
		return sorted[len(sorted)-1]
	}
	pos := q * float64(len(sorted)-1)
	lo := int(math.Floor(pos))
	hi := int(math.Ceil(pos))
	if lo == hi {
		return sorted[lo]
	}
	frac := pos - float64(lo)
	return sorted[lo]*(1.0-frac) + sorted[hi]*frac
}

func MedianIQR(xs []float64) (med, iqr float64) {
	if len(xs) == 0 {
		return 0, 0
	}
	cp := append([]float64(nil), xs...)
	sort.Float64s(cp)
	med = Quantile(cp, 0.5)
	iqr = Quantile(cp, 0.75) - Quantile(cp, 0.25)
	return med, iqr
}

// JainEquity measures equality across positive values in [1/n, 1].
func JainEquity(xs []float64) float64 {
	if len(xs) == 0 {
		return 1.0
	}
	s, s2 := 0.0, 0.0
	for _, x := range xs {
		s += x
		s2 += x * x
	}
	if s2 <= 0 {
		return 1.0
	}
	return (s * s) / (float64(len(xs)) * s2)
}

// GiniCoeff measures inequality in [0, 1) across non-negative values.
func GiniCoeff(xs []float64) float64 {
	n := len(xs)
	if n == 0 {
		return 0
	}
	cp := append([]float64(nil), xs...)
	sort.Float64s(cp)
	sum := 0.0
	weighted := 0.0
	for i, v := range cp {
		sum += v
		weighted += float64(2*(i+1)-n-1) * v
	}
	if sum <= 0 {
		return 0
	}
	return weighted / (float64(n) * sum)
}
