package seats

import (
	"math"

	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/registry"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/rng"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/scenarios"
)

// EcoSeatState tracks applicant queues, enrolled seats, and apprentice ledger counts per ecosystem.
type EcoSeatState struct {
	EcoID                   int
	ClusterID               int
	SeatCapacity            int
	SeatEnrolled            int
	WaitingRegular          int
	WaitingUnderqual        int
	WaitingReferral         int
	ReservedNoShow          int
	InitWaiting             int
	Applying                int
	Placed                  int
	Dropped                 int
	InternalTransferIn      int
	InternalTransferOut     int
	PlacementWaitTicks      float64
	UnderqualifiedWaitTicks float64
	FarmWaitTicks           float64
	ReferralWaitTicks       float64
	StipendBudget           float64
}

// TotalWaiting returns all apprentices currently in queue or enrolled in seats.
func (s *EcoSeatState) TotalWaiting() int {
	return s.WaitingRegular + s.WaitingUnderqual + s.WaitingReferral + s.SeatEnrolled
}

// ApprenticeLedgerResidual returns the exact integer balance residual (must be 0).
func (s *EcoSeatState) ApprenticeLedgerResidual() int {
	lhs := s.InitWaiting + s.Applying + s.InternalTransferIn
	rhs := s.Placed + s.Dropped + s.InternalTransferOut + s.TotalWaiting()
	return lhs - rhs
}

// NewEcoSeatState initializes seat and queue state for ecosystem e.
func NewEcoSeatState(e int, reg *registry.Registry, capLvl scenarios.CapacityLevel, pol scenarios.Policy) EcoSeatState {
	meta := reg.Ecosystems[e]
	mult := scenarios.CapacityMultipliers[capLvl]
	seatCap := int(math.Round(float64(meta.BaseSeats) * mult))
	if pol == scenarios.POL4FarmExpansion && meta.ClusterID == 0 {
		seatCap = int(math.Round(float64(seatCap) * 1.45))
	}
	if seatCap < 4 {
		seatCap = 4
	}
	initEnrolled := seatCap / 2
	initReg := 2 + (e % 3)
	initUnder := 1 + (e % 2)
	initRef := 1
	initTot := initEnrolled + initReg + initUnder + initRef
	return EcoSeatState{
		EcoID:            e,
		ClusterID:        meta.ClusterID,
		SeatCapacity:     seatCap,
		SeatEnrolled:     initEnrolled,
		WaitingRegular:   initReg,
		WaitingUnderqual: initUnder,
		WaitingReferral:  initRef,
		InitWaiting:      initTot,
		StipendBudget:    100.0 * mult,
	}
}

// DispatchPriority computes placement priority under RULE_0..RULE_5 (six distinct functional forms).
func DispatchPriority(rule scenarios.PlacementRule, s *EcoSeatState, prof *ecosystems.EcoProfile, mentorAvail float64, pol scenarios.Policy) float64 {
	queueLen := float64(s.WaitingRegular + s.WaitingUnderqual + s.WaitingReferral)
	vacancy := float64(s.SeatCapacity - s.SeatEnrolled)
	if vacancy < 0 {
		vacancy = 0
	}
	switch rule {
	case scenarios.RuleFirstCome:
		return 1.0 + 0.12*queueLen
	case scenarios.RuleBestSkillFit:
		return 1.5*prof.ArrivalRate/(1.0+prof.SkillThreshold*0.05) + 0.3*vacancy
	case scenarios.RuleMentorAware:
		return 0.8*mentorAvail/(1.0+float64(s.SeatEnrolled)*0.1) + 0.2*vacancy
	case scenarios.RuleFairShare:
		occ := float64(s.SeatEnrolled+1) / float64(s.SeatCapacity+1)
		return 2.0*(1.0-occ) + 0.05*queueLen
	case scenarios.RuleSchoolReferralPriority:
		return 1.2 + 0.45*float64(s.WaitingReferral) + 0.1*vacancy
	case scenarios.RuleAdaptiveStipend:
		stipBoost := 0.0
		if pol == scenarios.POL1DynamicStipend || pol == scenarios.POL7TransportHousingSubsidy {
			stipBoost = 0.65
		}
		return 0.9*(vacancy/float64(s.SeatCapacity+1)) + stipBoost + 0.01*s.StipendBudget
	default:
		return 1.0
	}
}

