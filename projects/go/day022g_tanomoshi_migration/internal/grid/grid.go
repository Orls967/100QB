package grid

import (
	"fmt"
	"math"
	"sync"
	"tanomoshi/internal/cohort"
	"tanomoshi/internal/embed"
	"tanomoshi/internal/expm"
	"tanomoshi/internal/generator"
	"tanomoshi/internal/linalg"
	"tanomoshi/internal/logm"
	"tanomoshi/internal/metrics"
	"tanomoshi/internal/repair"
	"tanomoshi/internal/rng"
)

// CellSpec defines one experimental cell in the 768-cell grid.
type CellSpec struct {
	Idx     int
	ID      string
	GroupID string
	Family  generator.Family
	K       int
	H       float64
	DScale  float64
	N       int64
}

// CellResult holds all computed metrics and audit counters for one cell.
type CellResult struct {
	Spec                  CellSpec `json:"-"`
	CellID                string   `json:"cell_id"`
	GroupID               string   `json:"group_id"`
	Family                string   `json:"family"`
	K                     int      `json:"K"`
	H                     float64  `json:"h"`
	DScale                float64  `json:"dscale"`
	N                     int64    `json:"N"`
	Replications          int      `json:"replications"`
	FailCount             int      `json:"fail_count"`
	FailRate              float64  `json:"fail_rate"`
	FailDetNonPosRate     float64  `json:"fail_det_nonpos_rate"`
	FailLogNonRealRate    float64  `json:"fail_log_nonreal_rate"`
	FailOffDiagNegRate    float64  `json:"fail_offdiag_neg_rate"`
	MarginMedian          float64  `json:"margin_median"`
	MarginP10             float64  `json:"margin_p10"`
	RepairErrMedian       float64  `json:"repair_err_median"`
	RepairErrP90          float64  `json:"repair_err_p90"`
	ZeroDefaultEntryFrac  float64  `json:"zero_default_entry_frac"`
	RoundEmbeddable       bool     `json:"round_embeddable"`
	PopulationLogErr      float64  `json:"population_logerr"`
	PopulationMargin      float64  `json:"population_margin"`
	PopulationExpUnifErr  float64  `json:"-"`
	PopulationStochErr    float64  `json:"-"`
	PopulationLiouville   float64  `json:"-"`
	RoundMaxElemErr       float64  `json:"-"`
	RoundRowSumErr        int64    `json:"-"`
	EstDetEmbedViolations int      `json:"-"`
	EstMaxRoundtripErr    float64  `json:"-"`
	EstDetLUDisagree      int      `json:"-"`
	UnexpectedNaNCount    int      `json:"-"`
}

var (
	AllKs      = []int{4, 6, 8}
	AllHs      = []float64{0.5, 1, 2, 5}
	AllDScales = []float64{1, 3}
	AllNs      = []int64{250, 1000, 2500, 10000, 25000, 100000, 250000, 1000000}
)

func formatH(h float64) string {
	if h == 0.5 {
		return "0.5"
	}
	return fmt.Sprintf("%d", int(h))
}

// BuildFullSpecs returns all 768 cells in canonical order.
func BuildFullSpecs() []CellSpec {
	specs := make([]CellSpec, 0, 768)
	idx := 0
	for _, fam := range generator.AllFamilies {
		for _, k := range AllKs {
			for _, h := range AllHs {
				for _, ds := range AllDScales {
					gid := fmt.Sprintf("%s_K%d_h%s_d%d", fam, k, formatH(h), int(ds))
					for _, n := range AllNs {
						cid := fmt.Sprintf("%s_N%d", gid, n)
						specs = append(specs, CellSpec{
							Idx:     idx,
							ID:      cid,
							GroupID: gid,
							Family:  fam,
							K:       k,
							H:       h,
							DScale:  ds,
							N:       n,
						})
						idx++
					}
				}
			}
		}
	}
	return specs
}

// BuildMiniSpecs returns a 16-cell subset for fast parity and race testing.
func BuildMiniSpecs() []CellSpec {
	specs := make([]CellSpec, 0, 16)
	idx := 0
	for _, fam := range []generator.Family{generator.G1, generator.G2} {
		for _, k := range []int{4, 6} {
			for _, h := range []float64{1, 5} {
				for _, n := range []int64{250, 25000} {
					gid := fmt.Sprintf("%s_K%d_h%s_d3", fam, k, formatH(h))
					cid := fmt.Sprintf("%s_N%d", gid, n)
					specs = append(specs, CellSpec{
						Idx:     idx,
						ID:      cid,
						GroupID: gid,
						Family:  fam,
						K:       k,
						H:       h,
						DScale:  3,
						N:       n,
					})
					idx++
				}
			}
		}
	}
	return specs
}

