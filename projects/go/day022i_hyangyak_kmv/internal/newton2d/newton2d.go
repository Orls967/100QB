package newton2d

import (
	"hyangyak/internal/special"
	"math"
)

// Solve2D solves the 2x2 Merton/KMV system for (V, sigV) via analytical-Jacobian 2D Newton.
func Solve2D(eObs, sigEObs, d, r, t float64) (v, sigV float64, ok bool) {
	sqrtT := math.Sqrt(t)
	dfD := d * math.Exp(-r*t)
	v = eObs + dfD
	sigV = (sigEObs * eObs) / v
	if sigV < 1e-4 {
		sigV = 1e-4
	}
	target2 := sigEObs * eObs

	for iter := 0; iter < 200; iter++ {
		vs := sigV * sqrtT
		d1 := (math.Log(v/d) + (r+0.5*sigV*sigV)*t) / vs
		d2 := d1 - vs
		nd1 := special.NormCDF(d1)
		nd2 := special.NormCDF(d2)
		npd1 := special.NormPDF(d1)

		f1 := v*nd1 - dfD*nd2 - eObs
		f2 := nd1*sigV*v - target2
		if math.Abs(f1) <= 1e-13*math.Max(1.0, eObs) && math.Abs(f2) <= 1e-13*math.Max(1.0, target2) {
			return v, sigV, true
		}

		// Analytical Jacobian
		j11 := nd1
		j12 := v * sqrtT * npd1
		j21 := sigV*nd1 + npd1/sqrtT
		j22 := v*nd1 - v*d2*npd1

		det := j11*j22 - j12*j21
		if math.Abs(det) < 1e-18 || math.IsNaN(det) {
			return v, sigV, false
		}
		dv := (-f1*j22 + f2*j12) / det
		dsig := (-j11*f2 + j21*f1) / det

		alpha := 1.0
		for alpha > 1e-6 {
			vn := v + alpha*dv
			sn := sigV + alpha*dsig
			if vn > 1e-12 && sn > 1e-8 && sn < 20.0 {
				v = vn
				sigV = sn
				break
			}
			alpha *= 0.5
		}
		if alpha <= 1e-6 {
			return v, sigV, false
		}
	}
	return v, sigV, false
}
