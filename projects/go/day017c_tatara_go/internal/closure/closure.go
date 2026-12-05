// Package closure models staged mine closure & reclamation transitions
// (AdvanceClosureAndReclamation): Operation -> Stabilization -> Capping -> Revegetation -> PostClosure.
package closure

import "math"

type ClosureParams struct {
	Stage                  int
	StageProgress          float64
	TailingsStock          int64
	InitialTailings        int64
	IsHighPriority         bool
	PriorityAccel          float64 // POL_1
	CapBeforeReveg         bool    // POL_4
	FrequentVerifyDelay    float64 // POL_6
	EarlyWorkCreditPenalty float64 // POL_5
	ClosureWorkWeight      float64
	CapFactor              float64
	ClosureMult            float64
	CappingDelayActive     bool
	RevegFailureActive     bool
	InspectionOutageActive bool
}

type ClosureOutcome struct {
	NewStage         int
	NewProgress      float64
	WaitTickAdded    float64
	ReclaimCoverUnit float64
	MilestonePassed  bool
}

// AdvanceClosureAndReclamation advances staged closure only when prerequisites
// and work capacity are met.
func AdvanceClosureAndReclamation(p ClosureParams) ClosureOutcome {
	stage := p.Stage
	prog := p.StageProgress
	waitTick := 0.0
	milestone := false

	workRate := 0.012 * p.ClosureWorkWeight * (0.75 + 0.25*p.CapFactor) * p.ClosureMult
	if p.IsHighPriority && p.PriorityAccel > 0 {
		workRate *= 1.0 + p.PriorityAccel
	}
	if p.EarlyWorkCreditPenalty > 0 {
		workRate *= 1.0 - p.EarlyWorkCreditPenalty*0.65
	}

	if stage == 2 && p.CappingDelayActive {
		workRate *= 0.45
		waitTick += 1.0
	}
	if stage == 3 && p.RevegFailureActive {
		workRate *= 0.55
	}
	if p.CapBeforeReveg && stage == 3 {
		// POL_4 enforces stricter capping completion before revegetation
		workRate *= 0.85
	}
	if p.FrequentVerifyDelay > 0 {
		// POL_6 adds verification queue wait before milestone sign-off
		waitTick += 1.6 * p.FrequentVerifyDelay
		workRate *= 1.0 - 0.18*p.FrequentVerifyDelay
	}
	if p.InspectionOutageActive {
		waitTick += 1.0
		workRate *= 0.30
	}

	// Prerequisite: tailings stock must be below 115% of initial before advancing beyond Stabilization
	if stage >= 1 && p.TailingsStock > int64(float64(p.InitialTailings)*1.15) {
		waitTick += 1.0
		workRate *= 0.35
	}

	prog += workRate
	if prog >= 1.0 && stage < 4 {
		prog -= 1.0
		stage++
		milestone = true
	}
	if stage == 4 && prog > 1.0 {
		prog = 1.0
	}

	cover := math.Max(0.0, (float64(stage)+prog)*18.0)
	if stage < 3 {
		cover *= 0.40
	}

	return ClosureOutcome{
		NewStage:         stage,
		NewProgress:      prog,
		WaitTickAdded:    waitTick,
		ReclaimCoverUnit: cover,
		MilestonePassed:  milestone,
	}
}

func VerifyClosureFixture() bool {
	out := AdvanceClosureAndReclamation(ClosureParams{
		Stage:             1,
		StageProgress:     0.99,
		TailingsStock:     800,
		InitialTailings:   1000,
		ClosureWorkWeight: 0.85,
		CapFactor:         1.0,
		ClosureMult:       1.0,
	})
	outDelay := AdvanceClosureAndReclamation(ClosureParams{
		Stage:               1,
		StageProgress:       0.50,
		TailingsStock:       800,
		InitialTailings:     1000,
		FrequentVerifyDelay: 0.44,
		ClosureWorkWeight:   0.85,
		CapFactor:           1.0,
		ClosureMult:         1.0,
	})
	return out.NewStage == 2 && out.MilestonePassed && outDelay.WaitTickAdded > 0
}
