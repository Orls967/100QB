// Package seepage models cluster-level seepage pulses (SEEP_0..SEEP_4),
// drainage routing lag, treatment bottlenecking, and uncontrolled leakage
// (RouteTailingsAndSeepage).
package seepage

import (
	"day017c_tatara_go/internal/rng"
	"day017c_tatara_go/internal/scenarios"
	"math"
)

const DrainageLagTicks = 18

func SampleClusterSeepagePulse(r *rng.Xoshiro256Pp, seepIdx, distIdx, tick, clusterID int) float64 {
	tickInCycle := tick % scenarios.TicksPerCycle
	noise := r.NextGamma(2.0, 0.10)
	var base float64
	switch seepIdx {
	case 0: // LowSteady
		base = 6.0 + noise*4.0
	case 1: // StepPulse
		if (tickInCycle >= 50 && tickInCycle < 90) || (tickInCycle >= 130 && tickInCycle < 160) {
			base = 18.0 + noise*8.0
		} else {
			base = 5.0 + noise*3.0
		}
	case 2: // LongLag
		base = 11.0 * r.NextLognormal(0.0, 0.25)
	case 3: // HighRetentionSlow
		base = 9.0 * (1.0 + 0.35*math.Sin(2.0*math.Pi*float64(tickInCycle)/float64(scenarios.TicksPerCycle)))
	default: // ClusterCorrelated
		base = (12.0 + 3.0*float64(clusterID%3)) * r.NextGamma(2.2, 1.0)
	}

	if distIdx == 1 && clusterID >= 2 && clusterID <= 4 && tick >= 240 && tick < 270 {
		base *= 1.85 // D1_SeepageCollectionPulse
	} else if distIdx == 9 && clusterID >= 2 && clusterID <= 4 && tick >= 240 && tick < 280 {
		base *= 1.75 // D9_Compound
	}
	if base < 1.0 {
		return 1.0
	}
	return base
}

type SeepageParams struct {
	SeepageStock            int64
	GeneratedSeepage        int64
	CapFactor               float64
	TreatmentWeight         float64
	CollectionBoost         float64 // POL_2
	TreatmentRedundancy     float64 // POL_3
	CapBeforeReveg          bool    // POL_4
	ClosureStage            int
	TreatmentOutageActive   bool
	SeepMult                float64
	TreatMult               float64
	SharedBudgetCap         float64
	Tick                    int
}

type SeepageOutcome struct {
	TreatedSeepage      int64
	ManagedDischarge    int64
	UncontrolledLeakage int64
	OverflowQueue       int64
}

// RouteTailingsAndSeepage routes generated seepage through collection drains (with lag)
// into treatment cells, producing treated seepage, managed discharge, overflow queue,
// and uncontrolled leakage.
func RouteTailingsAndSeepage(p SeepageParams, lagQueue *[DrainageLagTicks]int64) SeepageOutcome {
	slot := p.Tick % DrainageLagTicks
	matured := lagQueue[slot]
	avail := p.SeepageStock + p.GeneratedSeepage + matured
	lagQueue[slot] = 0

	// Collection capacity boosted by POL_2 (subject to shared budget cap in POL_8)
	collRate := (0.48 + 0.32*p.CollectionBoost*p.SharedBudgetCap) * p.SeepMult
	if p.CapBeforeReveg && p.ClosureStage >= 2 {
		collRate += 0.08
	}
	if collRate > 0.92 {
		collRate = 0.92
	}
	collected := int64(math.Round(float64(avail) * collRate))
	if collected > avail {
		collected = avail
	}
	uncollected := avail - collected

	// Treatment capacity: bottlenecked at CAP_0/CAP_1 unless POL_3 redundancy is active
	treatCap := (14.0 + 26.0*p.CapFactor*p.TreatmentWeight) * (1.0 + p.TreatmentRedundancy) * p.TreatMult
	if p.TreatmentOutageActive {
		treatCap *= 0.55
	}
	treatCapInt := int64(math.Round(treatCap))
	if treatCapInt < 2 {
		treatCapInt = 2
	}

	treated := collected
	if treated > treatCapInt {
		treated = treatCapInt
	}
	overflow := collected - treated
	// Overflow queued back into drainage lag (up to 65%) while excess leaks
	queued := int64(math.Round(float64(overflow) * 0.65))
	lagQueue[slot] = queued
	overflowLeak := overflow - queued

	// Managed discharge from treated pool
	managed := int64(math.Round(float64(treated) * 0.35))
	treatedNet := treated - managed

	// Uncontrolled leakage comes from uncollected seepage + unqueued treatment overflow
	leakFrac := 0.28 - 0.14*p.CollectionBoost*p.SharedBudgetCap
	if leakFrac < 0.05 {
		leakFrac = 0.05
	}
	uncontrolled := int64(math.Round(float64(uncollected)*leakFrac)) + overflowLeak
	if uncontrolled > avail-treatedNet-managed {
		uncontrolled = avail - treatedNet - managed
	}
	if uncontrolled < 0 {
		uncontrolled = 0
	}

	return SeepageOutcome{
		TreatedSeepage:      treatedNet,
		ManagedDischarge:    managed,
		UncontrolledLeakage: uncontrolled,
		OverflowQueue:       overflow,
	}
}

func VerifySeepageFixture() bool {
	var q [DrainageLagTicks]int64
	outBase := RouteTailingsAndSeepage(SeepageParams{
		SeepageStock:     300,
		GeneratedSeepage: 120,
		CapFactor:        0.55,
		TreatmentWeight:  0.50,
		CollectionBoost:  0.0,
		SeepMult:         1.0,
		TreatMult:        1.0,
		SharedBudgetCap:  1.0,
		Tick:             1,
	}, &q)
	var q2 [DrainageLagTicks]int64
	outPol2 := RouteTailingsAndSeepage(SeepageParams{
		SeepageStock:     300,
		GeneratedSeepage: 120,
		CapFactor:        0.55,
		TreatmentWeight:  0.50,
		CollectionBoost:  0.48,
		SeepMult:         1.0,
		TreatMult:        1.0,
		SharedBudgetCap:  1.0,
		Tick:             1,
	}, &q2)
	return outPol2.UncontrolledLeakage < outBase.UncontrolledLeakage && outPol2.OverflowQueue >= outBase.OverflowQueue
}
