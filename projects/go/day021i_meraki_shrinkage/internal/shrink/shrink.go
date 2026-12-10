package shrink

import (
	"fmt"
	"math"

	"github.com/Orls967/100QB/go/day021i_meraki_shrinkage/internal/rng"
)

const (
	StructFactor   = "FACTOR"
	StructToeplitz = "TOEPLITZ"
	StructIsoPlb   = "ISO_PLB"
)

var AllStructures = []string{StructFactor, StructToeplitz, StructIsoPlb}

// BuildPopulation constructs one of the three synthetic p x p population covariance matrices.
func BuildPopulation(name string, p int) ([]float64, error) {
	sig := make([]float64, p*p)
	linspace := func(lo, hi float64, idx int) float64 {
		if p == 1 {
			return lo
		}
		return lo + (hi-lo)*float64(idx)/float64(p-1)
	}
	switch name {
	case StructFactor:
		const sigmaM = 0.18
		beta := make([]float64, p)
		psi := make([]float64, p)
		for i := 0; i < p; i++ {
			beta[i] = linspace(0.6, 1.4, i)
			psi[i] = linspace(0.10, 0.25, i)
		}
		for i := 0; i < p; i++ {
			for j := 0; j < p; j++ {
				v := sigmaM * sigmaM * beta[i] * beta[j]
				if i == j {
					v += psi[i] * psi[i]
				}
				sig[i*p+j] = v
			}
		}
	case StructToeplitz:
		const rho = 0.65
		vols := make([]float64, p)
		for i := 0; i < p; i++ {
			vols[i] = linspace(0.15, 0.30, i)
		}
		for i := 0; i < p; i++ {
			for j := 0; j < p; j++ {
				dist := i - j
				if dist < 0 {
					dist = -dist
				}
				sig[i*p+j] = vols[i] * vols[j] * math.Pow(rho, float64(dist))
			}
		}
	case StructIsoPlb:
		const sigma0 = 0.20
		for i := 0; i < p; i++ {
			sig[i*p+i] = sigma0 * sigma0
		}
	default:
		return nil, fmt.Errorf("unknown population structure: %q", name)
	}
	return sig, nil
}

// Trace returns tr(A).
func Trace(a []float64, p int) float64 {
	s := 0.0
	for i := 0; i < p; i++ {
		s += a[i*p+i]
	}
	return s
}

// InnerP computes <A, B>_p = tr(A B^T) / p.
func InnerP(a, b []float64, p int) float64 {
	s := 0.0
	for i := 0; i < p*p; i++ {
		s += a[i] * b[i]
	}
	return s / float64(p)
}

// FrobNormSqDiff computes ||A - B||_p^2 = tr((A-B)(A-B)^T) / p.
func FrobNormSqDiff(a, b []float64, p int) float64 {
	s := 0.0
	for i := 0; i < p*p; i++ {
		d := a[i] - b[i]
		s += d * d
	}
	return s / float64(p)
}

// ExactOracle computes the closed-form Gaussian i.i.d. Ledoit-Wolf (2004) oracle quantities.
func ExactOracle(sigma []float64, p, T int) (mu, alpha2, beta2, deltaPop float64) {
	trS := Trace(sigma, p)
	mu = trS / float64(p)
	trS2 := InnerP(sigma, sigma, p) * float64(p) // tr(Sigma^2)

	// alpha^2 = ||Sigma - mu I||_p^2 = tr(Sigma^2)/p - mu^2
	alpha2 = trS2/float64(p) - mu*mu
	if alpha2 < 0 && alpha2 > -1e-15 {
		alpha2 = 0
	}
	// beta_exact^2 = (tr(Sigma^2) + (tr Sigma)^2) / (T * p)
	beta2 = (trS2 + trS*trS) / (float64(T) * float64(p))
	if alpha2+beta2 > 0 {
		deltaPop = beta2 / (alpha2 + beta2)
	} else {
		deltaPop = 1.0
	}
	return mu, alpha2, beta2, deltaPop
}

