package grid

import (
	"dougong/internal/bic"
	"dougong/internal/em"
	"dougong/internal/forward"
	"dougong/internal/hmm"
	"dougong/internal/rng"
	"dougong/internal/viterbi"
	"fmt"
	"math"
	"sort"
	"strconv"
	"strings"
	"sync"
)

// LockedSeed is the deterministic PRNG seed locked in SPEC.md.
const LockedSeed uint64 = 2026121243

// DatasetsPerCell and RestartsPerDataset are locked in SPEC.md.
const (
	DatasetsPerCell    = 24
	RestartsPerDataset = 4
)

// AllRhos, AllSeps, AllTs, and IIDProbs define the locked 39-cell experimental grid.
var (
	AllRhos  = [4]float64{0.60, 0.80, 0.90, 0.97}
	AllSeps  = [3]string{"lemah", "sedang", "kuat"}
	AllTs    = [3]int{100, 200, 400}
	IIDProbs = [3]float64{0.50, 0.30, 0.20}
)

// CellSpec defines one experimental cell in the 39-cell grid.
type CellSpec struct {
	CellID    string
	CellIdx   int
	IsIID     bool
	Rho       float64
	Sep       string
	T         int
	NDatasets int
}

// DatasetResult holds per-dataset outcomes (936 total in full mode).
type DatasetResult struct {
	CellID           string
	DatasetIdx       int
	IsIID            bool
	Rho              float64
	Sep              string
	T                int
	LLTrue           float64
	LLBest           float64
	ItersBest        int
	FracBest         float64
	ErrA             float64
	ViterbiLogProb   float64
	BICK1            float64
	BICK2            float64
	BICChoice        int
	MonoViol         int
	LabelSwapErr     float64
	MaxExpectConsErr float64
	HasNaNInf        bool
	Obs              []int
	BestParams       hmm.Params
}

// CellResult aggregates DatasetsPerCell datasets for one CellSpec.
type CellResult struct {
	CellID             string
	CellIdx            int
	IsIID              bool
	Rho                float64
	Sep                string
	T                  int
	MeanLLTrue         float64
	MeanLLBest         float64
	MeanItersBest      float64
	MeanFracBest       float64
	MeanErrA           float64
	MeanViterbiLogProb float64
	MeanBICK1          float64
	MeanBICK2          float64
	PropBICK2          float64
	TotalMonoViol      int
	MaxLabelSwapErr    float64
	MaxExpectConsErr   float64
	HasNaNInf          bool
	Datasets           []DatasetResult
}

// BuildFullSpecs constructs all 39 locked cells (36 HMM + 3 iid placebo).
func BuildFullSpecs() []CellSpec {
	specs := make([]CellSpec, 0, 39)
	idx := 0
	for ri, rho := range AllRhos {
		for si, sep := range AllSeps {
			for ti, tLen := range AllTs {
				specs = append(specs, CellSpec{
					CellID:    fmt.Sprintf("DG_R%d_S%d_T%d", ri, si, ti),
					CellIdx:   idx,
					IsIID:     false,
					Rho:       rho,
					Sep:       sep,
					T:         tLen,
					NDatasets: DatasetsPerCell,
				})
				idx++
			}
		}
	}
	for ti, tLen := range AllTs {
		specs = append(specs, CellSpec{
			CellID:    fmt.Sprintf("DG_PLB_T%d", ti),
			CellIdx:   idx,
			IsIID:     true,
			Rho:       0.0,
			Sep:       "iid",
			T:         tLen,
			NDatasets: DatasetsPerCell,
		})
		idx++
	}
	return specs
}

// BuildMiniSpecs returns a 6-cell × 4-dataset subset for small mode and parity checks.
func BuildMiniSpecs() []CellSpec {
	full := BuildFullSpecs()
	indices := []int{0, 8, 27, 35, 36, 38}
	mini := make([]CellSpec, 0, len(indices))
	for _, idx := range indices {
		sp := full[idx]
		sp.NDatasets = 4
		mini = append(mini, sp)
	}
	return mini
}

// FormatFloatDet formats a float64 deterministically (9 significant digits).
func FormatFloatDet(v float64) string {
	if math.IsNaN(v) {
		return "NaN"
	}
	if math.IsInf(v, 1) {
		return "Inf"
	}
	if math.IsInf(v, -1) {
		return "-Inf"
	}
	if v == 0.0 {
		return "0.000000000e+00"
	}
	return strconv.FormatFloat(v, 'e', 9, 64)
}

