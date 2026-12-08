package turnover

import (
	"math"

	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/mentoring"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/registry"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/rng"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/seats"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/skills"
)

// ManageTurnoverAndPlacement processes certified placements, Weibull-driven apprentice turnover
// (which destroys half-trained skills), and seat reopening/adjustment.
func ManageTurnoverAndPlacement(
	g *rng.Xoshiro256pp,
	t int,
	profs *[registry.NumEcosystems]ecosystems.EcoProfile,
	seatStates []seats.EcoSeatState,
	skillStates []skills.SkillCohortState,
	mentorStates []mentoring.MentorPoolState,
	sc scenarios.ScenarioSpec,
	certifiedNow []int,
) {
	for e := 0; e < registry.NumEcosystems; e++ {
		ss := &seatStates[e]
		sk := &skillStates[e]
		ms := &mentorStates[e]
		prof := &profs[e]

		// 1. Place certified apprentices
		cert := certifiedNow[e]
		if cert > ss.SeatEnrolled {
			cert = ss.SeatEnrolled
		}
		ss.SeatEnrolled -= cert
		ss.Placed += cert

		// 2. Turnover of remaining enrolled apprentices (Weibull time-to-turnover hazard)
		if ss.SeatEnrolled > 0 {
			wb := g.Weibull(prof.TurnoverWeibullK, prof.TurnoverScale)
			hazard := 1.0 / (wb + 12.0)
			// POL_1 raises post-stipend turnover in late season ticks
			if sc.Policy == scenarios.POL1DynamicStipend && (t%registry.SeasonLength) > 130 {
				hazard *= 1.45
			}
			// POL_3 reserve mentors reduce turnover skill loss
			if sc.Policy == scenarios.POL3ReserveMentors || sc.Policy == scenarios.POL8BundlePol2Pol3 {
				hazard *= 0.72
			}
			turnCount := int(math.Floor(float64(ss.SeatEnrolled) * hazard))
			if turnCount > ss.SeatEnrolled {
				turnCount = ss.SeatEnrolled
			}
			if turnCount > 0 {
				ss.SeatEnrolled -= turnCount
				ss.Dropped += turnCount

				// Half-trained skills lost upon turnover (bounded by available SkillPool)
				avgSkill := sk.SkillPool / (ss.SeatEnrolled + turnCount + 1)
				lostSkill := turnCount * maxInt(1, avgSkill)
				if lostSkill > sk.SkillPool {
					lostSkill = sk.SkillPool
				}
				sk.SkillPool -= lostSkill
				sk.TurnoverLostSkill += lostSkill
			}
		}

		// 3. Reopen/adjust seats based on demand & stipend budget
		if ms.IdleLostHours > ms.UsedHours && ss.SeatCapacity > 6 && (t%70 == 0) {
			ss.SeatCapacity--
		} else if ss.WaitingRegular > ss.SeatCapacity && ss.StipendBudget > 20.0 && (t%70 == 0) {
			ss.SeatCapacity++
			ss.StipendBudget -= 2.5
		}
	}
}

func maxInt(a, b int) int {
	if a > b {
		return a
	}
	return b
}
