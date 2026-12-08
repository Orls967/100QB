package mentoring

import (
	"math"

	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/registry"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/rng"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/seats"
)

// MentorPoolState tracks mentor hours and independent mentor-hour ledger components per ecosystem.
type MentorPoolState struct {
	EcoID              int
	ClusterID          int
	BaseCapacityHours  int
	FreeHours          int
	InitFreeHours      int
	OfferedHours       int
	UsedHours          int
	IdleLostHours      int
	NoShowIdleHours    int
	OffseasonIdleHours int
	PeakLoadRatio      float64
	MaxUsedTick        int
}

// MentorLedgerResidual returns the exact integer balance residual (must be 0).
func (m *MentorPoolState) MentorLedgerResidual() int {
	lhs := m.InitFreeHours + m.OfferedHours
	rhs := m.UsedHours + m.IdleLostHours + m.FreeHours
	return lhs - rhs
}

// NewMentorPoolState initializes mentor pool state for ecosystem e.
func NewMentorPoolState(e int, reg *registry.Registry, capLvl scenarios.CapacityLevel, pol scenarios.Policy) MentorPoolState {
	meta := reg.Ecosystems[e]
	mult := scenarios.CapacityMultipliers[capLvl]
	baseHrs := int(math.Round(float64(meta.BaseHours) * mult))
	if pol == scenarios.POL3ReserveMentors || pol == scenarios.POL8BundlePol2Pol3 {
		baseHrs = int(math.Round(float64(baseHrs) * 1.22))
	}
	if pol == scenarios.POL4FarmExpansion && meta.ClusterID == 0 {
		baseHrs = int(math.Round(float64(baseHrs) * 1.35))
	}
	if baseHrs < 8 {
		baseHrs = 8
	}
	initFree := baseHrs / 4
	return MentorPoolState{
		EcoID:             e,
		ClusterID:         meta.ClusterID,
		BaseCapacityHours: baseHrs,
		FreeHours:         initFree,
		InitFreeHours:     initFree,
	}
}

// ProgressSkillsAndMentoring offers mentor hours, allocates them against mentor capacity limits,
// and returns the mentor hours used per ecosystem for skill progression.
func ProgressSkillsAndMentoring(
	g *rng.Xoshiro256pp,
	t int,
	seatStates []seats.EcoSeatState,
	mentorStates []MentorPoolState,
	sc scenarios.ScenarioSpec,
	usedOut []int,
) {
	seasonTick := t % registry.SeasonLength
	for e := 0; e < registry.NumEcosystems; e++ {
		ms := &mentorStates[e]
		ss := &seatStates[e]

		// Supply regime and disruption modifiers on offered mentor hours
		offered := float64(ms.BaseCapacityHours)
		switch sc.Supply {
		case scenarios.SklLooseStable:
			offered *= 1.18
		case scenarios.SklTightStable:
			offered *= 0.82
		case scenarios.SklSeasonalSupply:
			offered *= 1.0 + 0.25*math.Cos(2.0*math.Pi*float64(seasonTick)/float64(registry.SeasonLength))
		case scenarios.SklHeavyTailDisruption:
			if (t*17+e*11)%53 == 0 {
				offered *= 0.45
			}
		case scenarios.SklCorrelatedEmployerShock:
			if ms.ClusterID == (t/105)%registry.NumClusters {
				offered *= 0.72
			}
		}

		if (sc.Disruption == scenarios.D2MentorShortage || sc.Disruption == scenarios.D9CompoundHarvestShortage) && t >= 220 && t < 260 {
			offered *= 0.55
		}

		// Stochastic mentor attendance perturbation
		noise := 0.94 + 0.12*g.NextFloat64()
		offInt := int(math.Round(offered * noise))
		if offInt < 2 {
			offInt = 2
		}

		ms.OfferedHours += offInt
		ms.FreeHours += offInt

		// Active attendees (excluding reserved no-shows under POL_5)
		active := ss.SeatEnrolled - ss.ReservedNoShow
		if active < 0 {
			active = 0
		}
		demandHours := active * 2

		// POL_2 / POL_8 mentoring rotation smooths peak per-tick load
		capLimit := ms.FreeHours
		if sc.Policy == scenarios.POL2MentorRotation || sc.Policy == scenarios.POL8BundlePol2Pol3 {
			rotCap := int(math.Round(float64(ms.BaseCapacityHours) * 0.84))
			if rotCap < capLimit {
				capLimit = rotCap
			}
		}

		used := demandHours
		if used > capLimit {
			used = capLimit
		}
		if used > ms.FreeHours {
			used = ms.FreeHours
		}
		if used < 0 {
			used = 0
		}

		ms.FreeHours -= used
		ms.UsedHours += used
		usedOut[e] = used

		if used > ms.MaxUsedTick {
			ms.MaxUsedTick = used
		}
		load := float64(used) / float64(ms.BaseCapacityHours)
		if load > ms.PeakLoadRatio {
			ms.PeakLoadRatio = load
		}

		// Account for no-show idle hours (POL_5) and off-season agrarian idle hours (POL_4)
		// Remaining free hours above carry-over cap expire as idle lost hours
		carryCap := ms.BaseCapacityHours / 4
		if ms.FreeHours > carryCap {
			expired := ms.FreeHours - carryCap
			ms.FreeHours -= expired
			ms.IdleLostHours += expired

			if ss.ReservedNoShow > 0 {
				ns := ss.ReservedNoShow * 2
				if ns > expired {
					ns = expired
				}
				ms.NoShowIdleHours += ns
			}
			if ms.ClusterID == 0 && (seasonTick < 60 || seasonTick > 150) {
				ms.OffseasonIdleHours += expired
			}
		}
	}
}
