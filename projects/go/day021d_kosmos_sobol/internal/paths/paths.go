package paths

import (
	"fmt"
	"math"
)

const (
	KindStandard = "standard"
	KindBridge   = "bridge"
	KindPCA      = "pca"
)

// AllKinds lists the three Brownian path constructions.
var AllKinds = []string{KindStandard, KindBridge, KindPCA}

// CovarianceMatrix returns the d x d Brownian motion covariance matrix Sigma_ij = min(t_i, t_j)
// where t_i = (i+1)*T/d for i = 0..d-1.
func CovarianceMatrix(d int, T float64) []float64 {
	sigma := make([]float64, d*d)
	dt := T / float64(d)
	for i := 0; i < d; i++ {
		ti := float64(i+1) * dt
		for j := 0; j < d; j++ {
			tj := float64(j+1) * dt
			if ti < tj {
				sigma[i*d+j] = ti
			} else {
				sigma[i*d+j] = tj
			}
		}
	}
	return sigma
}

// Builder precomputes the construction metadata for a given dimension d, horizon T, and kind.
type Builder struct {
	Dim   int
	T     float64
	Kind  string
	Dt    float64
	SqrtD float64

	// Bridge schedule: triples of (leftIdx, midIdx, rightIdx) where 0 represents t=0 (W=0),
	// and 1..d represent t_1..t_d (stored at w[idx-1]).
	bridgeSteps []bridgeStep

	// PCA matrix A (row-major d x d) such that A * A^T = Sigma.
	pcaA []float64
}

type bridgeStep struct {
	left  int
	mid   int
	right int
	wL    float64
	wR    float64
	std   float64
}

// NewBuilder creates a path builder for the specified dimension, horizon T, and construction kind.
func NewBuilder(d int, T float64, kind string) (*Builder, error) {
	dt := T / float64(d)
	b := &Builder{
		Dim:   d,
		T:     T,
		Kind:  kind,
		Dt:    dt,
		SqrtD: math.Sqrt(dt),
	}
	switch kind {
	case KindStandard:
		// No extra precomputation needed.
	case KindBridge:
		b.bridgeSteps = buildBridgeSchedule(d, T)
	case KindPCA:
		b.pcaA = buildPCAMatrix(d, T)
	default:
		return nil, fmt.Errorf("unknown path construction kind: %q", kind)
	}
	return b, nil
}

func buildBridgeSchedule(d int, T float64) []bridgeStep {
	dt := T / float64(d)
	steps := make([]bridgeStep, 0, d)
	// First step: terminal point W_d from W_0 = 0
	steps = append(steps, bridgeStep{
		left:  0,
		mid:   d,
		right: d,
		wL:    0,
		wR:    0,
		std:   math.Sqrt(T),
	})
	// BFS queue of intervals (left, right) to bisect so global modes come first
	type interval struct{ l, r int }
	queue := []interval{{0, d}}
	for len(queue) > 0 {
		cur := queue[0]
		queue = queue[1:]
		if cur.l+1 >= cur.r {
			continue
		}
		m := (cur.l + cur.r) / 2
		tl := float64(cur.l) * dt
		tm := float64(m) * dt
		tr := float64(cur.r) * dt
		span := tr - tl
		steps = append(steps, bridgeStep{
			left:  cur.l,
			mid:   m,
			right: cur.r,
			wL:    (tr - tm) / span,
			wR:    (tm - tl) / span,
			std:   math.Sqrt((tm - tl) * (tr - tm) / span),
		})
		queue = append(queue, interval{cur.l, m}, interval{m, cur.r})
	}
	return steps
}

