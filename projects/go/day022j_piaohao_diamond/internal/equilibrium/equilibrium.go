package equilibrium

import (
	"piaohao/internal/bank"
	"piaohao/internal/branches"
)

const StrictMargin = 1e-12

// ConfigOutcome holds pure Nash equilibria and branch classification for one (contract, n_e).
type ConfigOutcome struct {
	NE             int
	NP             int
	StrictCounts   []int
	WeakCounts     []int
	EqClass        branches.BranchID
	HasNoRunStrict bool
	HasRunStrict   bool
	K0             int // chosen no-run count for sunspot
	K1             int // chosen run count for sunspot
	U0             float64
	U1             float64
	MaxResourceErr float64
}

func isEqCount(c bank.Contract, capW, ne, np, k int, margin float64) bool {
	w := ne + k
	if k > 0 {
		rw, _ := bank.RunPayoff(c, w, capW)
		wm1, _ := bank.WaitPayoff(c, w-1, capW)
		if rw < wm1+margin {
			return false
		}
	}
	if k < np {
		ww, _ := bank.WaitPayoff(c, w, capW)
		rp1, _ := bank.RunPayoff(c, w+1, capW)
		if ww < rp1+margin {
			return false
		}
	}
	return true
}

// AvgPayoff computes u(n_e, k) per depositor and checks resource bound sum <= N * R.
func AvgPayoff(c bank.Contract, capW, ne, np, k int) (u float64, resExcess float64) {
	w := ne + k
	rw, _ := bank.RunPayoff(c, w, capW)
	total := float64(w) * rw
	if w < c.N {
		ww, _ := bank.WaitPayoff(c, w, capW)
		total += float64(c.N-w) * ww
	}
	maxRes := float64(c.N) * c.R
	if total > maxRes {
		resExcess = total - maxRes
	}
	return total / float64(c.N), resExcess
}

// ClassifyConfig evaluates pure equilibria, records payoff and equilibrium branches, and picks (k0, k1).
func ClassifyConfig(c bank.Contract, capW, ne int, cfgID string, orderIdx int, tr *branches.Tracker) ConfigOutcome {
	np := c.N - ne
	var strictCounts, weakCounts []int
	maxResErr := 0.0

	for k := 0; k <= np; k++ {
		w := ne + k
		_, bRun := bank.RunPayoff(c, w, capW)
		_, bWait := bank.WaitPayoff(c, w, capW)
		tr.Hit(bRun, cfgID, orderIdx)
		tr.Hit(bWait, cfgID, orderIdx)

		_, ex := AvgPayoff(c, capW, ne, np, k)
		if ex > maxResErr {
			maxResErr = ex
		}

		if isEqCount(c, capW, ne, np, k, -StrictMargin) {
			weakCounts = append(weakCounts, k)
			if isEqCount(c, capW, ne, np, k, StrictMargin) {
				strictCounts = append(strictCounts, k)
			}
		}
	}

	var eqClass branches.BranchID
	if len(strictCounts) == 0 {
		eqClass = branches.EQ_NONE_STRICT
		tr.Hit(branches.EQ_NONE_STRICT, cfgID, orderIdx)
		if capW == 0 {
			tr.Hit(branches.EQ_NONE_STRICT_W0, cfgID, orderIdx)
		} else {
			tr.Hit(branches.EQ_NONE_STRICT_OTHER, cfgID, orderIdx)
		}
		if len(weakCounts) > 0 {
			tr.Hit(branches.EQ_TIE_WEAK_ONLY, cfgID, orderIdx)
		}
	} else if len(strictCounts) >= 2 {
		eqClass = branches.EQ_MULTI
		tr.Hit(branches.EQ_MULTI, cfgID, orderIdx)
	} else if strictCounts[0] == 0 {
		eqClass = branches.EQ_UNIQ_NORUN
		tr.Hit(branches.EQ_UNIQ_NORUN, cfgID, orderIdx)
	} else {
		eqClass = branches.EQ_UNIQ_RUN
		tr.Hit(branches.EQ_UNIQ_RUN, cfgID, orderIdx)
	}

	hasNoRun := false
	hasRun := false
	for _, k := range strictCounts {
		if k == 0 {
			hasNoRun = true
		}
		if k == np {
			hasRun = true
		}
	}

	k0, k1 := 0, 0
	if len(strictCounts) > 0 {
		k0 = strictCounts[0]
		k1 = strictCounts[len(strictCounts)-1]
	} else if len(weakCounts) > 0 {
		k0 = weakCounts[0]
		k1 = weakCounts[len(weakCounts)-1]
	}
	u0, _ := AvgPayoff(c, capW, ne, np, k0)
	u1, _ := AvgPayoff(c, capW, ne, np, k1)

	return ConfigOutcome{
		NE:             ne,
		NP:             np,
		StrictCounts:   strictCounts,
		WeakCounts:     weakCounts,
		EqClass:        eqClass,
		HasNoRunStrict: hasNoRun,
		HasRunStrict:   hasRun,
		K0:             k0,
		K1:             k1,
		U0:             u0,
		U1:             u1,
		MaxResourceErr: maxResErr,
	}
}

// EnumerateProfiles2N enumerates all 2^{n_p} pure strategy profiles for N <= 8 (A3, H1).
// Returns unique strict equilibrium counts, unique weak counts, and total profile count.
func EnumerateProfiles2N(c bank.Contract, capW, ne int) (strictCounts, weakCounts []int, strictProfiles, weakProfiles int) {
	np := c.N - ne
	total := 1 << uint(np)
	strictMap := make([]bool, np+1)
	weakMap := make([]bool, np+1)

	for mask := 0; mask < total; mask++ {
		k := 0
		for b := 0; b < np; b++ {
			if (mask & (1 << uint(b))) != 0 {
				k++
			}
		}
		w := ne + k
		isWeak := true
		isStrict := true
		for b := 0; b < np; b++ {
			runs := (mask & (1 << uint(b))) != 0
			if runs {
				rw, _ := bank.RunPayoff(c, w, capW)
				wm1, _ := bank.WaitPayoff(c, w-1, capW)
				if rw < wm1-StrictMargin {
					isWeak = false
					isStrict = false
					break
				}
				if rw <= wm1+StrictMargin {
					isStrict = false
				}
			} else {
				ww, _ := bank.WaitPayoff(c, w, capW)
				rp1, _ := bank.RunPayoff(c, w+1, capW)
				if ww < rp1-StrictMargin {
					isWeak = false
					isStrict = false
					break
				}
				if ww <= rp1+StrictMargin {
					isStrict = false
				}
			}
		}
		if isWeak {
			weakProfiles++
			weakMap[k] = true
		}
		if isStrict {
			strictProfiles++
			strictMap[k] = true
		}
	}
	for k := 0; k <= np; k++ {
		if strictMap[k] {
			strictCounts = append(strictCounts, k)
		}
		if weakMap[k] {
			weakCounts = append(weakCounts, k)
		}
	}
	return strictCounts, weakCounts, strictProfiles, weakProfiles
}
