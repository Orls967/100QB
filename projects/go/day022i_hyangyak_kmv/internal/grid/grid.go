package grid

import (
	"fmt"
	"hyangyak/internal/fixedpoint"
	"hyangyak/internal/merton"
	"hyangyak/internal/newton2d"
	"hyangyak/internal/noise"
	"hyangyak/internal/rng"
	"math"
	"strconv"
	"sync"
)

const LockedSeed uint64 = 2026121135

// ParamSet defines one parameter point in the 43,200-set grid.
type ParamSet struct {
	Idx   int
	ID    string
	LIdx  int
	SIdx  int
	TIdx  int
	RIdx  int
	L     float64
	SigV  float64
	T     float64
	R     float64
}

// SetResult holds all exact and noisy metrics for one parameter set.
type SetResult struct {
	Spec                   ParamSet
	ETrue                  float64
	SigETrue               float64
	DDTrue                 float64
	PDTrue                 float64
	IterExact              int
	ExactConverged         bool
	VEst                   float64
	SigVEst                float64
	DDEst                  float64
	ContractionRateObs     float64
	ContractionRateTheory  float64
	DeltaFDErr             float64
	Newton2DErr            float64
	Newton2DConverged      bool
	NoArbErr               float64
	ScaleInvErr            float64
	DDSlope                float64
	NuRows                 [6]noise.NuMetrics
	TotalSolves            int
	UnexpectedNaNCount     int
}

var (
	AllTs = []float64{0.25, 0.5, 0.75, 1, 1.5, 2, 3, 4, 5, 7, 10, 15}
	AllRs = []float64{0, 0.01, 0.03, 0.05, 0.08}
)

// BuildFullSpecs returns all 30 x 24 x 12 x 5 = 43,200 parameter sets.
func BuildFullSpecs() []ParamSet {
	specs := make([]ParamSet, 0, 43200)
	idx := 0
	for li := 1; li <= 30; li++ {
		l := float64(li) * 0.05
		for si := 1; si <= 24; si++ {
			sv := float64(si) * 0.05
			for ti, t := range AllTs {
				for ri, r := range AllRs {
					id := fmt.Sprintf("L%02d_S%02d_T%02d_R%02d", li, si, ti, ri)
					specs = append(specs, ParamSet{
						Idx:  idx,
						ID:   id,
						LIdx: li - 1,
						SIdx: si - 1,
						TIdx: ti,
						RIdx: ri,
						L:    l,
						SigV: sv,
						T:    t,
						R:    r,
					})
					idx++
				}
			}
		}
	}
	return specs
}

// BuildMiniSpecs returns a 24-set subset for fast parity, race, and small-mode tests.
func BuildMiniSpecs() []ParamSet {
	all := BuildFullSpecs()
	mini := make([]ParamSet, 0, 24)
	for i := 0; i < len(all); i += 1800 {
		mini = append(mini, all[i])
	}
	return mini
}

func olsSlopeLogLog(xs, ys []float64) float64 {
	var sx, sy, sxx, sxy float64
	n := 0
	for i := range xs {
		if ys[i] <= 0 || math.IsNaN(ys[i]) {
			continue
		}
		lx := math.Log(xs[i])
		ly := math.Log(ys[i])
		sx += lx
		sy += ly
		sxx += lx * lx
		sxy += lx * ly
		n++
	}
	if n < 2 {
		return math.NaN()
	}
	nf := float64(n)
	den := nf*sxx - sx*sx
	if math.Abs(den) < 1e-18 {
		return math.NaN()
	}
	return (nf*sxy - sx*sy) / den
}

