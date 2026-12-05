// Package assurance models closure financial assurance trusts, contributions,
// spending, verified milestone bond releases, and unfunded obligations
// (ReleaseAssuranceByVerifiedMilestone).
package assurance

import "math"

type AssuranceParams struct {
	BalanceCredit          int64
	ObligationCredit       int64
	ClosureStage           int
	MilestoneVerified      bool
	PriorityAccel          float64 // POL_1
	TreatmentRedundancy    float64 // POL_3 adds assurance need
	UpfrontBoost           float64 // POL_5
	EarlyWorkCreditPenalty float64 // POL_5 locks credit from early work
	FrequentVerifyDelay    float64 // POL_6 prevents premature release
	AssureMult             float64
	SharedBudgetCap        float64
	ShortfallActive        bool
	InspectionOutageActive bool
	Tick                   int
}

type AssuranceOutcome struct {
	ContributionsCredit int64
	ClosureSpending     int64
	ReleasedBond        int64
	PrematureRelease    int64
	EarlyWorkCredit     int64
	UnfundedObligation  int64
}

// ReleaseAssuranceByVerifiedMilestone updates assurance contributions, closure spending,
// and milestone-verified bond releases.
func ReleaseAssuranceByVerifiedMilestone(p AssuranceParams) AssuranceOutcome {
	baseContrib := 14.0 * (1.0 + p.UpfrontBoost*p.SharedBudgetCap + 0.15*p.TreatmentRedundancy) * p.AssureMult
	if p.ShortfallActive {
		baseContrib *= 0.60
	}
	contrib := int64(math.Round(baseContrib))
	if contrib < 1 {
		contrib = 1
	}

	avail := p.BalanceCredit + contrib

	// Early work credit (ticks < 210) is reduced when POL_5 locks funds upfront
	spendRate := 0.015 * (1.0 + 0.35*p.PriorityAccel) * (1.0 - 1.65*p.EarlyWorkCreditPenalty)
	if spendRate < 0.004 {
		spendRate = 0.004
	}
	spendBase := avail
	if p.EarlyWorkCreditPenalty > 0 {
		spendBase = p.BalanceCredit
	}
	spending := int64(math.Round(float64(spendBase) * spendRate))
	if spending > avail {
		spending = avail
	}
	earlyWork := int64(0)
	if p.Tick < 210 {
		earlyWork = spending
	}

	afterSpend := avail - spending
	var released, premature int64
	if p.MilestoneVerified && !p.InspectionOutageActive {
		relRate := 0.08 * (1.0 - 0.15*p.FrequentVerifyDelay)
		if p.ClosureStage >= 3 {
			relRate *= 1.35
		}
		released = int64(math.Round(float64(afterSpend) * relRate))
	} else if p.ClosureStage >= 1 && !p.InspectionOutageActive {
		// Unverified/premature release pressure curbed by POL_6 frequent verification
		premRate := 0.022 * (1.0 - 0.72*p.FrequentVerifyDelay)
		if premRate < 0.002 {
			premRate = 0.002
		}
		premature = int64(math.Round(float64(afterSpend) * premRate))
		released = premature
	}
	if released > afterSpend {
		released = afterSpend
	}
	if released < 0 {
		released = 0
	}

	finalBal := afterSpend - released
	effOblig := p.ObligationCredit + int64(math.Round(float64(p.ObligationCredit)*0.08*p.TreatmentRedundancy))
	unfunded := effOblig - finalBal
	if unfunded < 0 {
		unfunded = 0
	}

	return AssuranceOutcome{
		ContributionsCredit: contrib,
		ClosureSpending:     spending,
		ReleasedBond:        released,
		PrematureRelease:    premature,
		EarlyWorkCredit:     earlyWork,
		UnfundedObligation:  unfunded,
	}
}

func VerifyAssuranceFixture() bool {
	outBase := ReleaseAssuranceByVerifiedMilestone(AssuranceParams{
		BalanceCredit:       1200,
		ObligationCredit:    1800,
		ClosureStage:        2,
		MilestoneVerified:   false,
		FrequentVerifyDelay: 0.0,
		AssureMult:          1.0,
		SharedBudgetCap:     1.0,
		Tick:                50,
	})
	outPol6 := ReleaseAssuranceByVerifiedMilestone(AssuranceParams{
		BalanceCredit:       1200,
		ObligationCredit:    1800,
		ClosureStage:        2,
		MilestoneVerified:   false,
		FrequentVerifyDelay: 0.44,
		AssureMult:          1.0,
		SharedBudgetCap:     1.0,
		Tick:                50,
	})
	return outBase.PrematureRelease > outPol6.PrematureRelease &&
		(1200+outBase.ContributionsCredit-outBase.ClosureSpending-outBase.ReleasedBond) >= 0
}
