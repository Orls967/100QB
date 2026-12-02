package linalg

// SymBand represents an n x n symmetric banded matrix with half-bandwidth b.
// Element (i, j) for i <= j and j-i <= b is stored at data[i*(b+1) + (j-i)].
type SymBand struct {
	N    int
	B    int
	Data []float64
}

func NewSymBand(n, b int) *SymBand {
	if b < 0 {
		b = 0
	}
	if b >= n {
		b = n - 1
	}
	return &SymBand{
		N:    n,
		B:    b,
		Data: make([]float64, n*(b+1)),
	}
}

func (m *SymBand) Add(i, j int, val float64) {
	if i > j {
		i, j = j, i
	}
	d := j - i
	if d <= m.B {
		m.Data[i*(m.B+1)+d] += val
	}
}

func (m *SymBand) Get(i, j int) float64 {
	if i < 0 || j < 0 || i >= m.N || j >= m.N {
		return 0.0
	}
	if i > j {
		i, j = j, i
	}
	d := j - i
	if d > m.B {
		return 0.0
	}
	return m.Data[i*(m.B+1)+d]
}

// TraceASigma computes tr(A * Sigma) in O(n) for symmetric tridiagonal Sigma
// with constant diagonal d0 and off-diagonal d1.
func TraceASigma(a *SymBand, d0, d1 float64) float64 {
	n := a.N
	sum := 0.0
	for i := 0; i < n; i++ {
		term := float64(a.Get(i, i) * d0)
		if i > 0 {
			term = float64(a.Get(i, i-1)*d1) + term
		}
		if i+1 < n {
			term = float64(a.Get(i, i+1)*d1) + term
		}
		sum += term
	}
	return sum
}

// VarQuadratic computes 2 * tr(A * Sigma * A * Sigma) in O(n * b) without dense matrices.
func VarQuadratic(a *SymBand, d0, d1 float64) float64 {
	n := a.N
	b := a.B
	bSum := b + 1
	tr := 0.0
	for i := 0; i < n; i++ {
		kMin := i - bSum
		if kMin < 0 {
			kMin = 0
		}
		kMax := i + bSum
		if kMax >= n {
			kMax = n - 1
		}
		for k := kMin; k <= kMax; k++ {
			bik := float64(a.Get(i, k)*d0) + float64(a.Get(i, k-1)*d1) + float64(a.Get(i, k+1)*d1)
			bki := float64(a.Get(k, i)*d0) + float64(a.Get(k, i-1)*d1) + float64(a.Get(k, i+1)*d1)
			tr = float64(bik*bki) + tr
		}
	}
	return 2.0 * tr
}
