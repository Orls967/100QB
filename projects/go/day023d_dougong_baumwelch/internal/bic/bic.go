package bic

import "math"

// Compute calculates BIC = -2 * logL + d * ln(T).
func Compute(logL float64, d, T int) float64 {
	return -2.0*logL + float64(d)*math.Log(float64(T))
}

// NumParams returns d = K(K-1) + K(M-1) + (K-1) for K>=2, or M-1 for K=1.
func NumParams(k, m int) int {
	if k <= 1 {
		return m - 1
	}
	return k*(k-1) + k*(m-1) + (k - 1)
}

// K1ClosedFormMLE computes exact K=1 multinomial MLE probabilities, logL, and BIC.
func K1ClosedFormMLE(obs []int, m int) (probs []float64, logL float64, bicVal float64) {
	T := len(obs)
	counts := make([]int, m)
	for _, x := range obs {
		counts[x]++
	}
	probs = make([]float64, m)
	tf := float64(T)
	for sym := 0; sym < m; sym++ {
		if counts[sym] > 0 {
			p := float64(counts[sym]) / tf
			probs[sym] = p
			logL += float64(counts[sym]) * math.Log(p)
		}
	}
	bicVal = Compute(logL, NumParams(1, m), T)
	return probs, logL, bicVal
}

// SelectModel returns 2 if bicK2 < bicK1, else 1.
func SelectModel(bicK1, bicK2 float64) int {
	if bicK2 < bicK1 {
		return 2
	}
	return 1
}
