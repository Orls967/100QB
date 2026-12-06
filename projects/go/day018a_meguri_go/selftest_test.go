package meguri_test

import (
	"math"
	"testing"

	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/audit"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/battery"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/demand"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/docks"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/model"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/output"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/pairs"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/rebalance"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/registry"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/rng"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/scenarios"
)

func TestMeguriSelftest(t *testing.T) {
	// 1. PRNG & FNV-1a determinism
	g1 := rng.NewXoshiro256pp(123456789)
	g2 := rng.NewXoshiro256pp(123456789)
	for i := 0; i < 64; i++ {
		if g1.NextU64() != g2.NextU64() {
			t.Fatalf("PRNG mismatch at step %d", i)
		}
	}
	if rng.HashBytes([]byte("meguri")) == 0 {
		t.Fatal("FNV-1a returned 0")
	}

	// 2. Anti-FMA check
	a := 1.0000001
	b := 1.0000002
	c := -1.00000030000002
	resNoFMA := rng.MulNoFMA(a, b, c)
	if math.IsNaN(resNoFMA) {
		t.Fatal("MulNoFMA returned NaN")
	}

	// 3. Registry audit
	reg := registry.Build()
	regAud := audit.CheckRegistry(reg)
	if !regAud.OK || regAud.Entities != 1020 || regAud.Roles != 330 || regAud.Ecosystems != 30 || regAud.MinRoleUsage < 3 {
		t.Fatalf("registry audit failed: %+v", regAud)
	}

	// 4. Hand-calculated fixtures (demand, dock ledgers, truck rebalance, battery)
	dk := docks.DockState{EcoID: 0, Capacity: 20, Available: 5, InitAvailable: 5}
	td := demand.TickDemand{Arrivals: 8, ReturnRate: 1.0, AvgDurationTick: 5.0, ElectricShare: 0.5}
	gFix := rng.NewXoshiro256pp(42)
	dk.StepRentalsAndReturns(&gFix, td, demand.D0Nominal, 0, demand.POL0Control)
	if dk.Served != 5 || dk.Lost != 3 || dk.Available != 2 {
		t.Fatalf("dock fixture mismatch: served=%d lost=%d avail=%d", dk.Served, dk.Lost, dk.Available)
	}
	if dk.DemandLedgerResidual() != 0 || dk.VehicleLedgerResidual() != 0 {
		t.Fatalf("dock ledger residual non-zero: dem=%d veh=%d", dk.DemandLedgerResidual(), dk.VehicleLedgerResidual())
	}

	// Rebalance fixture
	dList := make([]docks.DockState, 4)
	dList[0] = docks.DockState{EcoID: 0, Capacity: 20, Available: 18, InitAvailable: 18}
	dList[1] = docks.DockState{EcoID: 1, Capacity: 20, Available: 2, InitAvailable: 2}
	dList[2] = docks.DockState{EcoID: 2, Capacity: 20, Available: 10, InitAvailable: 10}
	dList[3] = docks.DockState{EcoID: 3, Capacity: 20, Available: 10, InitAvailable: 10}
	var pend [4]rebalance.PendingTransfer
	var low [4]int
	var rStats rebalance.RebalanceStats
	rebalance.DispatchRebalancingTrucks(0, 630, dList, low[:], pend[:], docks.CapBaseline, rebalance.RuleBalanceFirst, demand.D0Nominal, demand.POL0Control, &rStats)
	if rStats.TruckDistanceUnit <= 0 {
		t.Fatal("expected truck dispatch from surplus dock 0 to deficit dock 1")
	}
	rebalance.DispatchRebalancingTrucks(pend[0].DeliverTick, 630, dList, low[:], pend[:], docks.CapBaseline, rebalance.RuleBalanceFirst, demand.D0Nominal, demand.POL0Control, &rStats)
	sumVehRes := 0
	for i := range dList {
		sumVehRes += dList[i].VehicleLedgerResidual()
	}
	if sumVehRes != 0 {
		t.Fatalf("rebalance vehicle ledger residual=%d", sumVehRes)
	}

	// Battery fixture
	bat := battery.NewBatteryState(40)
	battery.ChargeAndSwapBatteries(0, dList, &bat, docks.CapBaseline, demand.WeatherClearStable, demand.D0Nominal, demand.POL0Control, 5)
	if bat.BatteryLedgerResidual() != 0 {
		t.Fatalf("battery ledger residual=%d", bat.BatteryLedgerResidual())
	}

	// 5. All-pairs bitmap + intentional hole + sensitivity
	ws := pairs.NewWorkerScratch(reg)
	psFull := pairs.EvaluateAllPairs(reg, ws, 0, -1, -1)
	if psFull.ObservedPairs != registry.DirectedPairs || psFull.MissingPairs != 0 || psFull.SelfPairs != 0 {
		t.Fatalf("all-pairs full failed: %+v", psFull)
	}
	psHole := pairs.EvaluateAllPairs(reg, ws, 0, 5, 17)
	if psHole.MissingPairs != 1 || psHole.ObservedPairs != registry.DirectedPairs-1 {
		t.Fatalf("all-pairs hole failed: %+v", psHole)
	}
	wsPerturb := pairs.NewWorkerScratch(reg)
	wsPerturb.Elev[10] += 15.0
	psPerturb := pairs.EvaluateAllPairs(reg, wsPerturb, 0, -1, -1)
	if psPerturb.ScoreSum == psFull.ScoreSum {
		t.Fatal("all-pairs score insensitive to entity attribute perturbation")
	}

	// 6. Zero hot-loop allocations
	allocPairs := testing.AllocsPerRun(2, func() {
		_ = pairs.EvaluateAllPairs(reg, ws, 1, -1, -1)
	})
	if allocPairs != 0 {
		t.Fatalf("EvaluateAllPairs allocated %v times per run (expected 0)", allocPairs)
	}
	sc0 := scenarios.DecodeScenario(0)
	allocRun := testing.AllocsPerRun(2, func() {
		_ = model.RunScenario(reg, ws, sc0, false, nil)
	})
	if allocRun != 0 {
		t.Fatalf("RunScenario allocated %v times per run (expected 0)", allocRun)
	}

	// 7. Worker parity 1 vs 4 on SmallGrid
	small := scenarios.SmallGrid()
	res1 := model.RunParallel(reg, small, 1, false)
	res4 := model.RunParallel(reg, small, 4, false)
	h1 := rng.NewFNV1a()
	h4 := rng.NewFNV1a()
	for i := range res1 {
		h1.WriteString(output.FormatScenarioRow(&res1[i]))
		h4.WriteString(output.FormatScenarioRow(&res4[i]))
	}
	if h1.Hex() != h4.Hex() {
		t.Fatalf("worker parity mismatch: 1w=%s 4w=%s", h1.Hex(), h4.Hex())
	}

	// 8. Placebo zero-label bitwise identity
	rCtrl := model.RunScenario(reg, ws, sc0, false, nil)
	rPlac := model.RunScenario(reg, ws, sc0, true, nil)
	if output.FormatScenarioRow(&rCtrl) != output.FormatScenarioRow(&rPlac) {
		t.Fatal("placebo zero-label not bitwise identical to control")
	}

	// 9. Reference trace validation
	var tr []model.TraceEntry
	_ = model.RunScenario(reg, ws, sc0, false, &tr)
	ticks := make([]int, len(tr))
	events := make([]string, len(tr))
	for i, e := range tr {
		ticks[i] = e.Tick
		events[i] = e.Event
	}
	if err := audit.VerifyReferenceTrace(ticks, events); err != nil {
		t.Fatalf("reference trace invalid: %v", err)
	}
}
