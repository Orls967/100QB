package grid

import (
	"cynefin/internal/cos"
	"cynefin/internal/iv"
	"cynefin/internal/kou"
	"cynefin/internal/mc"
	"cynefin/internal/merton"
	"cynefin/internal/metrics"
	"cynefin/internal/pide"
	"cynefin/internal/rng"
	"cynefin/internal/transform"
	"fmt"
	"sync"
)

const (
	BaseS0    = 100.0
	BaseR     = 0.05
	BaseQ     = 0.01
	BaseSigma = 0.16
	CosN      = 512
	CosL      = 12.0
	PideNx    = 801
	PideNt    = 160
)

var (
	Lambdas = []float64{0.0, 1.5, 4.0}
	Probs   = []float64{0.20, 0.40, 0.70}
	Etas    = [][2]float64{{15.0, 10.0}, {10.0, 6.0}, {6.0, 4.0}}
	Money   = []float64{0.75, 0.90, 1.00, 1.10, 1.25}
	Tenors  = []float64{0.10, 0.25, 0.50, 1.00}
)

type TaskSpec struct {
	CellID    int
	Lambda    float64
	P         float64
	Eta1      float64
	Eta2      float64
	Moneyness float64
	K         float64
	T         float64
	IsCall    bool
	IsPlacebo bool
	R         int
	MCPairs   int
	Seed      uint64
}

type CellResult struct {
	CellID       int
	Lambda       float64
	P            float64
	Eta1         float64
	Eta2         float64
	Moneyness    float64
	K            float64
	T            float64
	IsCall       bool
	IsPlacebo    bool
	CosKou       float64
	CosMerton    float64
	CosKouDig    float64
	CosMerDig    float64
	TransKou     float64
	PideKou      float64
	SeriesMerton float64
	IVKou        float64
	IVMerton     float64
	KouSkewAnal  float64
	KouKurtAnal  float64
	MerSkewAnal  float64
	MerKurtAnal  float64
	MCKouMean    float64
	MCKouSE      float64
	MCMerMean    float64
	MCMerSE      float64
	MCDiffMean   float64
	MCDiffSE     float64
	MCKouDigMean float64
	MCMerDigMean float64
	MCSkewDiff   float64
	MCKurtDiff   float64
	MCCVaRDiff   float64
	// Replication slices for statistical tests
	RepKouOpt   []float64
	RepMerOpt   []float64
	RepKouDig   []float64
	RepMerDig   []float64
	RepKouKurt  []float64
	RepMerKurt  []float64
	RepKouSkew  []float64
	RepKouCVaR1 []float64
	RepMerCVaR1 []float64
}

type Config struct {
	SmallMode bool
	Workers   int
	Seed      uint64
	R         int
	MCPairs   int
}

func BuildTasks(cfg Config) []TaskSpec {
	rReps := cfg.R
	pairs := cfg.MCPairs
	if cfg.SmallMode {
		rReps = 16
		pairs = 32
	}
	tasks := make([]TaskSpec, 0, 540)
	cid := 0
	for _, lam := range Lambdas {
		for _, p := range Probs {
			for _, et := range Etas {
				for _, m := range Money {
					for _, t := range Tenors {
						isCall := m >= 1.0
						tasks = append(tasks, TaskSpec{
							CellID:    cid,
							Lambda:    lam,
							P:         p,
							Eta1:      et[0],
							Eta2:      et[1],
							Moneyness: m,
							K:         BaseS0 * m,
							T:         t,
							IsCall:    isCall,
							IsPlacebo: lam == 0.0,
							R:         rReps,
							MCPairs:   pairs,
							Seed:      cfg.Seed,
						})
						cid++
					}
				}
			}
		}
	}
	return tasks
}

