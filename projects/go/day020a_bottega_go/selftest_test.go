package bottega_test

import (
	"math"
	"testing"

	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/audit"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/mentoring"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/model"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/output"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/pairs"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/registry"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/rng"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/seats"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/skills"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/stats"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/turnover"
)

func TestBottegaSelftest(t *testing.T) {
	// 1. PRNG & FNV-1a determinism
	g1 := rng.NewXoshiro256pp(20261209)
	g2 := rng.NewXoshiro256pp(20261209)
	for i := 0; i < 64; i++ {
		if g1.NextU64() != g2.NextU64() {
			t.Fatalf("PRNG mismatch at step %d", i)
		}
	}
	if rng.HashBytes([]byte("bottega")) == 0 {
		t.Fatal("FNV-1a returned 0")
	}

	// 2. Anti-FMA check
	a := 1.0000001
	b := 1.0000002
	c := -1.00000030000002
	if math.IsNaN(rng.MulNoFMA(a, b, c)) {
		t.Fatal("MulNoFMA returned NaN")
	}

	// 3. Registry & 30-ecosystem distinctness
	reg := registry.Build()
	regAud := audit.CheckRegistry(reg)
	if !regAud.OK || regAud.Entities != 1020 || regAud.Roles != 330 || regAud.Ecosystems != 30 || regAud.MinRoleUsage < 3 {
		t.Fatalf("registry audit failed: %+v", regAud)
	}
	benches := ecosystems.EvaluateEcosystemBenchmarks(reg)
	if dist, err := ecosystems.VerifyEcosystemDistinctness(benches[:]); err != nil || dist < 30 {
		t.Fatalf("ecosystem distinctness failed: dist=%d err=%v", dist, err)
	}
	if passed, err := ecosystems.VerifyAllEcosystemFixtures(reg); err != nil || passed != 30 {
		t.Fatalf("ecosystem fixtures failed: passed=%d err=%v", passed, err)
	}

	// 4. Hand-calculated fixtures: seats, mentoring, skills, turnover, and 3 independent ledgers
	profs := ecosystems.Profiles(reg)
	seatSlice := make([]seats.EcoSeatState, registry.NumEcosystems)
	mentorSlice := make([]mentoring.MentorPoolState, registry.NumEcosystems)
	skillSlice := make([]skills.SkillCohortState, registry.NumEcosystems)
	mentorAvail := make([]float64, registry.NumEcosystems)
	usedHours := make([]int, registry.NumEcosystems)
	certNow := make([]int, registry.NumEcosystems)

	for e := 0; e < registry.NumEcosystems; e++ {
		seatSlice[e] = seats.NewEcoSeatState(e, reg, scenarios.CapBaseline, scenarios.POL0Control)
		mentorSlice[e] = mentoring.NewMentorPoolState(e, reg, scenarios.CapBaseline, scenarios.POL0Control)
		skillSlice[e] = skills.NewSkillCohortState(e, &seatSlice[e])
		mentorAvail[e] = float64(mentorSlice[e].FreeHours)
	}
	gFix := rng.NewXoshiro256pp(777)
	scFix := scenarios.DecodeScenario(0)
	seats.AssignApprenticesToSeats(&gFix, 0, reg, &profs, seatSlice, mentorAvail, scFix)
	mentoring.ProgressSkillsAndMentoring(&gFix, 0, seatSlice, mentorSlice, scFix, usedHours)
	skills.AdvanceAndCertifySkills(&gFix, 0, &profs, seatSlice, skillSlice, usedHours, scFix, certNow)
	turnover.ManageTurnoverAndPlacement(&gFix, 0, &profs, seatSlice, skillSlice, mentorSlice, scFix, certNow)

	sumAppRes, sumSkRes, sumMenRes := 0, 0, 0
	for e := 0; e < registry.NumEcosystems; e++ {
		sumAppRes += seatSlice[e].ApprenticeLedgerResidual()
		sumSkRes += skillSlice[e].SkillLedgerResidual()
		sumMenRes += mentorSlice[e].MentorLedgerResidual()
	}
	if sumAppRes != 0 || sumSkRes != 0 || sumMenRes != 0 {
		t.Fatalf("ledger fixture residual non-zero: app=%d skill=%d mentor=%d", sumAppRes, sumSkRes, sumMenRes)
	}

	// 5. All-pairs bitmap + intentional hole (missing_pairs=1) + sensitivity
	ws := pairs.NewWorkerScratch(reg)
	psFull := pairs.EvaluateAllPairs(ws, 0, -1, -1)
	if psFull.ObservedPairs != registry.DirectedPairs || psFull.MissingPairs != 0 || psFull.SelfPairs != 0 {
		t.Fatalf("all-pairs full failed: %+v", psFull)
	}
	psHole := pairs.EvaluateAllPairs(ws, 0, 12, 34)
	if psHole.MissingPairs != 1 || psHole.ObservedPairs != registry.DirectedPairs-1 {
		t.Fatalf("all-pairs hole failed: %+v", psHole)
	}
	wsPert := pairs.NewWorkerScratch(reg)
	wsPert.SkillInit[7] += 2.5
	psPert := pairs.EvaluateAllPairs(wsPert, 0, -1, -1)
	if psPert.ScoreSum == psFull.ScoreSum {
		t.Fatal("all-pairs score insensitive to entity attribute perturbation")
	}

	// 6. Zero hot-loop allocations
	allocPairs := testing.AllocsPerRun(2, func() {
		_ = pairs.EvaluateAllPairs(ws, 1, -1, -1)
	})
	if allocPairs != 0 {
		t.Fatalf("EvaluateAllPairs allocated %v times per run (expected 0)", allocPairs)
	}
	allocRun := testing.AllocsPerRun(2, func() {
		_ = model.RunScenario(reg, ws, scFix, false, nil)
	})
	if allocRun != 0 {
		t.Fatalf("RunScenario allocated %v times per run (expected 0)", allocRun)
	}

	// 7. Worker parity 1 vs 4 on SmallGrid
	small := scenarios.SmallGrid()
	res1 := model.RunParallel(reg, small, 1)
	res4 := model.RunParallel(reg, small, 4)
	h1 := rng.NewFNV1a()
	h4 := rng.NewFNV1a()
	for i := range res1 {
		h1.WriteString(output.FormatScenarioRow(&res1[i]))
		h4.WriteString(output.FormatScenarioRow(&res4[i]))
	}
	if h1.Hex() != h4.Hex() {
		t.Fatalf("worker parity mismatch 1 vs 4: %s != %s", h1.Hex(), h4.Hex())
	}

	// 8. Placebo bit-identical check on zero-label path
	plac := stats.EvaluatePlacebo(reg, small[:9])
	if !plac.ZeroLabelBitIdentical {
		t.Fatal("placebo zero-label path not bit-identical to control")
	}
}
