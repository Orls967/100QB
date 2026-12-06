package kimjang_test

import (
	"math"
	"testing"

	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/audit"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/budget"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/distribution"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/donation"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/model"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/output"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/pairs"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/registry"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/rng"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/stock"
)

func TestKimjangSelftest(t *testing.T) {
	// 1. PRNG & FNV-1a determinism
	g1 := rng.NewXoshiro256pp(987654321)
	g2 := rng.NewXoshiro256pp(987654321)
	for i := 0; i < 64; i++ {
		if g1.NextU64() != g2.NextU64() {
			t.Fatalf("PRNG mismatch at step %d", i)
		}
	}
	if rng.HashBytes([]byte("kimjang")) == 0 {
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
	if err := ecosystems.VerifyCatalogCompleteness(); err != nil {
		t.Fatalf("catalog completeness failed: %v", err)
	}
	if err := ecosystems.VerifyNeedDonationRuleCatalogs(); err != nil {
		t.Fatalf("need/donation/rule catalog failed: %v", err)
	}
	if cells := ecosystems.BuildEcoInteractionSummary(reg); len(cells) != 900 {
		t.Fatalf("expected 900 eco matrix cells, got %d", len(cells))
	}
	_ = ecosystems.ComputeEcosystemReadiness(reg, stock.CapBaseline, stock.D0Nominal)
	cCnt, sCnt, dCnt := ecosystems.SummarizeAllDisruptions()
	if cCnt == 0 || sCnt == 0 || dCnt == 0 {
		t.Fatalf("expected non-zero disruption counts: %d %d %d", cCnt, sCnt, dCnt)
	}
	if upCnt, err := ecosystems.VerifyPolicyTradeoffCatalog(); err != nil || upCnt < 2 {
		t.Fatalf("policy tradeoff catalog failed: up=%d err=%v", upCnt, err)
	}

	// 4. Hand-calculated fixtures: stock aging, donation matching, distribution, budget
	st := stock.EcoStockState{
		EcoID: 0, ClusterID: 0, ColdCapacity: 10, StockCapacity: 40,
		ShelfLifeScale: 10.0, InitStock: 20,
		Buckets: stock.FreshnessBuckets{5, 5, 5, 5},
	}
	spoiled := stock.AgeAndSpoilPerishableStock(0, &st, stock.D0Nominal, stock.POL0Control)
	if spoiled <= 0 || st.FoodStockLedgerResidual() != 0 {
		t.Fatalf("stock aging fixture failed: spoiled=%d res=%d", spoiled, st.FoodStockLedgerResidual())
	}

	// Donation & distribution fixtures
	gFix := rng.NewXoshiro256pp(77)
	stSlice := make([]stock.EcoStockState, registry.NumEcosystems)
	demSlice := make([]distribution.MealDemandState, registry.NumEcosystems)
	for e := 0; e < registry.NumEcosystems; e++ {
		stSlice[e] = stock.NewEcoStockState(&gFix, e, reg.Ecosystems[e].ClusterID, 20, 40, 15.0, stock.CapBaseline, stock.POL0Control)
		demSlice[e] = distribution.MealDemandState{EcoID: e, WaitingDemand: 4, InitWaiting: 4}
	}
	var donStats donation.DonationStats
	donation.MatchDonationsToNeed(&gFix, 0, reg, stSlice, demSlice, donation.DonModerateVar, stock.D0Nominal, stock.POL0Control, &donStats)
	var distStats distribution.DistributionStats
	distribution.ScheduleFoodDistribution(0, reg, stSlice, demSlice, stock.CapBaseline, distribution.RuleNeedFirst, stock.D0Nominal, stock.POL0Control, &distStats)
	distribution.ServeMeals(stSlice, demSlice, stock.POL0Control)
	bud := budget.NewBudgetState(stock.CapBaseline, stock.POL0Control)
	budget.StepProcurementAndBudget(0, reg, stSlice, demSlice, &bud, donStats.CashDonatedCredit, distStats.LogisticsSpendCredit, stock.D0Nominal, stock.POL0Control)

	sumStockRes, sumMealRes := 0, 0
	for e := 0; e < registry.NumEcosystems; e++ {
		sumStockRes += stSlice[e].FoodStockLedgerResidual()
		sumMealRes += demSlice[e].MealDemandLedgerResidual()
	}
	if sumStockRes != 0 || sumMealRes != 0 || bud.BudgetLedgerResidual() != 0 {
		t.Fatalf("ledger fixture residual non-zero: stock=%d meal=%d budget=%d", sumStockRes, sumMealRes, bud.BudgetLedgerResidual())
	}

	// 5. All-pairs bitmap + intentional hole + sensitivity
	ws := pairs.NewWorkerScratch(reg)
	psFull := pairs.EvaluateAllPairs(reg, ws, 0, -1, -1)
	if psFull.ObservedPairs != registry.DirectedPairs || psFull.MissingPairs != 0 || psFull.SelfPairs != 0 {
		t.Fatalf("all-pairs full failed: %+v", psFull)
	}
	psHole := pairs.EvaluateAllPairs(reg, ws, 0, 12, 34)
	if psHole.MissingPairs != 1 || psHole.ObservedPairs != registry.DirectedPairs-1 {
		t.Fatalf("all-pairs hole failed: %+v", psHole)
	}
	wsPerturb := pairs.NewWorkerScratch(reg)
	wsPerturb.ColdTier[7] += 2.5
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
	scCodes := make([]string, len(tr))
	ticks := make([]int, len(tr))
	events := make([]string, len(tr))
	for i, e := range tr {
		scCodes[i] = e.ScenarioCode
		ticks[i] = e.Tick
		events[i] = e.Event
	}
	if err := audit.VerifyReferenceTrace(scCodes, ticks, events); err != nil {
		t.Fatalf("reference trace invalid: %v", err)
	}
}