func runSet(spec ParamSet, noisyReps int, seed uint64, sc *noise.Scratch, fullAudit bool) SetResult {
	d := spec.L
	e, sigE, nd1, dd, pd := merton.Forward(1.0, spec.SigV, d, spec.R, spec.T)

	// Noiseless solve (SPEC limit: 1000 iterations)
	fp := fixedpoint.Solve(e, sigE, d, spec.R, spec.T)
	cTheory := fixedpoint.ContractionRateAnalytic(1.0, spec.SigV, d, spec.R, spec.T)

	// A3: Delta central finite difference
	const hv = 1e-6
	ePlus, _, _, _, _ := merton.Forward(1.0+hv, spec.SigV, d, spec.R, spec.T)
	eMinus, _, _, _, _ := merton.Forward(1.0-hv, spec.SigV, d, spec.R, spec.T)
	deltaFD := (ePlus - eMinus) / (2.0 * hv)
	deltaFDErr := math.Abs(deltaFD-nd1) / math.Max(1e-12, math.Abs(nd1))

	// A4: Newton 2D comparison on noiseless (no sentinel 1.0)
	var newtonErr float64
	newtonOK := true
	if fullAudit {
		v2d, s2d, ok2d := newton2d.Solve2D(e, sigE, d, spec.R, spec.T)
		newtonOK = ok2d
		newtonErr = math.Max(math.Abs(v2d-1.0), math.Abs(s2d-spec.SigV))
	}

	// A7: No-arbitrage bounds
	dfD := d * math.Exp(-spec.R*spec.T)
	lb := math.Max(1.0-dfD, 0.0)
	noArbErr := 0.0
	if e < lb {
		noArbErr = math.Max(noArbErr, lb-e)
	}
	if e > 1.0 {
		noArbErr = math.Max(noArbErr, e-1.0)
	}
	if fp.SigV > sigE {
		noArbErr = math.Max(noArbErr, fp.SigV-sigE)
	}

	// H10: Scale invariance kappa in {7.3, 0.2} (compares exact iterates honestly)
	scaleInvErr := 0.0
	if fullAudit {
		for _, kappa := range []float64{7.3, 0.2} {
			rs := fixedpoint.Solve(kappa*e, sigE, kappa*d, spec.R, spec.T)
			if rs.Converged != fp.Converged {
				scaleInvErr = math.Max(scaleInvErr, 1.0)
			} else {
				eSig := math.Abs(rs.SigV-fp.SigV) / math.Max(1e-12, fp.SigV)
				eV := math.Abs(rs.V-kappa*fp.V) / math.Max(1e-12, kappa*fp.V)
				eDD := math.Abs(rs.DD-fp.DD) / math.Max(1.0, math.Abs(fp.DD))
				if eSig > scaleInvErr {
					scaleInvErr = eSig
				}
				if eV > scaleInvErr {
					scaleInvErr = eV
				}
				if eDD > scaleInvErr {
					scaleInvErr = eDD
				}
			}
		}
	}

	var nuRows [6]noise.NuMetrics
	nuRows[0] = noise.NuMetrics{
		Nu:         0,
		Reps:       1,
		IterMedian: float64(fp.Iters),
		IterP90:    float64(fp.Iters),
		IterMax:    fp.Iters,
		FailCount:  0,
		FailFrac:   0,
		DDErrMean:  fp.DD - dd,
	}
	if !fp.Converged {
		nuRows[0].FailCount = 1
		nuRows[0].FailFrac = 1
	}

	var nus, sds [5]float64
	for ni := 1; ni <= 5; ni++ {
		nu := noise.NuValues[ni]
		nm := noise.EvalNu(spec.Idx, ni, nu, noisyReps, seed, e, sigE, d, spec.R, spec.T, 1.0, spec.SigV, dd, pd, sc)
		nuRows[ni] = nm
		nus[ni-1] = nu
		sds[ni-1] = nm.DDErrSD
	}
	slope := olsSlopeLogLog(nus[:], sds[:])

	nanCnt := 0
	if math.IsNaN(fp.SigV) || math.IsNaN(fp.V) || math.IsNaN(fp.DD) {
		nanCnt++
	}

	return SetResult{
		Spec:                  spec,
		ETrue:                 e,
		SigETrue:              sigE,
		DDTrue:                dd,
		PDTrue:                pd,
		IterExact:             fp.Iters,
		ExactConverged:        fp.Converged,
		VEst:                  fp.V,
		SigVEst:               fp.SigV,
		DDEst:                 fp.DD,
		ContractionRateObs:    fp.ContractionObs,
		ContractionRateTheory: cTheory,
		DeltaFDErr:            deltaFDErr,
		Newton2DErr:           newtonErr,
		Newton2DConverged:     newtonOK,
		NoArbErr:              noArbErr,
		ScaleInvErr:           scaleInvErr,
		DDSlope:               slope,
		NuRows:                nuRows,
		TotalSolves:           1 + 5*noisyReps,
		UnexpectedNaNCount:    nanCnt,
	}
}

// RunGrid executes all specs across workers goroutines and returns results in canonical order.
func RunGrid(specs []ParamSet, noisyReps, workers int, seed uint64, fullAudit bool) []SetResult {
	if workers < 1 {
		workers = 1
	}
	if workers > len(specs) && len(specs) > 0 {
		workers = len(specs)
	}
	results := make([]SetResult, len(specs))
	var wg sync.WaitGroup
	for w := 0; w < workers; w++ {
		wg.Add(1)
		go func(wid int) {
			defer wg.Done()
			sc := noise.NewScratch(noisyReps)
			for i := wid; i < len(specs); i += workers {
				results[i] = runSet(specs[i], noisyReps, seed, sc, fullAudit)
			}
		}(w)
	}
	wg.Wait()
	return results
}

// ComputeGridChecksum computes canonical FNV-1a 64-bit checksum over all (set, nu) rows.
func ComputeGridChecksum(results []SetResult) string {
	h := rng.FNVOffset64
	buf := make([]byte, 0, 256)
	for _, r := range results {
		for _, nr := range r.NuRows {
			buf = buf[:0]
			buf = append(buf, r.Spec.ID...)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.Nu)...)
			buf = append(buf, ',')
			buf = strconv.AppendInt(buf, int64(r.IterExact), 10)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.IterMedian)...)
			buf = append(buf, ',')
			buf = strconv.AppendInt(buf, int64(nr.IterMax), 10)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.FailFrac)...)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.DDErrMean)...)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.DDErrSD)...)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.DDErrRMSE)...)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.SigVErrSD)...)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.VErrSD)...)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.PDErrSD)...)
			buf = append(buf, '\n')
			h = rng.FNV1a64(h, buf)
		}
	}
	return fmt.Sprintf("%016x", h)
}
