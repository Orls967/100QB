package mc

import (
	"math"
	"sync"

	"github.com/Orls967/100QB/go/day014e_realized_variance_noise/internal/covar"
	"github.com/Orls967/100QB/go/day014e_realized_variance_noise/internal/estimators"
	"github.com/Orls967/100QB/go/day014e_realized_variance_noise/internal/exact"
	"github.com/Orls967/100QB/go/day014e_realized_variance_noise/internal/jump"
	"github.com/Orls967/100QB/go/day014e_realized_variance_noise/internal/rng"
	"github.com/Orls967/100QB/go/day014e_realized_variance_noise/internal/special"
	"github.com/Orls967/100QB/go/day014e_realized_variance_noise/internal/stats"
)

const BlockSize = 1024

type NoiseSpec string

const (
	NoiseIID    NoiseSpec = "iid"
	NoiseHetero NoiseSpec = "hetero"
	NoiseAR1    NoiseSpec = "ar1"
	NoiseTick   NoiseSpec = "tick"
)

type MarketConfig struct {
	N          int
	T          float64
	Sigma      float64
	Xi         float64
	Omega      float64
	Seasonal   bool
	HasJumps   bool
	JumpLambda float64
	JumpStd    float64
	Noise      NoiseSpec
	AR1Rho     float64
	TickSize   float64
}

func NewMarketConfig(n int, xi float64, hasJumps bool, noise NoiseSpec) MarketConfig {
	const sigma = 0.02
	const tHorizon = 1.0
	dt := tHorizon / float64(n)
	return MarketConfig{
		N:          n,
		T:          tHorizon,
		Sigma:      sigma,
		Xi:         xi,
		Omega:      xi * sigma * math.Sqrt(dt),
		Seasonal:   false,
		HasJumps:   hasJumps,
		JumpLambda: 2.0,
		JumpStd:    0.008,
		Noise:      noise,
		AR1Rho:     0.5,
		TickSize:   0.0005,
	}
}

// SimulatePath fills y (len n+1), r (len n), and returns true integrated variance IV.
func SimulatePath(rGen *rng.Xoshiro256Pp, cfg *MarketConfig, y, r []float64) float64 {
	n := cfg.N
	dt := cfg.T / float64(n)
	sqrtDt := math.Sqrt(dt)

	x := 0.0
	iv := 0.0
	prevEps := 0.0
	if cfg.Noise == NoiseAR1 && cfg.Omega > 0.0 {
		prevEps = cfg.Omega * rGen.NextNormal()
	}

	// Initial observation Y_0
	eps0 := prevEps
	if cfg.Noise == NoiseIID || cfg.Noise == NoiseTick {
		eps0 = cfg.Omega * rGen.NextNormal()
	} else if cfg.Noise == NoiseHetero {
		prof0 := math.Sqrt(1.0 + 0.6)
		eps0 = cfg.Omega * prof0 * rGen.NextNormal()
	}
	y[0] = x + eps0
	if cfg.Noise == NoiseTick && cfg.TickSize > 0.0 {
		y[0] = cfg.TickSize * math.Round(y[0]/cfg.TickSize)
	}

	arScale := math.Sqrt(1.0 - cfg.AR1Rho*cfg.AR1Rho)
	lamDt := cfg.JumpLambda * dt

	for i := 1; i <= n; i++ {
		sig := cfg.Sigma
		prof := 1.0
		if cfg.Seasonal || cfg.Noise == NoiseHetero {
			tMid := (float64(i) - 0.5) * dt
			prof = math.Sqrt(1.0 + 0.6*math.Cos(2.0*math.Pi*tMid/cfg.T))
			if cfg.Seasonal {
				sig = cfg.Sigma * prof
			}
		}
		dx := sig * sqrtDt * rGen.NextNormal()
		iv = float64(sig*sig*dt) + iv
		if cfg.HasJumps && lamDt > 0.0 {
			nj := rGen.NextPoisson(lamDt)
			for j := 0; j < nj; j++ {
				dx += cfg.JumpStd * rGen.NextNormal()
			}
		}
		x += dx

		var eps float64
		switch cfg.Noise {
		case NoiseIID, NoiseTick:
			eps = cfg.Omega * rGen.NextNormal()
		case NoiseHetero:
			eps = cfg.Omega * prof * rGen.NextNormal()
		case NoiseAR1:
			eps = cfg.AR1Rho*prevEps + arScale*cfg.Omega*rGen.NextNormal()
			prevEps = eps
		}
		yi := x + eps
		if cfg.Noise == NoiseTick && cfg.TickSize > 0.0 {
			yi = cfg.TickSize * math.Round(yi/cfg.TickSize)
		}
		y[i] = yi
		r[i-1] = yi - y[i-1]
	}
	return iv
}