func runCell(spec CellSpec, reps int, seed uint64, expW *expm.Work, embW *embed.Work, repW *repair.Work, logW *logm.Work) CellResult {
	k := spec.K
	sz := k * k
	q := generator.BuildQ(spec.Family, k, spec.DScale)
	hq := make([]float64, sz)
	for i := 0; i < sz; i++ {
		hq[i] = spec.H * q[i]
	}

	popP := expm.ExpmTaylor(hq, k, expW)
	unifP, _ := expm.ExpmUniformize(q, spec.H, k)
	popExpUnifErr := linalg.MaxAbsDiff(popP, unifP, k)

	// Check stochasticity of popP and generator property of Q (A4)
	stochErr := 0.0
	for i := 0; i < k; i++ {
		rsP := 0.0
		rsQ := 0.0
		for j := 0; j < k; j++ {
			pv := popP[i*k+j]
			if pv < 0 && -pv > stochErr {
				stochErr = -pv
			}
			rsP += pv
			rsQ += q[i*k+j]
			if i != j && q[i*k+j] < 0 && -q[i*k+j] > stochErr {
				stochErr = -q[i*k+j]
			}
		}
		if math.Abs(rsP-1.0) > stochErr {
			stochErr = math.Abs(rsP - 1.0)
		}
		if math.Abs(rsQ) > stochErr {
			stochErr = math.Abs(rsQ)
		}
	}
	for j := 0; j < k; j++ {
		want := 0.0
		if j == k-1 {
			want = 1.0
		}
		if d := math.Abs(popP[(k-1)*k+j] - want); d > stochErr {
			stochErr = d
		}
	}

	// Liouville identity (A5)
	detWork := make([]float64, sz)
	detPop, _ := linalg.DetLU(popP, k, detWork)
	trHQ := 0.0
	for i := 0; i < k; i++ {
		trHQ += hq[i*k+i]
	}
	expTr := math.Exp(trHQ)
	liouvilleErr := math.Abs(detPop-expTr) / expTr

	// Population recovery (A1, H9)
	popRes := embed.Evaluate(popP, k, embW)
	popLogErr := 1.0
	if popRes.LogExists {
		popLogErr = linalg.MaxAbsDiff(embW.L, hq, k)
	}

	// Deterministic largest-remainder rounding matrix (A9)
	pRound := make([]float64, sz)
	counts := make([]int64, k)
	cohort.RoundingMatrix(spec.N, popP, k, pRound, counts)
	roundMaxElemErr := 0.0
	var roundRowSumErr int64
	for i := 0; i < k-1; i++ {
		var rs int64
		for j := 0; j < k; j++ {
			c := int64(math.Round(pRound[i*k+j] * float64(spec.N)))
			rs += c
			if d := math.Abs(pRound[i*k+j] - popP[i*k+j]); d > roundMaxElemErr {
				roundMaxElemErr = d
			}
		}
		if rs != spec.N {
			diff := rs - spec.N
			if diff < 0 {
				diff = -diff
			}
			roundRowSumErr += diff
		}
	}
	roundRes := embed.Evaluate(pRound, k, embW)

	// Replications
	pHat := make([]float64, sz)
	margins := make([]float64, reps)
	repairErrs := make([]float64, reps)
	failCount := 0
	failDet := 0
	failLog := 0
	failOff := 0
	zeroDefTotal := 0
	estDetViol := 0
	estMaxRT := 0.0
	estDetLUDisagree := 0
	nanCount := 0
	liveRows := k - 1

	for rep := 0; rep < reps; rep++ {
		prng := rng.SeedFrom3(seed, spec.Idx, rep)
		cohort.SampleCohortMatrix(spec.N, popP, k, prng, pHat, counts)
		for i := 0; i < liveRows; i++ {
			if pHat[i*k+(k-1)] == 0 {
				zeroDefTotal++
			}
		}

		res := embed.Evaluate(pHat, k, embW)
		if res.UnexpectedNaN {
			nanCount++
		}
		margins[rep] = res.Margin

		if res.Embeddable {
			repairErrs[rep] = 0.0
			if res.Det <= 0 {
				estDetViol++
			}
			if res.RoundtripErr > estMaxRT {
				estMaxRT = res.RoundtripErr
			}
		} else {
			failCount++
			switch res.Cause {
			case embed.CauseDetNonPos:
				failDet++
				// Independent LU check for H10 consistency
				det2, ok2 := linalg.DetLU(pHat, k, detWork)
				if ok2 && det2 > 0 {
					estDetLUDisagree++
				}
			case embed.CauseLogNonReal:
				failLog++
			case embed.CauseOffDiagNeg:
				failOff++
			}
			if res.LogExists {
				repairErrs[rep] = repair.DiagonalAdjustment(embW.L, pHat, k, repW)
			} else {
				repairErrs[rep] = 1.0
			}
		}
	}
	_ = logW

	invReps := 1.0 / float64(reps)
	return CellResult{
		Spec:                  spec,
		CellID:                spec.ID,
		GroupID:               spec.GroupID,
		Family:                string(spec.Family),
		K:                     spec.K,
		H:                     spec.H,
		DScale:                spec.DScale,
		N:                     spec.N,
		Replications:          reps,
		FailCount:             failCount,
		FailRate:              float64(failCount) * invReps,
		FailDetNonPosRate:     float64(failDet) * invReps,
		FailLogNonRealRate:    float64(failLog) * invReps,
		FailOffDiagNegRate:    float64(failOff) * invReps,
		MarginMedian:          metrics.Quantile(margins, 0.50),
		MarginP10:             metrics.Quantile(margins, 0.10),
		RepairErrMedian:       metrics.Quantile(repairErrs, 0.50),
		RepairErrP90:          metrics.Quantile(repairErrs, 0.90),
		ZeroDefaultEntryFrac:  float64(zeroDefTotal) / float64(reps*liveRows),
		RoundEmbeddable:       roundRes.Embeddable,
		PopulationLogErr:      popLogErr,
		PopulationMargin:      popRes.Margin,
		PopulationExpUnifErr:  popExpUnifErr,
		PopulationStochErr:    stochErr,
		PopulationLiouville:   liouvilleErr,
		RoundMaxElemErr:       roundMaxElemErr,
		RoundRowSumErr:        roundRowSumErr,
		EstDetEmbedViolations: estDetViol,
		EstMaxRoundtripErr:    estMaxRT,
		EstDetLUDisagree:      estDetLUDisagree,
		UnexpectedNaNCount:    nanCount,
	}
}

