package exact

import (
	"math"

	"github.com/Orls967/100QB/go/day014e_realized_variance_noise/internal/covar"
	"github.com/Orls967/100QB/go/day014e_realized_variance_noise/internal/linalg"
	"github.com/Orls967/100QB/go/day014e_realized_variance_noise/internal/special"
)

type ExactEval struct {
	Estimator string
	Param     int
	Mean      float64
	Variance  float64
	Bias      float64
	RMSE      float64
}

// A1ClosedForm returns exact closed-form (E[RV_n], Var(RV_n)) for constant sigma and iid noise.
func A1ClosedForm(n int, sigma, tHorizon, omega float64) (float64, float64) {
	dt := tHorizon / float64(n)
	iv := sigma * sigma * tHorizon
	w2 := omega * omega
	w4 := w2 * w2
	mean := iv + 2.0*float64(n)*w2
	d0 := sigma*sigma*dt + 2.0*w2
	variance := 2.0*float64(n)*d0*d0 + 4.0*float64(n-1)*w4
	return mean, variance
}

// EvalQuadraticExact computes exact (Mean, Variance, Bias, RMSE) of Q = r^T A r via banded algebra.
func EvalQuadraticExact(est string, n, param int, sigma, tHorizon, omega float64) ExactEval {
	var a *linalg.SymBand
	switch est {
	case "RV":
		a = covar.BuildRV(n)
	case "RV_sparse":
		a = covar.BuildSparseRV(n, param)
	case "TSRV":
		a = covar.BuildTSRV(n, param)
	case "MSRV":
		a = covar.BuildMSRV(n, param)
	case "PA":
		a = covar.BuildPreAveraging(n, param)
	case "RK_Parzen":
		a = covar.BuildRealizedKernel(n, param, true)
	case "RK_TH":
		a = covar.BuildRealizedKernel(n, param, false)
	default:
		a = covar.BuildRV(n)
	}
	d0, d1 := covar.TridiagSigma(n, sigma, tHorizon, omega)
	mean := linalg.TraceASigma(a, d0, d1)
	variance := linalg.VarQuadratic(a, d0, d1)
	iv := sigma * sigma * tHorizon
	bias := mean - iv
	rmse := math.Sqrt(bias*bias + variance)
	return ExactEval{
		Estimator: est,
		Param:     param,
		Mean:      mean,
		Variance:  variance,
		Bias:      bias,
		RMSE:      rmse,
	}
}

type OptimalCell struct {
	N           int
	Xi          float64
	Omega       float64
	Winner      string
	WinnerRMSE  float64
	OptimalPars map[string]int
	ExactRMSEs  map[string]float64
}

// OptimizeCell finds exact RMSE-minimizing parameters for each estimator on (n, xi).
func OptimizeCell(n int, xi, sigma, tHorizon float64) OptimalCell {
	dt := tHorizon / float64(n)
	omega := xi * sigma * math.Sqrt(dt)

	optPars := make(map[string]int, 7)
	rmses := make(map[string]float64, 7)

	// 1. RV (no tuning parameter)
	rv := EvalQuadraticExact("RV", n, 1, sigma, tHorizon, omega)
	optPars["RV"] = 1
	rmses["RV"] = rv.RMSE

	if xi == 0.0 {
		// Under zero noise, full-frequency RV is exact UMVUE
		optPars["RV_sparse"] = 1
		rmses["RV_sparse"] = rv.RMSE
		optPars["TSRV"] = 2
		rmses["TSRV"] = EvalQuadraticExact("TSRV", n, 2, sigma, tHorizon, 0.0).RMSE
		optPars["MSRV"] = 2
		rmses["MSRV"] = EvalQuadraticExact("MSRV", n, 2, sigma, tHorizon, 0.0).RMSE
		optPars["PA"] = 2
		rmses["PA"] = EvalQuadraticExact("PA", n, 2, sigma, tHorizon, 0.0).RMSE
		optPars["RK_Parzen"] = 1
		rmses["RK_Parzen"] = EvalQuadraticExact("RK_Parzen", n, 1, sigma, tHorizon, 0.0).RMSE
		optPars["RK_TH"] = 1
		rmses["RK_TH"] = EvalQuadraticExact("RK_TH", n, 1, sigma, tHorizon, 0.0).RMSE
	} else {
		maxS := n / 3
		if maxS > 120 {
			maxS = 120
		}
		if maxS < 2 {
			maxS = 2
		}
		sStar, sRmse := special.GoldenSectionInt(1, maxS, func(s int) float64 {
			return EvalQuadraticExact("RV_sparse", n, s, sigma, tHorizon, omega).RMSE
		})
		optPars["RV_sparse"] = sStar
		rmses["RV_sparse"] = sRmse

		maxK := n / 3
		if maxK > 140 {
			maxK = 140
		}
		if maxK < 3 {
			maxK = 3
		}
		kStar, kRmse := special.GoldenSectionInt(2, maxK, func(k int) float64 {
			return EvalQuadraticExact("TSRV", n, k, sigma, tHorizon, omega).RMSE
		})
		optPars["TSRV"] = kStar
		rmses["TSRV"] = kRmse

		maxM := n / 4
		if maxM > 60 {
			maxM = 60
		}
		if maxM < 3 {
			maxM = 3
		}
		mStar, mRmse := special.GoldenSectionInt(2, maxM, func(m int) float64 {
			return EvalQuadraticExact("MSRV", n, m, sigma, tHorizon, omega).RMSE
		})
		optPars["MSRV"] = mStar
		rmses["MSRV"] = mRmse

		maxKn := n / 3
		if maxKn > 180 {
			maxKn = 180
		}
		if maxKn < 3 {
			maxKn = 3
		}
		knStar, knRmse := special.GoldenSectionInt(2, maxKn, func(kn int) float64 {
			return EvalQuadraticExact("PA", n, kn, sigma, tHorizon, omega).RMSE
		})
		optPars["PA"] = knStar
		rmses["PA"] = knRmse

		maxH := n / 3
		if maxH > 140 {
			maxH = 140
		}
		if maxH < 2 {
			maxH = 2
		}
		hpStar, hpRmse := special.GoldenSectionInt(1, maxH, func(h int) float64 {
			return EvalQuadraticExact("RK_Parzen", n, h, sigma, tHorizon, omega).RMSE
		})
		optPars["RK_Parzen"] = hpStar
		rmses["RK_Parzen"] = hpRmse

		htStar, htRmse := special.GoldenSectionInt(1, maxH, func(h int) float64 {
			return EvalQuadraticExact("RK_TH", n, h, sigma, tHorizon, omega).RMSE
		})
		optPars["RK_TH"] = htStar
		rmses["RK_TH"] = htRmse
	}

	winner := "RV"
	winRMSE := rmses["RV"]
	for _, name := range []string{"RV", "RV_sparse", "TSRV", "MSRV", "PA", "RK_Parzen", "RK_TH"} {
		if rmses[name] < winRMSE {
			winRMSE = rmses[name]
			winner = name
		}
	}
	return OptimalCell{
		N:           n,
		Xi:          xi,
		Omega:       omega,
		Winner:      winner,
		WinnerRMSE:  winRMSE,
		OptimalPars: optPars,
		ExactRMSEs:  rmses,
	}
}