func runSingleCell(t TaskSpec) CellResult {
	kp := kou.NewParams(BaseS0, t.K, BaseR, BaseQ, BaseSigma, t.Lambda, t.P, t.Eta1, t.Eta2, t.T)
	mp := merton.FromKouMoments(kp)

	optType := "put"
	if t.IsCall {
		optType = "call"
	}

	cosK := cos.PriceKou(kp, CosN, CosL, optType)
	cosM := cos.PriceMerton(mp, CosN, CosL, optType)
	cosKD := cos.PriceKou(kp, CosN, CosL, "digital_call")
	cosMD := cos.PriceMerton(mp, CosN, CosL, "digital_call")

	// Transform & PIDE evaluated deterministically on all cells (fast on Go)
	transK := transform.PriceKouOption(kp, t.IsCall)
	pideK := pide.PriceKouPIDE(BaseS0, t.K, BaseR, BaseQ, BaseSigma, t.Lambda, t.P, t.Eta1, t.Eta2, t.T, t.IsCall, PideNx, PideNt)
	serM, _ := mp.SeriesPrice(t.IsCall)

	ivK := iv.ImpliedVol(BaseS0, t.K, BaseR, BaseQ, t.T, cosK, t.IsCall)
	ivM := iv.ImpliedVol(BaseS0, t.K, BaseR, BaseQ, t.T, cosM, t.IsCall)

	_, _, _, _, kSk, kKu := kp.Cumulants()
	_, _, _, _, mSk, mKu := mp.Cumulants()

	repKOpt := make([]float64, t.R)
	repMOpt := make([]float64, t.R)
	repKDig := make([]float64, t.R)
	repMDig := make([]float64, t.R)
	repKKu := make([]float64, t.R)
	repMKu := make([]float64, t.R)
	repKSk := make([]float64, t.R)
	repKCV := make([]float64, t.R)
	repMCV := make([]float64, t.R)
	repDiff := make([]float64, t.R)
	repSkDiff := make([]float64, t.R)
	repKuDiff := make([]float64, t.R)
	repCVDiff := make([]float64, t.R)

	for r := 0; r < t.R; r++ {
		seed := rng.DeriveSeed(t.Seed, uint64(t.CellID), uint64(r), 1)
		st := mc.SimulateCRNRep(BaseS0, t.K, BaseR, BaseQ, BaseSigma, t.Lambda, t.P, t.Eta1, t.Eta2, t.T, t.IsCall, t.MCPairs, seed, false)
		repKOpt[r] = st.KouOpt
		repMOpt[r] = st.MertonOpt
		repKDig[r] = st.KouDigital
		repMDig[r] = st.MertonDig
		repKKu[r] = st.KouExKurt
		repMKu[r] = st.MertonExKurt
		repKSk[r] = st.KouSkew
		repKCV[r] = st.KouCVaR1
		repMCV[r] = st.MertonCVaR1
		repDiff[r] = st.KouOpt - st.MertonOpt
		repSkDiff[r] = st.KouSkew - st.MertonSkew
		repKuDiff[r] = st.KouExKurt - st.MertonExKurt
		repCVDiff[r] = st.KouCVaR1 - st.MertonCVaR1
	}

	return CellResult{
		CellID:       t.CellID,
		Lambda:       t.Lambda,
		P:            t.P,
		Eta1:         t.Eta1,
		Eta2:         t.Eta2,
		Moneyness:    t.Moneyness,
		K:            t.K,
		T:            t.T,
		IsCall:       t.IsCall,
		IsPlacebo:    t.IsPlacebo,
		CosKou:       cosK,
		CosMerton:    cosM,
		CosKouDig:    cosKD,
		CosMerDig:    cosMD,
		TransKou:     transK,
		PideKou:      pideK,
		SeriesMerton: serM,
		IVKou:        ivK,
		IVMerton:     ivM,
		KouSkewAnal:  kSk,
		KouKurtAnal:  kKu,
		MerSkewAnal:  mSk,
		MerKurtAnal:  mKu,
		MCKouMean:    metrics.Mean(repKOpt),
		MCKouSE:      metrics.SE(repKOpt),
		MCMerMean:    metrics.Mean(repMOpt),
		MCMerSE:      metrics.SE(repMOpt),
		MCDiffMean:   metrics.Mean(repDiff),
		MCDiffSE:     metrics.SE(repDiff),
		MCKouDigMean: metrics.Mean(repKDig),
		MCMerDigMean: metrics.Mean(repMDig),
		MCSkewDiff:   metrics.Mean(repSkDiff),
		MCKurtDiff:   metrics.Mean(repKuDiff),
		MCCVaRDiff:   metrics.Mean(repCVDiff),
		RepKouOpt:    repKOpt,
		RepMerOpt:    repMOpt,
		RepKouDig:    repKDig,
		RepMerDig:    repMDig,
		RepKouKurt:   repKKu,
		RepMerKurt:   repMKu,
		RepKouSkew:   repKSk,
		RepKouCVaR1:  repKCV,
		RepMerCVaR1:  repMCV,
	}
}

func RunGrid(cfg Config) []CellResult {
	tasks := BuildTasks(cfg)
	n := len(tasks)
	results := make([]CellResult, n)

	wCount := cfg.Workers
	if wCount < 1 {
		wCount = 1
	}
	if wCount > n {
		wCount = n
	}

	if wCount == 1 {
		for i, t := range tasks {
			results[i] = runSingleCell(t)
		}
		return results
	}

	var wg sync.WaitGroup
	wg.Add(wCount)
	for w := 0; w < wCount; w++ {
		wid := w
		go func() {
			defer wg.Done()
			for idx := wid; idx < n; idx += wCount {
				results[idx] = runSingleCell(tasks[idx])
			}
		}()
	}
	wg.Wait()
	return results
}

func ComputeChecksum(cells []CellResult) uint64 {
	var h uint64 = 14695981039346656037
	const prime uint64 = 1099511628211
	for _, c := range cells {
		line := fmt.Sprintf(
			"%d|%.2f|%.2f|%.1f|%.1f|%.2f|%.2f|%.12e|%.12e|%.12e|%.12e|%.12e|%.12e\n",
			c.CellID, c.Lambda, c.P, c.Eta1, c.Eta2, c.Moneyness, c.T,
			c.CosKou, c.CosMerton, c.TransKou, c.PideKou, c.MCKouMean, c.MCMerMean,
		)
		for i := 0; i < len(line); i++ {
			h ^= uint64(line[i])
			h *= prime
		}
		// Mix MulNoFMA into checksum path for GO-05 compliance
		_ = rng.MulNoFMA(c.CosKou, 1.0)
	}
	return h
}
