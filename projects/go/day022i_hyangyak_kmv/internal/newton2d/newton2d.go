package newton2d

import (
	"hyangyak/internal/special"
	"math"
)

const invSqrt2 = 1.0 / math.Sqrt2

// Solve2D solves the 2x2 Merton/KMV system for (V, sigV) via analytical-Jacobian 2D Newton
// in log-coordinates (log V, log sigV) using scaled erfcx for d1 < -4 so det(J) = p*(1-g') > 0
// remains well-conditioned across all leverage/volatility regimes.
func Solve2D(eObs, sigEObs, d, r, t float64) (v, sigV float64, ok bool) {
	if eObs <= 0 || sigEObs <= 0 || d <= 0 || t <= 0 {
		return 0, 0, false
	}
	sqrtT := math.Sqrt(t)
	dfD := d * math.Exp(-r*t)
	logD := math.Log(d)
	logE := math.Log(eObs)
	logTarget2 := math.Log(sigEObs * eObs)

	v0 := eObs + dfD
	s0 := (sigEObs * eObs) / v0
	if s0 < 0.2 {
		s0 = 0.2
	} else if s0 > 1.5 {
		s0 = 1.5
	}
	y := math.Log(s0)

	projectX := func(xStart, yVal float64) float64 {
		sv := math.Exp(yVal)
		vs0 := sv * sqrtT
		drift0 := (r + 0.5*sv*sv) * t
		xv := xStart
		for k := 0; k < 30; k++ {
			d1 := (xv - logD + drift0) / vs0
			d2 := d1 - vs0
			var f1, deriv float64
			if d1 < -4.0 {
				u1 := special.Erfcx(-d1 * invSqrt2)
				u2 := special.Erfcx(-d2 * invSqrt2)
				du := u1 - u2
				if du <= 0 || math.IsNaN(du) {
					xv += 0.5
					continue
				}
				f1 = xv - 0.5*d1*d1 - math.Ln2 + math.Log(du) - logE
				deriv = u1 / du
			} else {
				vv := math.Exp(xv)
				nd1 := special.NormCDF(d1)
				nd2 := special.NormCDF(d2)
				bs := vv*nd1 - dfD*nd2
				if bs <= 0 || nd1 <= 0 {
					xv += 0.5
					continue
				}
				f1 = math.Log(bs) - logE
				deriv = (vv * nd1) / bs
			}
			if math.Abs(f1) <= 1e-14 {
				break
			}
			step := f1 / deriv
			if step > 2.0 {
				step = 2.0
			} else if step < -2.0 {
				step = -2.0
			}
			xv -= step
			if math.Abs(step) <= 1e-14 {
				break
			}
		}
		return xv
	}

	x := projectX(math.Log(v0), y)

	evalLogSystem := func(xv, yv float64) (f1, f2, p, h1, vs, d2 float64, valid bool) {
		sv := math.Exp(yv)
		vv := math.Exp(xv)
		vs = sv * sqrtT
		d1 := (xv - logD + (r+0.5*sv*sv)*t) / vs
		d2 = d1 - vs
		if d1 < -4.0 {
			u1 := special.Erfcx(-d1 * invSqrt2)
			u2 := special.Erfcx(-d2 * invSqrt2)
			du := u1 - u2
			if du <= 0 || math.IsNaN(du) {
				return 0, 0, 0, 0, 0, 0, false
			}
			logBS := xv - 0.5*d1*d1 - math.Ln2 + math.Log(du)
			logNd1V := xv - 0.5*d1*d1 - math.Ln2 + math.Log(u1)
			f1 = logBS - logE
			f2 = logNd1V + yv - logTarget2
			p = u1 / du
			h1 = special.InvMills(d1)
			return f1, f2, p, h1, vs, d2, true
		}
		nd1 := special.NormCDF(d1)
		nd2 := special.NormCDF(d2)
		bs := vv*nd1 - dfD*nd2
		if bs <= 0 || nd1 <= 0 {
			return 0, 0, 0, 0, 0, 0, false
		}
		f1 = math.Log(bs) - logE
		f2 = xv + yv + math.Log(nd1) - logTarget2
		p = (vv * nd1) / bs
		h1 = special.NormPDF(d1) / nd1
		return f1, f2, p, h1, vs, d2, true
	}

	for iter := 0; iter < 80; iter++ {
		f1, f2, p, h1, vs, d2, valid := evalLogSystem(x, y)
		if !valid || math.IsNaN(f1) || math.IsNaN(f2) {
			return math.Exp(x), math.Exp(y), false
		}
		norm := math.Max(math.Abs(f1), math.Abs(f2))
		if norm <= 1e-13 {
			return math.Exp(x), math.Exp(y), true
		}

		// Exact 2x2 analytical Jacobian of (F1, F2) w.r.t. (x=log V, y=log sigV)
		j11 := p
		j12 := p * vs * h1
		j21 := 1.0 + h1/vs
		j22 := 1.0 - d2*h1

		det := j11*j22 - j12*j21
		if math.Abs(det) < 1e-30 || math.IsNaN(det) {
			return math.Exp(x), math.Exp(y), false
		}
		dx := (-f1*j22 + f2*j12) / det
		dy := (-j11*f2 + j21*f1) / det

		if dy > 1.0 {
			dy = 1.0
		} else if dy < -1.0 {
			dy = -1.0
		}

		// Try full 2D Newton step first; if it leaves the curved F1=0 valley, project x onto F1=0 along dy.
		alpha := 1.0
		accepted := false
		for alpha >= 1e-6 {
			yn := y + alpha*dy
			if yn > -18.0 && yn < 4.0 {
				xn := x + alpha*dx
				nf1, nf2, _, _, _, _, okN := evalLogSystem(xn, yn)
				if okN && math.Max(math.Abs(nf1), math.Abs(nf2)) < norm*(1.0-1e-4*alpha) {
					x = xn
					y = yn
					accepted = true
					break
				}
				// Re-project x onto F1(x, yn) = 0 (manifold-projected 2D Newton)
				xp := projectX(xn, yn)
				_, pf2, _, _, _, _, okP := evalLogSystem(xp, yn)
				if okP && math.Abs(pf2) < math.Abs(f2) {
					x = xp
					y = yn
					accepted = true
					break
				}
			}
			alpha *= 0.5
		}
		if !accepted {
			if norm <= 1e-10 {
				return math.Exp(x), math.Exp(y), true
			}
			return math.Exp(x), math.Exp(y), false
		}
	}
	f1, f2, _, _, _, _, valid := evalLogSystem(x, y)
	return math.Exp(x), math.Exp(y), valid && math.Max(math.Abs(f1), math.Abs(f2)) <= 1e-10
}
