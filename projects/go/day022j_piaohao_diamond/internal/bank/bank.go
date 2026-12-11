package bank

import (
	"math"
	"piaohao/internal/branches"
)

// Contract defines a Diamond-Dybvig bank contract.
type Contract struct {
	N  int
	C1 float64
	R  float64
	L  float64
}

// CapacityW computes W = floor(N * L / c1 + 1e-12).
func CapacityW(c Contract) int {
	return int(math.Floor(float64(c.N)*c.L/c.C1 + 1e-12))
}

// CapacityWInteger computes W independently as the largest integer W with W * c1 <= N * L + 1e-12 (A1).
func CapacityWInteger(c Contract) int {
	nl := float64(c.N)*c.L + 1e-12
	w := 0
	for float64(w+1)*c.C1 <= nl {
		w++
	}
	return w
}

// RunPayoff computes run(w) and its payoff branch ID.
func RunPayoff(c Contract, w, capW int) (float64, branches.BranchID) {
	if w <= 0 {
		return c.C1, branches.PAY_RUN_FULL
	}
	if w <= capW {
		return c.C1, branches.PAY_RUN_FULL
	}
	return c.C1 * float64(capW) / float64(w), branches.PAY_RUN_PRORATA
}

// WaitPayoff computes wait(w) and its payoff branch ID.
func WaitPayoff(c Contract, w, capW int) (float64, branches.BranchID) {
	if w >= c.N {
		return 0.0, branches.PAY_WAIT_UNDEFINED
	}
	if w <= capW {
		rem := float64(c.N) - float64(w)*c.C1/c.L
		if rem <= 1e-15 {
			rem = 0
			return 0.0, branches.PAY_WAIT_ZERO
		}
		val := rem * c.R / float64(c.N-w)
		if val > 1e-15 {
			return val, branches.PAY_WAIT_POS
		}
		return 0.0, branches.PAY_WAIT_ZERO
	}
	return 0.0, branches.PAY_WAIT_ZERO
}
