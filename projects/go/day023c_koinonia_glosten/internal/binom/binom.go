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
	logP := math.Log(prob)
	log1mP := math.Log(1.0 - prob)
	lfT := lt.LogFact[t]
	lf := lt.LogFact
	sum := 0.0
	for k := 0; k <= t; k++ {
		logW := lfT - lf[k] - lf[t-k] + float64(k)*logP + float64(t-k)*log1mP
		val := math.Exp(logW)
		w[k] = val
		sum += val
	}
	return sum
}
