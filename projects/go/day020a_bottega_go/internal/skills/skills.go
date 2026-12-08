package skills

import (
	"math"

	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/registry"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/rng"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/seats"
)

// SkillCohortState tracks skill accumulation and independent skill ledger components per ecosystem.
type SkillCohortState struct {
	EcoID             int
	SkillPool         int
	InitSkillPool     int
	TrainedSkill      int
	CertifiedSkill    int
	TurnoverLostSkill int
	CertifiedCount    int
}

// SkillLedgerResidual returns the exact integer balance residual (must be 0).
func (k *SkillCohortState) SkillLedgerResidual() int {
	lhs := k.InitSkillPool + k.TrainedSkill
	rhs := k.CertifiedSkill + k.TurnoverLostSkill + k.SkillPool
	return lhs - rhs
}

// NewSkillCohortState initializes skill pool for ecosystem e.
func NewSkillCohortState(e int, seatState *seats.EcoSeatState) SkillCohortState {
	initPool := seatState.SeatEnrolled * 4
	return SkillCohortState{
		EcoID:         e,
		SkillPool:     initPool,
		InitSkillPool: initPool,
	}
}

// AdvanceAndCertifySkills converts mentor hours into skill units and certifies apprentices
// once their cohort skill threshold (modulated by Gamma duration & D4/D8 shocks) is met.
func AdvanceAndCertifySkills(
	g *rng.Xoshiro256pp,
	t int,
	profs *[registry.NumEcosystems]ecosystems.EcoProfile,
	seatStates []seats.EcoSeatState,
	skillStates []SkillCohortState,
	usedMentorHours []int,
	sc scenarios.ScenarioSpec,
	certifiedOut []int,
) {
	for e := 0; e < registry.NumEcosystems; e++ {
		sk := &skillStates[e]
		ss := &seatStates[e]
		prof := &profs[e]

		// Skill gain proportional to mentor hours + Gamma(shape=2.5, scale=0.6) efficiency
		eff := 0.85 + 0.15*g.Gamma(2.5, 0.25)
		if eff > 1.8 {
			eff = 1.8
		}
		gained := int(math.Round(float64(usedMentorHours[e]) * eff))
		if gained < 0 {
			gained = 0
		}
		sk.TrainedSkill += gained
		sk.SkillPool += gained

		// Certification threshold per apprentice
		thresh := int(math.Round(prof.SkillThreshold * 0.55))
		if sc.Disruption == scenarios.D8SkillMismatch && t >= 420 && t < 630 {
			thresh = int(math.Round(float64(thresh) * 1.25))
		}
		if thresh < 4 {
			thresh = 4
		}

		// Certifier throughput cap (D4_CertifierBacklog reduces throughput by 50%)
		certCap := ss.SeatEnrolled/3 + 1
		if sc.Disruption == scenarios.D4CertifierBacklog && t >= 210 && t < 420 {
			certCap = maxInt(1, certCap/2)
		}

		possibleBySkill := sk.SkillPool / thresh
		cert := minInt(certCap, minInt(possibleBySkill, ss.SeatEnrolled))
		if cert < 0 {
			cert = 0
		}

		sk.SkillPool -= cert * thresh
		sk.CertifiedSkill += cert * thresh
		sk.CertifiedCount += cert
		certifiedOut[e] = cert
	}
}

func minInt(a, b int) int {
	if a < b {
		return a
	}
	return b
}

func maxInt(a, b int) int {
	if a > b {
		return a
	}
	return b
}