// GenerateGaussianSample draws T i.i.d. vectors x_t = L z_t ~ N(0, Sigma) stored row-major T x p.
func GenerateGaussianSample(L []float64, p, T int, gen *rng.Xoshiro256PP) []float64 {
	X := make([]float64, T*p)
	z := make([]float64, p)
	for t := 0; t < T; t++ {
		for j := 0; j < p; j++ {
			z[j] = gen.NextNormal()
		}
		row := X[t*p : (t+1)*p]
		for i := 0; i < p; i++ {
			s := 0.0
			lRow := L[i*p : i*p+i+1]
			for k := 0; k <= i; k++ {
				s += lRow[k] * z[k]
			}
			row[i] = s
		}
	}
	return X
}

// SampleCovariance computes S = (1/T) X^T X (mean-zero convention per Ledoit-Wolf 2004 Sec 3).
func SampleCovariance(X []float64, T, p int) []float64 {
	S := make([]float64, p*p)
	invT := 1.0 / float64(T)
	for t := 0; t < T; t++ {
		xt := X[t*p : (t+1)*p]
		for i := 0; i < p; i++ {
			xi := xt[i]
			sRow := S[i*p : (i+1)*p]
			for j := i; j < p; j++ {
				sRow[j] += xi * xt[j]
			}
		}
	}
	for i := 0; i < p; i++ {
		for j := i; j < p; j++ {
			v := S[i*p+j] * invT
			S[i*p+j] = v
			S[j*p+i] = v
		}
	}
	return S
}

// LedoitWolf computes the analytic Ledoit-Wolf (2004) shrinkage intensity and estimator.
func LedoitWolf(X, S []float64, T, p int) (deltaLW, mVal, d2, b2 float64, sigmaLW []float64) {
	mVal = Trace(S, p) / float64(p)
	sFrobSq := InnerP(S, S, p) * float64(p) // ||S||_F^2
	d2 = sFrobSq/float64(p) - mVal*mVal
	if d2 < 0 {
		d2 = 0
	}

	// Exact identity: sum_t ||x_t x_t^T - S||_F^2 = sum_t (||x_t||_2^2)^2 - T * ||S||_F^2
	sumNorm4 := 0.0
	for t := 0; t < T; t++ {
		xt := X[t*p : (t+1)*p]
		n2 := 0.0
		for j := 0; j < p; j++ {
			n2 += xt[j] * xt[j]
		}
		sumNorm4 += n2 * n2
	}
	bBar2 := (sumNorm4 - float64(T)*sFrobSq) / (float64(T) * float64(T) * float64(p))
	if bBar2 < 0 {
		bBar2 = 0
	}
	b2 = math.Min(bBar2, d2)
	if d2 > 0 {
		deltaLW = b2 / d2
	} else {
		deltaLW = 1.0
	}
	if deltaLW > 1.0 {
		deltaLW = 1.0
	} else if deltaLW < 0.0 {
		deltaLW = 0.0
	}

	sigmaLW = make([]float64, p*p)
	oneMinus := 1.0 - deltaLW
	for i := 0; i < p; i++ {
		for j := 0; j < p; j++ {
			v := oneMinus * S[i*p+j]
			if i == j {
				v += deltaLW * mVal
			}
			sigmaLW[i*p+j] = v
		}
	}
	return deltaLW, mVal, d2, b2, sigmaLW
}

// SampleOracle computes the finite-sample oracle intensity clipped to [0, 1].
func SampleOracle(S, sigma []float64, mVal float64, p int) float64 {
	num := 0.0
	den := 0.0
	for i := 0; i < p; i++ {
		for j := 0; j < p; j++ {
			sij := S[i*p+j]
			sm := sij
			if i == j {
				sm -= mVal
			}
			num += (sij - sigma[i*p+j]) * sm
			den += sm * sm
		}
	}
	if den <= 0 {
		return 1.0
	}
	d := num / den
	if d < 0 {
		return 0
	}
	if d > 1 {
		return 1
	}
	return d
}

// OracleMatrix returns Sigma* = deltaPop * mu * I + (1 - deltaPop) * S.
func OracleMatrix(S []float64, mu, deltaPop float64, p int) []float64 {
	out := make([]float64, p*p)
	oneMinus := 1.0 - deltaPop
	for i := 0; i < p; i++ {
		for j := 0; j < p; j++ {
			v := oneMinus * S[i*p+j]
			if i == j {
				v += deltaPop * mu
			}
			out[i*p+j] = v
		}
	}
	return out
}