type CellMCResult struct {
	Summaries      map[string]stats.EstSummary
	BNSRawReject   float64
	BNSPAReject    float64
	OmegaOomenMean float64
	OmegaRVMean    float64
	PlaceboT       float64
	PlaceboMean    float64
}

// RunCellMC runs nPaths CRN replications across all estimators for a given MarketConfig and tuning params.
func RunCellMC(
	baseSeed, scenarioTag uint64,
	cfg *MarketConfig,
	optPars map[string]int,
	nPaths, workers int,
	computePlacebo bool,
) CellMCResult {
	estNames := []string{"RV", "RV_sparse", "TSRV", "MSRV", "PA", "RK_Parzen", "RK_TH", "BV", "TRV"}
	nEst := len(estNames)

	sStep := optPars["RV_sparse"]
	kTSRV := optPars["TSRV"]
	mMSRV := optPars["MSRV"]
	knPA := optPars["PA"]
	hParz := optPars["RK_Parzen"]
	hTH := optPars["RK_TH"]
	msrvW := covar.MSRVWeights(cfg.N, mMSRV)
	maxH := hParz
	if hTH > maxH {
		maxH = hTH
	}

	vals := make([][]float64, nEst)
	for e := 0; e < nEst; e++ {
		vals[e] = make([]float64, nPaths)
	}
	bnsRawRej := make([]bool, nPaths)
	bnsPARej := make([]bool, nPaths)
	paCICover := make([]int, nPaths)
	omOomen := make([]float64, nPaths)
	omRV := make([]float64, nPaths)
	placeboDiff := make([]float64, nPaths)

	ivTrue := cfg.Sigma * cfg.Sigma * cfg.T
	z95 := special.NormInv(0.975)

	nBlocks := (nPaths + BlockSize - 1) / BlockSize
	w := workers
	if w < 1 {
		w = 1
	}

	var wg sync.WaitGroup
	blockCh := make(chan int, nBlocks)
	for b := 0; b < nBlocks; b++ {
		blockCh <- b
	}
	close(blockCh)

	for wid := 0; wid < w; wid++ {
		wg.Add(1)
		go func() {
			defer wg.Done()
			y := make([]float64, cfg.N+1)
			r := make([]float64, cfg.N)
			prefY := make([]float64, cfg.N+2)
			gammas := make([]float64, maxH+1)

			for bIdx := range blockCh {
				pStart := bIdx * BlockSize
				pEnd := pStart + BlockSize
				if pEnd > nPaths {
					pEnd = nPaths
				}
				for pIdx := pStart; pIdx < pEnd; pIdx++ {
					rGen := rng.NewXoshiro256Pp(rng.PathSeed(baseSeed, scenarioTag, pIdx))
					_ = SimulatePath(rGen, cfg, y, r)
					estimators.FillPrefixY(y, prefY)

					rv := estimators.EvalRV(r)
					rvSp := estimators.EvalSparseRV(y, sStep)
					tsrv := estimators.EvalTSRV(y, rv, kTSRV)
					msrv := estimators.EvalMSRV(y, msrvW)
					pa, _ := estimators.EvalPreAveraging(y, r, prefY, rv, knPA)

					// Compute autocovariances gamma_1 .. gamma_maxH once for both kernels
					for lag := 1; lag <= maxH; lag++ {
						g := 0.0
						limit := cfg.N - lag
						for i := 0; i < limit; i++ {
							g = float64(r[i]*r[i+lag]) + g
						}
						gammas[lag] = g
					}
					rkP := rv
					for lag := 1; lag <= hParz; lag++ {
						wK := covar.ParzenKernel(float64(lag-1) / float64(hParz))
						if wK != 0.0 {
							rkP = float64(2.0*wK*gammas[lag]) + rkP
						}
					}
					rkT := rv
					for lag := 1; lag <= hTH; lag++ {
						wK := covar.TukeyHanningKernel(float64(lag-1) / float64(hTH))
						if wK != 0.0 {
							rkT = float64(2.0*wK*gammas[lag]) + rkT
						}
					}

					bv := jump.BipowerVariation(r)
					trv := jump.ThresholdRV(r, bv, cfg.T)

					vals[0][pIdx] = rv
					vals[1][pIdx] = rvSp
					vals[2][pIdx] = tsrv
					vals[3][pIdx] = msrv
					vals[4][pIdx] = pa
					vals[5][pIdx] = rkP
					vals[6][pIdx] = rkT
					vals[7][pIdx] = bv
					vals[8][pIdx] = trv

					oOom, oRv := estimators.NoiseEstimators(r, rv)
					omOomen[pIdx] = oOom
					omRV[pIdx] = oRv

					// Asymptotic 95% CI coverage for Pre-Averaging
					av := estimators.AsymptoticVariancePA(pa, oOom, cfg.N, knPA)
					if av > 0.0 {
						se := math.Sqrt(av)
						if math.Abs(pa-ivTrue) <= z95*se {
							paCICover[pIdx] = 1
						}
					}

					_, rejRaw := jump.BNSJumpTestRaw(r, rv)
					_, rejPA := jump.BNSJumpTestPreAveraged(prefY, cfg.N, knPA)
					bnsRawRej[pIdx] = rejRaw
					bnsPARej[pIdx] = rejPA

					if computePlacebo {
						// Zero-by-construction CRN label permutation placebo:
						// random symmetric sign +/-1 on (RV_A - RV_B) where RV_A == RV_B?
						// Better: split returns into two symmetric non-overlapping halves or
						// permute estimator labels (TSRV vs PA) with fair coin flip!
						// Under fair coin flip (+1 / -1), E[(TSRV - PA) * sign] == 0 identically!
						sign := 1.0
						if rGen.NextU64()&1 == 1 {
							sign = -1.0
						}
						placeboDiff[pIdx] = sign * (tsrv - pa)
					}
				}
			}
		}()
	}
	wg.Wait()

	summaries := make(map[string]stats.EstSummary, nEst)
	paCov := 0
	for _, c := range paCICover {
		paCov += c
	}
	for idx, name := range estNames {
		covCnt := 0
		if name == "PA" {
			covCnt = paCov
		}
		summaries[name] = stats.Summarize(vals[idx], ivTrue, covCnt)
	}

	rawCnt, paCnt := 0, 0
	var sumOom, sumRv float64
	for i := 0; i < nPaths; i++ {
		if bnsRawRej[i] {
			rawCnt++
		}
		if bnsPARej[i] {
			paCnt++
		}
		sumOom += omOomen[i]
		sumRv += omRV[i]
	}

	pT, pMean := 0.0, 0.0
	if computePlacebo {
		pr := stats.PairedTest(placeboDiff)
		pT = pr.TStat
		pMean = pr.MeanDiff
	}

	return CellMCResult{
		Summaries:      summaries,
		BNSRawReject:   float64(rawCnt) / float64(nPaths),
		BNSPAReject:    float64(paCnt) / float64(nPaths),
		OmegaOomenMean: sumOom / float64(nPaths),
		OmegaRVMean:    sumRv / float64(nPaths),
		PlaceboT:       pT,
		PlaceboMean:    pMean,
	}
}

