package annuity

import "math"

const (
	// MaxMonths is the maximum mortgage term in months (30 years).
	MaxMonths = 360
)

// Factor computes the monthly annuity payment factor r / (1 - (1+r)^(-k)) for gross coupon c and k remaining months.
func Factor(c float64, k int) float64 {
	r := c / 12.0
	if k <= 1 {
		return 1.0 + r
	}
	return r / (1.0 - math.Pow(1.0+r, -float64(k)))
}

// Table stores precomputed annuity factors for a grid of WAC coupons (in bp) and remaining months 1..360.
type Table struct {
	CBP     []int
	Factors [][MaxMonths + 1]float64 // [cIdx][k], k in 1..360
}

// NewTable builds the read-only annuity factor table once for all WAC grid points.
func NewTable(cBP []int) *Table {
	t := &Table{
		CBP:     append([]int(nil), cBP...),
		Factors: make([][MaxMonths + 1]float64, len(cBP)),
	}
	for ci, bp := range cBP {
		c := float64(bp) * 1e-4
		for k := 1; k <= MaxMonths; k++ {
			t.Factors[ci][k] = Factor(c, k)
		}
	}
	return t
}

// AnnuityPVClosed computes the closed-form present value of a level monthly payment stream
// pay * (1 - (1 + y/12)^(-n)) / (y/12) for anchor A1.
func AnnuityPVClosed(pay, y float64, n int) float64 {
	ym := y / 12.0
	if ym == 0.0 {
		return pay * float64(n)
	}
	return pay * (1.0 - math.Pow(1.0+ym, -float64(n))) / ym
}

// SchedBalanceCurve returns the 0-PSA scheduled balance B_k^{sched} for k = 0..term (initial balance 1).
func SchedBalanceCurve(c float64, term int) []float64 {
	bal := make([]float64, term+1)
	bal[0] = 1.0
	r := c / 12.0
	for i := 1; i <= term; i++ {
		f := Factor(c, term-i+1)
		sched := bal[i-1] * (f - r)
		next := bal[i-1] - sched
		if next < 0.0 {
			next = 0.0
		}
		bal[i] = next
	}
	bal[term] = 0.0
	return bal
}