func evalCell(sp CellSpec, fSc *forward.Scratch, vSc *viterbi.Scratch) CellResult {
	var truth hmm.Params
	if !sp.IsIID {
		truth = hmm.TrueParams(sp.Rho, sp.Sep)
	}
	cr := CellResult{
		CellID:   sp.CellID,
		CellIdx:  sp.CellIdx,
		IsIID:    sp.IsIID,
		Rho:      sp.Rho,
		Sep:      sp.Sep,
		T:        sp.T,
		Datasets: make([]DatasetResult, sp.NDatasets),
	}

	var sLLT, sLLB, sIt, sFr, sErrA, sVit, sB1, sB2 float64
	k2Count := 0

	for d := 0; d < sp.NDatasets; d++ {
		rData := rng.New4(LockedSeed, sp.CellIdx, d, 1000)
		var obs []int
		var llTrue float64
		if sp.IsIID {
			obs = hmm.GenerateIIDSequence(IIDProbs[:], sp.T, rData)
			_, llTrue, _ = bic.K1ClosedFormMLE(obs, hmm.MSymbols)
		} else {
			obs = hmm.GenerateHMMSequence(truth, sp.T, rData)
			var ok bool
			llTrue, ok = forward.ScaledForward(truth, obs, fSc)
			if !ok {
				cr.HasNaNInf = true
			}
		}

		// Run 4 EM restarts
		var restarts [RestartsPerDataset]em.Result
		bestIdx := 0
		totalMono := 0
		hasNaN := false
		for s := 0; s < RestartsPerDataset; s++ {
			rInit := rng.New4(LockedSeed, sp.CellIdx, d, s)
			initP := em.InitRandomDirichlet3(hmm.KStates, hmm.MSymbols, rInit)
			res := em.RunBaumWelch(initP, obs, fSc)
			restarts[s] = res
			totalMono += res.MonoViol
			if res.HasNaNInf || !hmm.CheckStochastic(res.Params, 1e-10) {
				hasNaN = true
			}
			if res.LogL > restarts[bestIdx].LogL {
				bestIdx = s
			}
		}
		best := restarts[bestIdx]
		withinCount := 0
		for s := 0; s < RestartsPerDataset; s++ {
			if best.LogL-restarts[s].LogL <= 1e-6 {
				withinCount++
			}
		}
		fracBest := float64(withinCount) / float64(RestartsPerDataset)

		// Label alignment & err_A
		errA := 0.0
		if !sp.IsIID {
			_, errA = hmm.AlignAndErrA(best.Params, truth)
		}

		// Viterbi on best model
		vitLP, _ := viterbi.Decode(best.Params, obs, vSc)
		if math.IsNaN(vitLP) || math.IsInf(vitLP, 0) {
			hasNaN = true
		}

		// Label invariance check (H8): swap states of best model and re-evaluate ScaledForward
		swapped := hmm.SwapStates(best.Params)
		llSwap, okSwap := forward.ScaledForward(swapped, obs, fSc)
		swapErr := math.Abs(llSwap - best.LogL)
		if !okSwap || math.IsNaN(swapErr) {
			hasNaN = true
		}

		// BIC K=1 vs K=2
		_, _, bic1 := bic.K1ClosedFormMLE(obs, hmm.MSymbols)
		bic2 := bic.Compute(best.LogL, bic.NumParams(hmm.KStates, hmm.MSymbols), sp.T)
		choice := bic.SelectModel(bic1, bic2)
		if choice == 2 {
			k2Count++
		}

		if fSc.MaxExpectConsErr > cr.MaxExpectConsErr {
			cr.MaxExpectConsErr = fSc.MaxExpectConsErr
		}
		if swapErr > cr.MaxLabelSwapErr {
			cr.MaxLabelSwapErr = swapErr
		}
		cr.TotalMonoViol += totalMono
		if hasNaN {
			cr.HasNaNInf = true
		}

		dr := DatasetResult{
			CellID:           sp.CellID,
			DatasetIdx:       d,
			IsIID:            sp.IsIID,
			Rho:              sp.Rho,
			Sep:              sp.Sep,
			T:                sp.T,
			LLTrue:           llTrue,
			LLBest:           best.LogL,
			ItersBest:        best.Iters,
			FracBest:         fracBest,
			ErrA:             errA,
			ViterbiLogProb:   vitLP,
			BICK1:            bic1,
			BICK2:            bic2,
			BICChoice:        choice,
			MonoViol:         totalMono,
			LabelSwapErr:     swapErr,
			MaxExpectConsErr: fSc.MaxExpectConsErr,
			HasNaNInf:        hasNaN,
			Obs:              obs,
			BestParams:       best.Params,
		}
		cr.Datasets[d] = dr

		sLLT += llTrue
		sLLB += best.LogL
		sIt += float64(best.Iters)
		sFr += fracBest
		sErrA += errA
		sVit += vitLP
		sB1 += bic1
		sB2 += bic2
	}

	nf := float64(sp.NDatasets)
	cr.MeanLLTrue = sLLT / nf
	cr.MeanLLBest = sLLB / nf
	cr.MeanItersBest = sIt / nf
	cr.MeanFracBest = sFr / nf
	cr.MeanErrA = sErrA / nf
	cr.MeanViterbiLogProb = sVit / nf
	cr.MeanBICK1 = sB1 / nf
	cr.MeanBICK2 = sB2 / nf
	cr.PropBICK2 = float64(k2Count) / nf
	return cr
}

