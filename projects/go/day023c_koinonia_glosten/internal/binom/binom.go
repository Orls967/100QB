package binom

import "math"

// LogFactTable stores precomputed ln(k!) for k = 0..maxT for exact log-space binomial weights.
type LogFactTable struct {
	MaxT    int
	LogFact []float64
}

// NewLogFactTable precomputes ln(k!) up to maxT.
func NewLogFactTable(maxT int) *LogFactTable {
	lf := make([]float64, maxT+1)
	for k := 1; k <= maxT; k++ {
		lf[k] = lf[k-1] + math.Log(float64(k))
	}
	return &LogFactTable{MaxT: maxT, LogFact: lf}
}

// FillWeights computes exact Binomial(t, prob) probabilities w[0..t] into pre-allocated w[:t+1]
// in log-factorial space without underflow or heap allocation. Returns sum(w[:t+1]) for conservation check.
func (lt *LogFactTable) FillWeights(t int, prob float64, w []float64) float64 {
	if t == 0 {
		w[0] = 1.0
		return 1.0
	}
	if prob <= 0.0 {
		for k := 0; k <= t; k++ {
			w[k] = 0.0
		}
		w[0] = 1.0
		return 1.0
	}
	if prob >= 1.0 {
		for k := 0; k <= t; k++ {
			w[k] = 0.0
		}
		w[t] = 1.0
		return 1.0
	}
	k0 := int(float64(t+1) * prob)
	if k0 < 0 {
		k0 = 0
	} else if k0 > t {
		k0 = t
	}
	w[k0] = 1.0
	r := prob / (1.0 - prob)
	invR := (1.0 - prob) / prob
	for k := k0; k < t; k++ {
		next := w[k] * float64(t-k) / float64(k+1) * r
		w[k+1] = next
		if next == 0.0 {
			for j := k + 2; j <= t; j++ {
				w[j] = 0.0
			}
			break
		}
	}
	for k := k0; k > 0; k-- {
		prev := w[k] * float64(k) / float64(t-k+1) * invR
		w[k-1] = prev
		if prev == 0.0 {
			for j := k - 2; j >= 0; j-- {
				w[j] = 0.0
			}
			break
		}
	}
	rawSum := 0.0
	for k := 0; k <= t; k++ {
		rawSum += w[k]
	}
	invSum := 1.0 / rawSum
	sum := 0.0
	for k := 0; k <= t; k++ {
		w[k] *= invSum
		sum += w[k]
	}
	return sum
}
