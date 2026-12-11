package expm

import (
	"math"
	"tanomoshi/internal/linalg"
)

// Work holds pre-allocated buffers for matrix exponential computations.
type Work struct {
	Scaled []float64
	Term   []float64
	Next   []float64
	Acc    []float64
	Tmp    []float64
}

// NewWork allocates buffers for matrices up to maxN x maxN.
func NewWork(maxN int) *Work {
	sz := maxN * maxN
	return &Work{
		Scaled: make([]float64, sz),
		Term:   make([]float64, sz),
		Next:   make([]float64, sz),
		Acc:    make([]float64, sz),
		Tmp:    make([]float64, sz),
	}
}

// ExpmTaylor computes exp(m) via scaling and squaring with Taylor series of order 20.
func ExpmTaylor(m []float64, n int, ws *Work) []float64 {
	sz := n * n
	norm := linalg.NormInf(m, n)
	s := 0
	scale := 1.0
	for norm*scale > 0.5 && s < 40 {
		s++
		scale *= 0.5
	}
	for i := 0; i < sz; i++ {
		ws.Scaled[i] = m[i] * scale
	}
	linalg.SetIdentity(ws.Acc, n)
	linalg.SetIdentity(ws.Term, n)
	for k := 1; k <= 20; k++ {
		linalg.MulInto(ws.Next, ws.Term, ws.Scaled, n)
		invK := 1.0 / float64(k)
		for i := 0; i < sz; i++ {
			ws.Term[i] = ws.Next[i] * invK
			ws.Acc[i] += ws.Term[i]
		}
	}
	for i := 0; i < s; i++ {
		linalg.MulInto(ws.Tmp, ws.Acc, ws.Acc, n)
		copy(ws.Acc[:sz], ws.Tmp[:sz])
	}
	out := make([]float64, sz)
	copy(out, ws.Acc[:sz])
	return out
}

// ExpmTaylorInto writes exp(m) into dst without allocating.
func ExpmTaylorInto(dst, m []float64, n int, ws *Work) {
	sz := n * n
	norm := linalg.NormInf(m, n)
	s := 0
	scale := 1.0
	for norm*scale > 0.5 && s < 40 {
		s++
		scale *= 0.5
	}
	for i := 0; i < sz; i++ {
		ws.Scaled[i] = m[i] * scale
	}
	linalg.SetIdentity(ws.Acc, n)
	linalg.SetIdentity(ws.Term, n)
	for k := 1; k <= 20; k++ {
		linalg.MulInto(ws.Next, ws.Term, ws.Scaled, n)
		invK := 1.0 / float64(k)
		for i := 0; i < sz; i++ {
			ws.Term[i] = ws.Next[i] * invK
			ws.Acc[i] += ws.Term[i]
		}
	}
	for i := 0; i < s; i++ {
		linalg.MulInto(ws.Tmp, ws.Acc, ws.Acc, n)
		copy(ws.Acc[:sz], ws.Tmp[:sz])
	}
	copy(dst[:sz], ws.Acc[:sz])
}

// ExpmUniformize computes exp(h*Q) via uniformization as an independent method (A2).
func ExpmUniformize(q []float64, h float64, n int) ([]float64, int) {
	sz := n * n
	lambda := 0.0
	for i := 0; i < n; i++ {
		v := math.Abs(q[i*n+i])
		if v > lambda {
			lambda = v
		}
	}
	out := make([]float64, sz)
	if lambda == 0 || h == 0 {
		linalg.SetIdentity(out, n)
		return out, 0
	}
	pUnif := make([]float64, sz)
	for i := 0; i < n; i++ {
		for j := 0; j < n; j++ {
			pUnif[i*n+j] = q[i*n+j] / lambda
		}
		pUnif[i*n+i] += 1.0
	}
	lh := lambda * h
	weight := math.Exp(-lh)
	tail := 1.0 - weight
	powP := make([]float64, sz)
	nextP := make([]float64, sz)
	linalg.SetIdentity(powP, n)
	for i := 0; i < sz; i++ {
		out[i] = weight * powP[i]
	}
	k := 0
	for tail > 1e-15 && k < 10000 {
		k++
		weight *= lh / float64(k)
		tail -= weight
		linalg.MulInto(nextP, powP, pUnif, n)
		copy(powP, nextP)
		for i := 0; i < sz; i++ {
			out[i] += weight * powP[i]
		}
	}
	return out, k
}