// RunGrid executes all specs in parallel across workers and returns results ordered by cell index.
func RunGrid(specs []CellSpec, reps, workers int, seed uint64) []CellResult {
	if workers < 1 {
		workers = 1
	}
	if workers > len(specs) && len(specs) > 0 {
		workers = len(specs)
	}
	results := make([]CellResult, len(specs))
	var wg sync.WaitGroup
	for w := 0; w < workers; w++ {
		wg.Add(1)
		go func(wid int) {
			defer wg.Done()
			expW := expm.NewWork(8)
			embW := embed.NewWork(8)
			repW := repair.NewWork(8)
			logW := logm.NewWork(8)
			for idx := wid; idx < len(specs); idx += workers {
				results[idx] = runCell(specs[idx], reps, seed, expW, embW, repW, logW)
			}
		}(w)
	}
	wg.Wait()
	return results
}

// ComputeGridChecksum returns the canonical FNV-1a 64-bit hex checksum of the grid results.
func ComputeGridChecksum(results []CellResult) string {
	h := metrics.FNVOffset64
	for _, r := range results {
		line := fmt.Sprintf("%s,%d,%s,%s,%s,%s,%s,%s,%s,%s,%s,%t,%s,%s\n",
			r.CellID, r.FailCount,
			metrics.FormatFloatDet(r.FailRate),
			metrics.FormatFloatDet(r.FailDetNonPosRate),
			metrics.FormatFloatDet(r.FailLogNonRealRate),
			metrics.FormatFloatDet(r.FailOffDiagNegRate),
			metrics.FormatFloatDet(r.MarginMedian),
			metrics.FormatFloatDet(r.MarginP10),
			metrics.FormatFloatDet(r.RepairErrMedian),
			metrics.FormatFloatDet(r.RepairErrP90),
			metrics.FormatFloatDet(r.ZeroDefaultEntryFrac),
			r.RoundEmbeddable,
			metrics.FormatFloatDet(r.PopulationLogErr),
			metrics.FormatFloatDet(r.PopulationMargin),
		)
		h = metrics.FNV1a64(h, []byte(line))
	}
	return fmt.Sprintf("%016x", h)
}
