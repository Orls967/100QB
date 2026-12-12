package mixing

import "math"

// MaxMixingSteps is the locked horizon cap for mixing time t_mix.
const MaxMixingSteps = 500

// TotalVariation computes 0.5 * sum_c |a[c] - b[c]|.
func TotalVariation(a, b []float64, dim int) float64 {
	sum := 0.0
	for i := 0; i < dim; i++ {
		sum += math.Abs(a[i] - b[i])
	}
	return 0.5 * sum
}

// MixingTime computes t_mix = min{t >= 1 : TV(delta_0 P^t, pi) < 0.01} (capped at 500)
// and tracks max positive TV step (for contraction Anchor A8).
func MixingTime(P [][]float64, pi []float64, S int, cur, nxt []float64) (tMix int, maxTVIncrease float64) {
	dim := S + 1
	for i := 0; i < dim; i++ {
		cur[i] = 0.0
	}
	cur[0] = 1.0
	prevTV := TotalVariation(cur, pi, dim)
	tMix = MaxMixingSteps
	found := false

	for t := 1; t <= MaxMixingSteps; t++ {
		for j := 0; j < dim; j++ {
			nxt[j] = 0.0
		}
		for i := 0; i < dim; i++ {
			ci := cur[i]
			if ci == 0.0 {
				continue
			}
			row := P[i]
			for j := 0; j < dim; j++ {
				nxt[j] += ci * row[j]
			}
		}
		for j := 0; j < dim; j++ {
			cur[j] = nxt[j]
		}
		tv := TotalVariation(cur, pi, dim)
		if inc := tv - prevTV; inc > maxTVIncrease {
			maxTVIncrease = inc
		}
		prevTV = tv
		if !found && tv < 0.01 {
			tMix = t
			found = true
		}
	}
	return tMix, maxTVIncrease
}