// ComputeApplicantDemand returns Poisson mean arrival rate for ecosystem e at tick t.
func ComputeApplicantDemand(t int, e int, prof *ecosystems.EcoProfile, dem scenarios.DemandRegime, dis scenarios.Disruption, pol scenarios.Policy) float64 {
	base := prof.ArrivalRate * 0.32
	seasonTick := t % registry.SeasonLength

	switch dem {
	case scenarios.DemLowStable:
		base *= 0.72
	case scenarios.DemModerateStable:
		base *= 1.00
	case scenarios.DemAcademicPeak:
		if seasonTick < 55 {
			base *= 1.80
		}
	case scenarios.DemHarvestPeak:
		if prof.ClusterID == 0 && seasonTick >= 70 && seasonTick < 130 {
			base *= 2.10
		}
	case scenarios.DemGradPulse:
		if seasonTick >= 90 && seasonTick < 110 {
			base *= 2.60
		}
	case scenarios.DemRightTailSpike:
		if (t*13+e*7)%47 == 0 {
			base *= 2.85
		}
	case scenarios.DemSemesterWave:
		base *= 1.0 + 0.40*math.Sin(2.0*math.Pi*float64(seasonTick)/105.0)
	case scenarios.DemSeasonalShift:
		season := t / registry.SeasonLength
		if (season%2 == 0 && (prof.ClusterID == 1 || prof.ClusterID == 3)) || (season%2 == 1 && (prof.ClusterID == 0 || prof.ClusterID == 2)) {
			base *= 1.35
		} else {
			base *= 0.80
		}
	case scenarios.DemClusterCorrelated:
		if prof.ClusterID == (t/70)%registry.NumClusters {
			base *= 1.95
		}
	}

	if (dis == scenarios.D1HarvestSeason || dis == scenarios.D9CompoundHarvestShortage) && t >= 150 && t < 200 {
		if prof.ClusterID == 0 {
			base *= 1.85
		} else {
			base *= 0.82
		}
	}
	if dis == scenarios.D7CohortGraduation && t >= 100 && t < 130 {
		base *= 2.20
	}
	if pol == scenarios.POL1DynamicStipend {
		base *= 1.06
	}
	return base
}

