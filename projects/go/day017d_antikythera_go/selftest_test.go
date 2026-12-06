package main

import (
	"math"
	"testing"

	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/audit"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/model"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/pairs"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/registry"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/rng"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/tariff"
)

func TestAntikytheraS16(t *testing.T) {
	// 1. PRNG determinism (SplitMix64 -> xoshiro256++)
	a := rng.NewXoshiro256PP(999111)
	b := rng.NewXoshiro256PP(999111)
	for i := 0; i < 64; i++ {
		if a.Next() != b.Next() {
			t.Fatalf("PRNG mismatch at step %d", i)
		}
	}

	// 2. Anti-FMA guard
	x := 1.00000001
	y := 1.00000002
	z := -1.00000003
	if math.IsNaN(rng.AddMulNoFMA(x, y, z)) {
		t.Fatalf("AddMulNoFMA returned NaN")
	}

	// 3. Registry & Role coverage
	reg := registry.BuildRegistry()
	if len(reg.Entities) != 1020 || len(reg.Roles) != 330 || len(reg.Ecosystems) != 30 {
		t.Fatalf("registry dimension mismatch")
	}
	for r := 0; r < registry.NumRoles; r++ {
		if reg.RoleCounts[r] < 3 {
			t.Fatalf("role %d used %d < 3", r, reg.RoleCounts[r])
		}
	}

	// 4. Hand fixtures
	if !audit.RunHandFixtures() {
		t.Fatalf("hand-calculated fixtures failed")
	}

	// 5. All-pairs bitmap, hole negative control, and pair attribute sensitivity
	var ws pairs.Workspace
	p0 := tariff.ConfigForPolicy(0)
	full := pairs.EvaluateAllPairs(&ws, reg, 7, p0, 0, -1)
	if full.ObservedPairs != registry.DirectedPairs || full.MissingPairs != 0 || full.SelfPairs != 0 {
		t.Fatalf("all-pairs failed: %+v", full)
	}
	hole := pairs.EvaluateAllPairs(&ws, reg, 7, p0, 0, 17)
	if hole.MissingPairs != 1 || hole.ObservedPairs != registry.DirectedPairs-1 {
		t.Fatalf("hole negative control failed: %+v", hole)
	}
	regMod := *reg
	regMod.Entities[1].Efficiency *= 0.5
	sens := pairs.EvaluateAllPairs(&ws, &regMod, 7, p0, 0, -1)
	if math.Abs(full.ScoreSum-sens.ScoreSum) <= 1e-6 {
		t.Fatalf("pair sensitivity failed")
	}

	// 6. Hot-loop zero allocations
	allocs := testing.AllocsPerRun(2, func() {
		_ = pairs.EvaluateAllPairs(&ws, reg, 1, p0, 0, -1)
	})
	if allocs != 0 {
		t.Fatalf("expected 0 hot-loop allocs, got %v", allocs)
	}

	// 7. Ledgers residual=0 & placebo bit-exact on zero-label path
	sp := scenarios.ScenarioSpec{ID: 12, Disruption: 1, LoadRegime: 2, Tariff: 1, CapLevel: 1, Rule: 0, Policy: 0, Seed: 777}
	rCtrl := model.RunScenario(reg, sp, &ws, nil, false, false)
	if rCtrl.JobLedgerResidual != 0 || rCtrl.HeatLedgerResidual != 0 || rCtrl.EnergyLedgerResidual != 0 {
		t.Fatalf("non-zero ledger residual: job=%d heat=%d energy=%d", rCtrl.JobLedgerResidual, rCtrl.HeatLedgerResidual, rCtrl.EnergyLedgerResidual)
	}
	plac := tariff.PolicyConfig{PolicyID: 0, IsPlacebo: true}
	rPlac := model.RunScenario(reg, sp, &ws, &plac, false, false)
	if rCtrl.EnergyCostCreditUnit != rPlac.EnergyCostCreditUnit || math.Float64bits(rCtrl.CoolingEnergyUnit) != math.Float64bits(rPlac.CoolingEnergyUnit) {
		t.Fatalf("placebo not bit-exact on zero-label path")
	}

	// 8. Worker parity 1 vs 4 on small grid
	grid := scenarios.BuildSmallGrid()[:36]
	res1 := model.RunGrid(reg, grid, 1, false)
	res4 := model.RunGrid(reg, grid, 4, false)
	for i := range grid {
		if res1[i].EnergyCostCreditUnit != res4[i].EnergyCostCreditUnit || res1[i].CompletedJobUnit != res4[i].CompletedJobUnit {
			t.Fatalf("worker parity mismatch at scenario %d", i)
		}
	}
}
