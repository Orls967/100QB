package embed

import (
	"math"
	"tanomoshi/internal/expm"
	"tanomoshi/internal/linalg"
	"tanomoshi/internal/logm"
)

// Cause represents the primary reason a transition matrix failed embeddability.
type Cause uint8

const (
	CauseNone Cause = iota
	CauseDetNonPos
	CauseLogNonReal
	CauseOffDiagNeg
)

// Result holds the embeddability evaluation for one K x K matrix.
type Result struct {
	Embeddable      bool
	Cause           Cause
	Det             float64
	LogExists       bool
	Margin          float64
	MaxRowSumErr    float64
	RoundtripErr    float64
	UnexpectedNaN   bool
}

// Work holds pre-allocated buffers for embeddability evaluation.
type Work struct {
	DetWork []float64
	L       []float64
	ExpL    []float64
	LogWork *logm.Work
	ExpWork *expm.Work
}

// NewWork allocates scratch buffers for matrices up to maxN x maxN.
func NewWork(maxN int) *Work {
	sz := maxN * maxN
	return &Work{
		DetWork: make([]float64, sz),
		L:       make([]float64, sz),
		ExpL:    make([]float64, sz),
		LogWork: logm.NewWork(maxN),
		ExpWork: expm.NewWork(maxN),
	}
}

// Evaluate tests whether P is embeddable under the locked operational criteria:
// (i) det(P) > 0, (ii) principal real logarithm L = log(P) exists with ||exp(L) - P||_inf <= 1e-7,
// (iii) off-diagonal L_ij >= -1e-12 and row sum |sum_j L_ij| <= 1e-9.
func Evaluate(p []float64, k int, ws *Work) Result {
	sz := k * k
	if linalg.HasNaNInf(p[:sz]) {
		return Result{UnexpectedNaN: true, Margin: -1.0}
	}
	det, okDet := linalg.DetLU(p, k, ws.DetWork)
	if !okDet || det <= 0 {
		return Result{
			Embeddable: false,
			Cause:      CauseDetNonPos,
			Det:        det,
			LogExists:  false,
			Margin:     -1.0,
		}
	}

	if !logm.LogmDB(ws.L, p, k, ws.LogWork) {
		return Result{
			Embeddable: false,
			Cause:      CauseLogNonReal,
			Det:        det,
			LogExists:  false,
			Margin:     -1.0,
		}
	}

	expm.ExpmTaylorInto(ws.ExpL, ws.L, k, ws.ExpWork)
	rtErr := linalg.MaxAbsDiff(ws.ExpL, p, k)
	if math.IsNaN(rtErr) || rtErr > 1e-7 {
		return Result{
			Embeddable:   false,
			Cause:        CauseLogNonReal,
			Det:          det,
			LogExists:    false,
			Margin:       -1.0,
			RoundtripErr: rtErr,
		}
	}

	minOff := math.Inf(1)
	maxRowErr := 0.0
	for i := 0; i < k; i++ {
		rs := 0.0
		for j := 0; j < k; j++ {
			v := ws.L[i*k+j]
			rs += v
			if i != j && v < minOff {
				minOff = v
			}
		}
		if math.Abs(rs) > maxRowErr {
			maxRowErr = math.Abs(rs)
		}
	}

	if minOff < -1e-12 || maxRowErr > 1e-9 {
		return Result{
			Embeddable:   false,
			Cause:        CauseOffDiagNeg,
			Det:          det,
			LogExists:    true,
			Margin:       minOff,
			MaxRowSumErr: maxRowErr,
			RoundtripErr: rtErr,
		}
	}

	return Result{
		Embeddable:   true,
		Cause:        CauseNone,
		Det:          det,
		LogExists:    true,
		Margin:       minOff,
		MaxRowSumErr: maxRowErr,
		RoundtripErr: rtErr,
	}
}
