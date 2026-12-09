package peaks

import (
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/heating"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/registry"
)

// PeakStepInput carries inputs for one tick of BalanceThermalPeaks.
type PeakStepInput struct {
	Tick            int
	Disruption      uint8
	Capacity        uint8
	Rule            uint8
	Policy          uint8
	PlaceboZeroPath bool
	IsWinter        bool
	FreeSlotsBefore int64
	ColdClusters    int
	NoiseU          float64
}

// PeakStepOutput reports crew slot opening, maintenance/idle-lost slots, and cold recovery metrics.
type PeakStepOutput struct {
	OpenedSlots       int64
	MaintSlotsUsed    int64
	NoShowIdleLost    int64
	SummerIdleLost    int64
	OtherIdleLost     int64
	ColdWaitInc       int64
	RecoveryTickScore int64
	PriorityScore     float64
}

// ComputeRulePriority computes distinct priority scores for RULE_0..RULE_5 (not mere labels).
func ComputeRulePriority(rule uint8, cs *heating.ClusterState, tick int) float64 {
	var sum float64
	switch rule {
	case 0: // RULE_0_FirstCome: linear FIFO age weighting
		sum = float64(tick%30+1) * 1.2
	case 1: // RULE_1_ColdestBlockFirst: weighted by max cold deficit
		maxDef := 0.0
		for c := 0; c < registry.NumClusters; c++ {
			d := cs.OldHeatDeficit[c] + cs.NewHeatDeficit[c]
			if d > maxDef {
				maxDef = d
			}
		}
		sum = 10.0 + maxDef*1.5
	case 2: // RULE_2_WorstInsulationFirst: weighted by sum of squared insulation gaps
		for c := 0; c < registry.NumClusters; c++ {
			g := cs.OldInsulationGap[c]
			sum += g * g * 12.0
		}
	case 3: // RULE_3_FairDistrictShare: inverse dispersion (Jain-style balance)
		var s1, s2 float64
		for c := 0; c < registry.NumClusters; c++ {
			v := cs.OldInsulationGap[c] + 0.1
			s1 += v
			s2 += v * v
		}
		if s2 > 0 {
			sum = (s1 * s1) / (float64(registry.NumClusters) * s2) * 25.0
		}
	case 4: // RULE_4_OldBlockPriority: 1.65x emphasis on OldBlocks
		for c := 0; c < registry.NumClusters; c++ {
			sum += cs.OldInsulationGap[c]*1.65 + cs.NewInsulationGap[c]*0.6
		}
	default: // RULE_5_AdaptiveThermal: dynamic combination of deficit & insulation gap
		for c := 0; c < registry.NumClusters; c++ {
			sum += cs.OldInsulationGap[c]*1.2 + cs.OldHeatDeficit[c]*0.25
		}
	}
	return sum
}

// BalanceThermalPeaks opens crew slots, allocates maintenance, and accounts for no-show/summer idle slots.
func BalanceThermalPeaks(in PeakStepInput, cs *heating.ClusterState) PeakStepOutput {
	_, _, _, baseCrew := heating.CapacityParams(in.Capacity)
	opened := baseCrew

	// D8_CrewStrike reduces crew availability in summer 0 [120..210)
	if in.Disruption == 8 && in.Tick >= 120 && in.Tick < 210 {
		opened = (opened * 55) / 100
	}

	// POL_4 expands standby peak/heat-pump maintenance crew slots
	if !in.PlaceboZeroPath && in.Policy == 4 {
		opened = (opened * 132) / 100
	} else if !in.PlaceboZeroPath && in.Policy == 5 {
		opened = (opened * 128) / 100
	}

	avail := in.FreeSlotsBefore + opened
	maintUsed := avail / 5
	if !in.IsWinter {
		maintUsed = avail / 4 // more pipe maintenance in summer
	}
	if maintUsed > avail {
		maintUsed = avail
	}

	var noShowLost int64
	if !in.PlaceboZeroPath && in.Policy == 5 {
		// POL_5 pre-booking triggers tenant access/permit no-show idle slots
		noShowLost = (opened * 12) / 100
	} else {
		noShowLost = (opened * 3) / 100
	}
	if noShowLost > avail-maintUsed {
		noShowLost = avail - maintUsed
	}

	var summerLost int64
	if !in.IsWinter || (in.Disruption == 7 && in.Tick >= 420 && in.Tick < 450) {
		// Unused standby slots expire in summer / mild winter drop
		rem := avail - maintUsed - noShowLost
		summerLost = (rem * 35) / 100
		if !in.PlaceboZeroPath && in.Policy == 4 {
			summerLost = (rem * 52) / 100
		} else if !in.PlaceboZeroPath && in.Policy == 3 {
			summerLost = (rem * 42) / 100
		}
	}

	coldWait := int64(in.ColdClusters * 2)
	if !in.PlaceboZeroPath && in.Policy == 4 {
		coldWait = (coldWait * 68) / 100 // POL_4 cuts cold recovery wait
	}
	if in.Rule == 1 {
		coldWait = (coldWait * 85) / 100 // RULE_1_ColdestBlockFirst helps cold recovery
	}

	recScore := int64(0)
	for c := 0; c < registry.NumClusters; c++ {
		if cs.ColdStreakTick[c] > 0 {
			recScore += int64(cs.ColdStreakTick[c])
		}
	}
	if !in.PlaceboZeroPath && in.Policy == 4 {
		recScore = (recScore * 75) / 100
	}

	prio := ComputeRulePriority(in.Rule, cs, in.Tick)

	return PeakStepOutput{
		OpenedSlots:       opened,
		MaintSlotsUsed:    maintUsed,
		NoShowIdleLost:    noShowLost,
		SummerIdleLost:    summerLost,
		OtherIdleLost:     0,
		ColdWaitInc:       coldWait,
		RecoveryTickScore: recScore,
		PriorityScore:     prio,
	}
}
