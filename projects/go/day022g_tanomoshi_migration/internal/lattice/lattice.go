package lattice

import (
	"math"
	"tanomoshi/internal/linalg"
	"tanomoshi/internal/rng"
)

// EigenKind classifies the 2x2 live block eigenvalues.
type EigenKind string

const (
	EigenReal     EigenKind = "real"
	EigenComplex  EigenKind = "complex"
	EigenSingular EigenKind = "singular"
)

// Row holds the evaluation for one 3x3 lattice matrix.
type Row struct {
	A0                  float64
	A1                  float64
	B0                  float64
	B1                  float64
	Det                 float64
	DetLU               float64
	Kind                EigenKind
	EmbeddablePrincipal bool
	EmbeddableAny       bool
}

// Summary aggregates statistics over all 53,361 3x3 lattice matrices.
type Summary struct {
	Total               int     `json:"total"`
	RealCount           int     `json:"real_count"`
	ComplexCount        int     `json:"complex_count"`
	SingularCount       int     `json:"singular_count"`
	DetNonPosCount      int     `json:"det_nonpos_count"`
	EmbedPrincipalCount int     `json:"embeddable_principal_count"`
	EmbedAnyCount       int     `json:"embeddable_any_count"`
	DetNonPosEmbedViol  int     `json:"det_nonpos_embeddable_violations"`
	MaxDetLUError       float64 `json:"max_det_lu_error"`
	Rows                []Row   `json:"-"`
}

func isValid2x2Gen(a00, a01, a10, a11 float64) bool {
	if math.IsNaN(a00) || math.IsNaN(a01) || math.IsNaN(a10) || math.IsNaN(a11) {
		return false
	}
	if a01 < -1e-12 || a10 < -1e-12 {
		return false
	}
	d0 := -(a00 + a01)
	d1 := -(a10 + a11)
	return d0 >= -1e-12 && d1 >= -1e-12
}

// Evaluate3x3Lattice sweeps all 231 x 231 = 53,361 3x3 simplex matrices (step 0.05).
func Evaluate3x3Lattice() Summary {
	type pt struct{ x, y float64 }
	pts := make([]pt, 0, 231)
	for i0 := 0; i0 <= 20; i0++ {
		for i1 := 0; i1 <= 20-i0; i1++ {
			pts = append(pts, pt{float64(i0) * 0.05, float64(i1) * 0.05})
		}
	}

	rows := make([]Row, 0, len(pts)*len(pts))
	var sum Summary
	sum.Total = len(pts) * len(pts)
	work := make([]float64, 4)

	for _, p0 := range pts {
		for _, p1 := range pts {
			a0, a1 := p0.x, p0.y
			b0, b1 := p1.x, p1.y
			det := rng.MulNoFMA(a0, b1, -a1*b0)
			detLU, okLU := linalg.DetLU([]float64{a0, a1, b0, b1}, 2, work)
			if !okLU {
				detLU = 0
			}
			diffDet := math.Abs(det - detLU)
			if diffDet > sum.MaxDetLUError {
				sum.MaxDetLUError = diffDet
			}
			if det <= 0 {
				sum.DetNonPosCount++
			}

			tr := a0 + b1
			disc := tr*tr - 4.0*det
			var kind EigenKind
			if math.Abs(det) <= 1e-12 {
				kind = EigenSingular
				sum.SingularCount++
			} else if disc < -1e-12 {
				kind = EigenComplex
				sum.ComplexCount++
			} else {
				kind = EigenReal
				sum.RealCount++
			}

			embPrin := false
			embAny := false
			if det > 1e-12 && kind != EigenSingular {
				if kind == EigenReal {
					if disc < 0 {
						disc = 0
					}
					sd := math.Sqrt(disc)
					l1 := 0.5 * (tr + sd)
					l2 := 0.5 * (tr - sd)
					if l1 > 1e-12 && l2 > 1e-12 {
						var a00, a01, a10, a11 float64
						if math.Abs(l1-l2) <= 1e-12 {
							ll := math.Log(l1)
							invL := 1.0 / l1
							a00 = ll + invL*(a0-l1)
							a01 = invL * a1
							a10 = invL * b0
							a11 = ll + invL*(b1-l1)
						} else {
							ll1 := math.Log(l1)
							ll2 := math.Log(l2)
							invD := 1.0 / (l1 - l2)
							a00 = (ll1*(a0-l2) - ll2*(a0-l1)) * invD
							a01 = (ll1*a1 - ll2*a1) * invD
							a10 = (ll1*b0 - ll2*b0) * invD
							a11 = (ll1*(b1-l2) - ll2*(b1-l1)) * invD
						}
						if isValid2x2Gen(a00, a01, a10, a11) {
							embPrin = true
							embAny = true
						}
					}
				} else {
					// Complex conjugate eigenvalues: alpha +- i*beta
					alpha := 0.5 * tr
					beta := 0.5 * math.Sqrt(-disc)
					r := math.Hypot(alpha, beta)
					theta := math.Atan2(beta, alpha)
					logR := math.Log(r)
					for branch := -6; branch <= 6; branch++ {
						ang := (theta + 2.0*math.Pi*float64(branch)) / beta
						a00 := logR + ang*(a0-alpha)
						a01 := ang * a1
						a10 := ang * b0
						a11 := logR + ang*(b1-alpha)
						if isValid2x2Gen(a00, a01, a10, a11) {
							embAny = true
							if branch == 0 {
								embPrin = true
							}
						}
					}
				}
			}

			if embPrin {
				sum.EmbedPrincipalCount++
			}
			if embAny {
				sum.EmbedAnyCount++
			}
			if embAny && det <= 0 {
				sum.DetNonPosEmbedViol++
			}

			rows = append(rows, Row{
				A0:                  a0,
				A1:                  a1,
				B0:                  b0,
				B1:                  b1,
				Det:                 det,
				DetLU:               detLU,
				Kind:                kind,
				EmbeddablePrincipal: embPrin,
				EmbeddableAny:       embAny,
			})
		}
	}
	sum.Rows = rows
	return sum
}