// RunGrid executes cells in parallel with static worker partitioning and sorts by CellID.
func RunGrid(specs []CellSpec, workers int) []CellResult {
	if workers < 1 {
		workers = 1
	}
	if workers > len(specs) && len(specs) > 0 {
		workers = len(specs)
	}
	results := make([]CellResult, len(specs))
	maxT := 400
	for _, s := range specs {
		if s.T > maxT {
			maxT = s.T
		}
	}

	var wg sync.WaitGroup
	for w := 0; w < workers; w++ {
		wg.Add(1)
		go func(wid int) {
			defer wg.Done()
			fSc := forward.NewScratch(maxT, hmm.KStates, hmm.MSymbols)
			vSc := viterbi.NewScratch(maxT, hmm.KStates)
			for i := wid; i < len(specs); i += workers {
				results[i] = evalCell(specs[i], fSc, vSc)
			}
		}(w)
	}
	wg.Wait()

	sort.Slice(results, func(i, j int) bool {
		return results[i].CellID < results[j].CellID
	})
	return results
}

// ComputeGridChecksum computes a canonical 64-bit FNV-1a checksum over ID-sorted cell results.
func ComputeGridChecksum(cells []CellResult) string {
	sorted := make([]CellResult, len(cells))
	copy(sorted, cells)
	sort.Slice(sorted, func(i, j int) bool {
		return sorted[i].CellID < sorted[j].CellID
	})

	const offset64 uint64 = 14695981039346656037
	const prime64 uint64 = 1099511628211
	h := offset64
	writeStr := func(s string) {
		for i := 0; i < len(s); i++ {
			h ^= uint64(s[i])
			h *= prime64
		}
		h ^= uint64('\n')
		h *= prime64
	}

	var sb strings.Builder
	for _, c := range sorted {
		sb.Reset()
		sb.WriteString(c.CellID)
		sb.WriteByte('|')
		sb.WriteString(FormatFloatDet(c.MeanLLTrue))
		sb.WriteByte('|')
		sb.WriteString(FormatFloatDet(c.MeanLLBest))
		sb.WriteByte('|')
		sb.WriteString(FormatFloatDet(c.MeanItersBest))
		sb.WriteByte('|')
		sb.WriteString(FormatFloatDet(c.MeanFracBest))
		sb.WriteByte('|')
		sb.WriteString(FormatFloatDet(c.MeanErrA))
		sb.WriteByte('|')
		sb.WriteString(FormatFloatDet(c.MeanViterbiLogProb))
		sb.WriteByte('|')
		sb.WriteString(FormatFloatDet(c.MeanBICK1))
		sb.WriteByte('|')
		sb.WriteString(FormatFloatDet(c.MeanBICK2))
		sb.WriteByte('|')
		sb.WriteString(FormatFloatDet(c.PropBICK2))
		writeStr(sb.String())
	}
	return fmt.Sprintf("%016x", h)
}
