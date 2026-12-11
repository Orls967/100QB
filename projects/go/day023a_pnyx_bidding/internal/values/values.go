package values

import "math"

// CDF evaluates F(v) = v^alpha on [0, 1].
func CDF(v, alpha float64) float64 {
	if v <= 0 {
		return 0.0
	}
	if v >= 1 {
		return 1.0
	}
	return math.Pow(v, alpha)
}

// PDF evaluates f(v) = alpha * v^(alpha - 1) on (0, 1].
func PDF(v, alpha float64) float64 {
	if v <= 0 || v > 1 {
		return 0.0
	}
	return alpha * math.Pow(v, alpha-1.0)
}

// BuildValueGrid fills midpoint values v_j = (j+0.5)/V and masses F((j+1)/V) - F(j/V)
// into pre-allocated slices vMid[:vCount] and mass[:vCount].
func BuildValueGrid(vCount int, alpha float64, vMid, mass []float64) {
	invV := 1.0 / float64(vCount)
	prevF := 0.0
	for j := 0; j < vCount; j++ {
		vMid[j] = (float64(j) + 0.5) * invV
		hi := float64(j+1) * invV
		curF := CDF(hi, alpha)
		if j == vCount-1 {
			curF = 1.0
		}
		mass[j] = curF - prevF
		prevF = curF
	}
}

// BuildBidGrid fills bid midpoints b_k = (k+0.5)/B into pre-allocated bMid[:bCount].
func BuildBidGrid(bCount int, bMid []float64) {
	invB := 1.0 / float64(bCount)
	for k := 0; k < bCount; k++ {
		bMid[k] = (float64(k) + 0.5) * invB
	}
}