// RunSignatureMC runs R replications at a given frequency m for A7 signature plot.
func RunSignatureMC(baseSeed, tag uint64, nSub int, sigma, tHorizon, omega float64, nPaths, workers int) (float64, float64) {
	cfg := MarketConfig{
		N:     nSub,
		T:     tHorizon,
		Sigma: sigma,
		Omega: omega,
		Noise: NoiseIID,
	}
	vals := make([]float64, nPaths)
	nBlocks := (nPaths + BlockSize - 1) / BlockSize
	w := workers
	if w < 1 {
		w = 1
	}
	var wg sync.WaitGroup
	ch := make(chan int, nBlocks)
	for b := 0; b < nBlocks; b++ {
		ch <- b
	}
	close(ch)
	for wid := 0; wid < w; wid++ {
		wg.Add(1)
		go func() {
			defer wg.Done()
			y := make([]float64, nSub+1)
			r := make([]float64, nSub)
			for bIdx := range ch {
				pStart := bIdx * BlockSize
				pEnd := pStart + BlockSize
				if pEnd > nPaths {
					pEnd = nPaths
				}
				for pIdx := pStart; pIdx < pEnd; pIdx++ {
					rGen := rng.NewXoshiro256Pp(rng.PathSeed(baseSeed, tag, pIdx))
					_ = SimulatePath(rGen, &cfg, y, r)
					vals[pIdx] = estimators.EvalRV(r)
				}
			}
		}()
	}
	wg.Wait()
	s := stats.Summarize(vals, sigma*sigma*tHorizon, 0)
	return s.Mean, s.SEMean
}

// Unused import guard if exact is referenced elsewhere
var _ = exact.A1ClosedForm
