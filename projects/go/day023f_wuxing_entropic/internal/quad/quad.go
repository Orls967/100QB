package quad

import (
	"math"
	"wuxing/internal/dist"
)

// NumSimpsonNodes is the locked 4,001-node composite Simpson grid.
const NumSimpsonNodes = 4001

// DiscreteMeasure holds normalized support atoms X and probabilities W (sum W = 1).
type DiscreteMeasure struct {
	X []float64
	W []float64
}

// BuildMeasure constructs DiscreteMeasure for sp at risk-aversion theta using nNodes Simpson nodes
// (or exact discrete atoms for Bernoulli and Constant). Range covers tilted mass to 1e-14.
func BuildMeasure(sp dist.Spec, theta float64, nNodes int) (DiscreteMeasure, float64) {
	if sp.Family == dist.FamConst {
		return DiscreteMeasure{X: []float64{sp.Param1}, W: []float64{1.0}}, 0.0
	}
	if sp.Family == dist.FamBern {
		p, a := sp.Param1, sp.Param2
		return DiscreteMeasure{X: []float64{0.0, a}, W: []float64{1.0 - p, p}}, 0.0
	}

	if sp.Family == dist.FamGamma {
		k := sp.Param1
		xMax := (k + 40.0*math.Sqrt(k)) / (1.0 - theta)
		uMax := math.Sqrt(xMax)
		h := uMax / float64(nNodes-1)
		xs := make([]float64, nNodes)
		ws := make([]float64, nNodes)
		sum := 0.0
		for j := 0; j < nNodes; j++ {
			u := float64(j) * h
			x := u * u
			xs[j] = x
			var simp float64
			if j == 0 || j == nNodes-1 {
				simp = 1.0
			} else if j%2 == 1 {
				simp = 4.0
			} else {
				simp = 2.0
			}
			w := 0.0
			if j > 0 {
				w = simp * (h / 3.0) * 2.0 * u * dist.PDF(sp, x)
			}
			ws[j] = w
			sum += w
		}
		inv := 1.0 / sum
		normSum := 0.0
		for j := 0; j < nNodes; j++ {
			ws[j] *= inv
			normSum += ws[j]
		}
		return DiscreteMeasure{X: xs, W: ws}, math.Abs(normSum - 1.0)
	}

	var xMin, xMax float64
	switch sp.Family {
	case dist.FamGauss:
		s := sp.Param1
		xMin = -8.5 * s
		xMax = theta*s*s + 8.5*s
	case dist.FamUnif:
		xMin = 0.0
		xMax = sp.Param1
	case dist.FamTruncT:
		B := sp.Param1
		xMin = -B
		xMax = B
	}

	xs := make([]float64, nNodes)
	ws := make([]float64, nNodes)
	h := (xMax - xMin) / float64(nNodes-1)
	sum := 0.0
	for j := 0; j < nNodes; j++ {
		x := xMin + float64(j)*h
		xs[j] = x
		var simp float64
		if j == 0 || j == nNodes-1 {
			simp = 1.0
		} else if j%2 == 1 {
			simp = 4.0
		} else {
			simp = 2.0
		}
		w := simp * (h / 3.0) * dist.PDF(sp, x)
		ws[j] = w
		sum += w
	}
	inv := 1.0 / sum
	normSum := 0.0
	for j := 0; j < nNodes; j++ {
		ws[j] *= inv
		normSum += ws[j]
	}
	return DiscreteMeasure{X: xs, W: ws}, math.Abs(normSum - 1.0)
}