// AssignApprenticesToSeats executes tick-level arrivals, seat matching, internal transfers, and dropouts.
func AssignApprenticesToSeats(
	g *rng.Xoshiro256pp,
	t int,
	reg *registry.Registry,
	profs *[registry.NumEcosystems]ecosystems.EcoProfile,
	seatStates []EcoSeatState,
	mentorAvail []float64,
	sc scenarios.ScenarioSpec,
) {
	// 1. Arrivals & queue assignment
	for e := 0; e < registry.NumEcosystems; e++ {
		st := &seatStates[e]
		prof := &profs[e]

		lam := ComputeApplicantDemand(t, e, prof, sc.Demand, sc.Disruption, sc.Policy)
		arrivals := g.Poisson(lam)
		st.Applying += arrivals

		// Split arrivals into referral, underqualified, and regular
		refCount := arrivals / 5
		underCount := arrivals / 4
		regCount := arrivals - refCount - underCount
		st.WaitingReferral += refCount
		st.WaitingUnderqual += underCount
		st.WaitingRegular += regCount

		// Effective seat capacity under closure shocks
		effCap := st.SeatCapacity
		if sc.Disruption == scenarios.D3EmployerClosure && t >= 180 && t < 220 && (st.ClusterID == 1 || st.ClusterID == 3) {
			effCap = (effCap * 2) / 5
		}
		if sc.Disruption == scenarios.D6FloodClosure && t >= 300 && t < 330 && (st.ClusterID == 0 || st.ClusterID == 2) {
			effCap = (effCap * 3) / 10
		}
		if sc.Supply == scenarios.SklTightStable {
			effCap = (effCap * 4) / 5
		} else if sc.Supply == scenarios.SklLooseStable {
			effCap = (effCap * 5) / 4
		}
		if sc.Policy == scenarios.POL5PreMatchReservation {
			effCap += maxInt(2, effCap/4)
		}
		if effCap < 2 {
			effCap = 2
		}

		// Seat intake priority
		prio := DispatchPriority(sc.Rule, st, prof, mentorAvail[e], sc.Policy)
		intakeScale := 1.0
		if prio > 1.8 {
			intakeScale = 1.15
		}
		if sc.Policy == scenarios.POL5PreMatchReservation {
			intakeScale = 1.35
		}

		freeSeats := effCap - st.SeatEnrolled
		if freeSeats > 0 {
			admitBudget := int(math.Ceil(float64(freeSeats) * 0.75 * intakeScale))
			if sc.Policy == scenarios.POL5PreMatchReservation || admitBudget > freeSeats {
				admitBudget = freeSeats
			}

			// POL_6 prioritizes school referrals; POL_2 holds back underqualified during rotation
			if sc.Policy == scenarios.POL6SchoolReferralTrack {
				takeRef := minInt(admitBudget, st.WaitingReferral)
				st.WaitingReferral -= takeRef
				st.SeatEnrolled += takeRef
				admitBudget -= takeRef
			}
			takeReg := minInt(admitBudget, st.WaitingRegular)
			st.WaitingRegular -= takeReg
			st.SeatEnrolled += takeReg
			admitBudget -= takeReg

			if admitBudget > 0 {
				takeRef := minInt(admitBudget, st.WaitingReferral)
				st.WaitingReferral -= takeRef
				st.SeatEnrolled += takeRef
				admitBudget -= takeRef
			}
			if admitBudget > 0 {
				underLimit := admitBudget
				if sc.Policy == scenarios.POL2MentorRotation || sc.Policy == scenarios.POL8BundlePol2Pol3 {
					underLimit = admitBudget / 3
				}
				takeUnder := minInt(underLimit, st.WaitingUnderqual)
				st.WaitingUnderqual -= takeUnder
				st.SeatEnrolled += takeUnder
			}
		}

		// Baseline no-shows vs POL_5 reservation no-shows
		if sc.Policy == scenarios.POL5PreMatchReservation && st.SeatEnrolled > 0 {
			st.ReservedNoShow = maxInt(1, st.SeatEnrolled/7)
		} else if st.SeatEnrolled >= 12 {
			st.ReservedNoShow = st.SeatEnrolled / 25
		} else {
			st.ReservedNoShow = 0
		}

		// Wait tick accounting
		totalWait := float64(st.WaitingRegular + st.WaitingUnderqual + st.WaitingReferral)
		waitFactor := 1.0
		if sc.Policy == scenarios.POL5PreMatchReservation {
			waitFactor = 0.78
		}
		st.PlacementWaitTicks += totalWait * waitFactor
		st.UnderqualifiedWaitTicks += float64(st.WaitingUnderqual)
		if st.ClusterID == 0 {
			st.FarmWaitTicks += totalWait * waitFactor
		}
		if sc.Policy == scenarios.POL6SchoolReferralTrack {
			st.ReferralWaitTicks += float64(st.WaitingReferral) * 0.65
		} else {
			st.ReferralWaitTicks += float64(st.WaitingReferral)
		}

		// Queue dropout via Beta(alpha, beta)
		dropRate := g.Beta(prof.DropoutAlpha, prof.DropoutBeta) * 0.16
		if sc.Disruption == scenarios.D5StipendCut && t >= 210 && t < 420 {
			dropRate *= 1.45
		}
		if sc.Policy == scenarios.POL1DynamicStipend {
			dropRate *= 0.72
		}
		if sc.Policy == scenarios.POL7TransportHousingSubsidy {
			if st.ClusterID%2 == 0 {
				dropRate *= 0.65
			} else {
				dropRate *= 0.90
			}
		}
		dropReg := int(math.Floor(float64(st.WaitingRegular) * dropRate))
		dropUnder := int(math.Floor(float64(st.WaitingUnderqual) * dropRate * 1.15))
		dropRef := int(math.Floor(float64(st.WaitingReferral) * dropRate * 0.60))
		dropReg = minInt(dropReg, st.WaitingRegular)
		dropUnder = minInt(dropUnder, st.WaitingUnderqual)
		dropRef = minInt(dropRef, st.WaitingReferral)

		st.WaitingRegular -= dropReg
		st.WaitingUnderqual -= dropUnder
		st.WaitingReferral -= dropRef
		st.Dropped += dropReg + dropUnder + dropRef
	}

	// 2. Internal transfers between crowded and under-utilized ecosystems (conservation preserved)
	for e := 0; e < registry.NumEcosystems-1; e++ {
		src := &seatStates[e]
		dst := &seatStates[e+1]
		if src.WaitingRegular > 6 && dst.SeatEnrolled < dst.SeatCapacity {
			xfer := minInt(2, minInt(src.WaitingRegular-4, dst.SeatCapacity-dst.SeatEnrolled))
			if xfer > 0 {
				src.WaitingRegular -= xfer
				src.InternalTransferOut += xfer
				dst.SeatEnrolled += xfer
				dst.InternalTransferIn += xfer
			}
		}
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