// buildPCAMatrix computes A = Q * sqrt(Lambda) via symmetric Jacobi eigendecomposition of Sigma,
// with eigenvalues sorted in descending order.
func buildPCAMatrix(d int, T float64) []float64 {
	a := CovarianceMatrix(d, T)
	v := make([]float64, d*d)
	for i := 0; i < d; i++ {
		v[i*d+i] = 1.0
	}

	const maxSweeps = 100
	const tol = 1e-15
	for sweep := 0; sweep < maxSweeps; sweep++ {
		offMax := 0.0
		for p := 0; p < d-1; p++ {
			for q := p + 1; q < d; q++ {
				apq := math.Abs(a[p*d+q])
				if apq > offMax {
					offMax = apq
				}
			}
		}
		if offMax < tol {
			break
		}
		for p := 0; p < d-1; p++ {
			for q := p + 1; q < d; q++ {
				apq := a[p*d+q]
				if math.Abs(apq) < tol {
					continue
				}
				app := a[p*d+p]
				aqq := a[q*d+q]
				tau := (aqq - app) / (2.0 * apq)
				var t float64
				if tau >= 0 {
					t = 1.0 / (tau + math.Sqrt(1.0+tau*tau))
				} else {
					t = -1.0 / (-tau + math.Sqrt(1.0+tau*tau))
				}
				c := 1.0 / math.Sqrt(1.0+t*t)
				s := t * c

				a[p*d+p] = app - t*apq
				a[q*d+q] = aqq + t*apq
				a[p*d+q] = 0.0
				a[q*d+p] = 0.0

				for r := 0; r < d; r++ {
					if r == p || r == q {
						continue
					}
					arp := a[r*d+p]
					arq := a[r*d+q]
					a[r*d+p] = c*arp - s*arq
					a[p*d+r] = a[r*d+p]
					a[r*d+q] = s*arp + c*arq
					a[q*d+r] = a[r*d+q]
				}
				for r := 0; r < d; r++ {
					vrp := v[r*d+p]
					vrq := v[r*d+q]
					v[r*d+p] = c*vrp - s*vrq
					v[r*d+q] = s*vrp + c*vrq
				}
			}
		}
	}

	// Sort eigenvalues descending
	eig := make([]float64, d)
	order := make([]int, d)
	for i := 0; i < d; i++ {
		eig[i] = a[i*d+i]
		if eig[i] < 0 {
			eig[i] = 0
		}
		order[i] = i
	}
	for i := 0; i < d-1; i++ {
		best := i
		for j := i + 1; j < d; j++ {
			if eig[order[j]] > eig[order[best]] {
				best = j
			}
		}
		order[i], order[best] = order[best], order[i]
	}

	matA := make([]float64, d*d)
	for j := 0; j < d; j++ {
		col := order[j]
		sLam := math.Sqrt(eig[col])
		for i := 0; i < d; i++ {
			matA[i*d+j] = v[i*d+col] * sLam
		}
	}
	return matA
}

// Generate transforms d standard normal variates z into Brownian motion values w[0..d-1] at t_1..t_d.
func (b *Builder) Generate(z, w []float64) {
	d := b.Dim
	switch b.Kind {
	case KindStandard:
		acc := 0.0
		for i := 0; i < d; i++ {
			acc += b.SqrtD * z[i]
			w[i] = acc
		}
	case KindBridge:
		// Step 0 sets terminal point W_d
		s0 := b.bridgeSteps[0]
		w[s0.mid-1] = s0.std * z[0]
		for k := 1; k < len(b.bridgeSteps); k++ {
			st := b.bridgeSteps[k]
			wl := 0.0
			if st.left > 0 {
				wl = w[st.left-1]
			}
			wr := w[st.right-1]
			w[st.mid-1] = st.wL*wl + st.wR*wr + st.std*z[k]
		}
	case KindPCA:
		mat := b.pcaA
		for i := 0; i < d; i++ {
			row := mat[i*d : (i+1)*d]
			sum := 0.0
			for j := 0; j < d; j++ {
				sum += row[j] * z[j]
			}
			w[i] = sum
		}
	}
}

// GeneratorMatrix returns the explicit d x d matrix A such that W = A Z and A A^T = Sigma.
func (b *Builder) GeneratorMatrix() []float64 {
	d := b.Dim
	if b.Kind == KindPCA {
		out := make([]float64, d*d)
		copy(out, b.pcaA)
		return out
	}
	mat := make([]float64, d*d)
	z := make([]float64, d)
	w := make([]float64, d)
	for j := 0; j < d; j++ {
		z[j] = 1.0
		b.Generate(z, w)
		for i := 0; i < d; i++ {
			mat[i*d+j] = w[i]
		}
		z[j] = 0.0
	}
	return mat
}

// MaxCovarianceError computes max_{i,j} |(A A^T)_{ij} - Sigma_{ij}|.
func (b *Builder) MaxCovarianceError() float64 {
	d := b.Dim
	matA := b.GeneratorMatrix()
	sigma := CovarianceMatrix(d, b.T)
	maxErr := 0.0
	for i := 0; i < d; i++ {
		for j := i; j < d; j++ {
			dot := 0.0
			for k := 0; k < d; k++ {
				dot += matA[i*d+k] * matA[j*d+k]
			}
			err := math.Abs(dot - sigma[i*d+j])
			if err > maxErr {
				maxErr = err
			}
		}
	}
	return maxErr
}
