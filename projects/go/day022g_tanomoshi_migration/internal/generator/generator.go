package generator

import "math"

// Family represents one of the four credit migration generator families.
type Family string

const (
	G1 Family = "G1"
	G2 Family = "G2"
	G3 Family = "G3"
	G4 Family = "G4"
)

var AllFamilies = []Family{G1, G2, G3, G4}

var defaultBase = [7]float64{0.0004, 0.001, 0.004, 0.02, 0.08, 0.2, 0.4}

// BuildQ constructs the K x K continuous-time Markov generator matrix Q.
func BuildQ(fam Family, k int, dscale float64) []float64 {
	q := make([]float64, k*k)
	n := k - 1 // live ratings 0..n-1; rating k-1 is absorbing default

	up := 0.10
	dn := 0.08
	mult := 1.0
	if fam == G4 {
		up = 0.06
		dn = 0.12
		mult = 2.5
	}

	for i := 0; i < n; i++ {
		if i < n-1 {
			q[i*k+(i+1)] = dn * (1.0 + 0.3*float64(i))
		}
		if i > 0 {
			q[i*k+(i-1)] = up * (1.0 + 0.2*float64(i))
		}
		baseIdx := i
		if baseIdx > 6 {
			baseIdx = 6
		}
		q[i*k+(k-1)] = defaultBase[baseIdx] * dscale * (1.0 + float64(i)/float64(n)) * mult

		for j := 0; j < n; j++ {
			diff := i - j
			if diff < 0 {
				diff = -diff
			}
			if diff > 1 {
				switch fam {
				case G2:
					q[i*k+j] = 0.01 * math.Pow(0.5, float64(diff-2))
				case G3:
					q[i*k+j] = 0.004
				}
			}
		}

		rowSum := 0.0
		for j := 0; j < k; j++ {
			if j != i {
				rowSum += q[i*k+j]
			}
		}
		q[i*k+i] = -rowSum
	}
	return q
}

// Exact2x2Exp computes exp(h * Q) for Q = [[-a, a], [b, -b]] using the closed-form formula (A3).
func Exact2x2Exp(a, b, h float64) []float64 {
	s := a + b
	if s == 0 {
		return []float64{1, 0, 0, 1}
	}
	e := math.Exp(-s * h)
	invS := 1.0 / s
	return []float64{
		(b + a*e) * invS, (a - a*e) * invS,
		(b - b*e) * invS, (a + b*e) * invS,
	}
}
