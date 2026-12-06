package budget

import (
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/distribution"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/registry"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/stock"
)

// BudgetState tracks the independent Budget Ledger in synthetic credit-units.
type BudgetState struct {
	InitBudgetCredit       int64
	CurrentBudgetCredit    int64
	DonationCashCredit     int64
	ProcurementSpendCredit int64
	LogisticsSpendCredit   int64
}

// NewBudgetState initializes the federation budget ledger.
func NewBudgetState(capLvl stock.CapacityLevel, pol stock.PolicyID) BudgetState {
	initCredit := int64(60000 + int(capLvl)*15000)
	if pol == stock.POL2ColdStorageExpand {
		// Cold storage expansion consumes upfront capital reserve
		initCredit -= 8000
	} else if pol == stock.POL8ComboRotationCold {
		initCredit -= 5000
	}
	return BudgetState{
		InitBudgetCredit:    initCredit,
		CurrentBudgetCredit: initCredit,
	}
}

// StepProcurementAndBudget updates cash donations, forecast-based procurement (POL_6),
// and logistics/handling spend while maintaining exact Budget Ledger conservation.
func StepProcurementAndBudget(
	tick int,
	reg *registry.Registry,
	stocks []stock.EcoStockState,
	demands []distribution.MealDemandState,
	bud *BudgetState,
	cashAddedThisTick int64,
	logisticsAddedThisTick int64,
	disruption stock.DisruptionProfile,
	pol stock.PolicyID,
) {
	// 1. Add incoming cash donations
	if cashAddedThisTick > 0 {
		bud.DonationCashCredit += cashAddedThisTick
		bud.CurrentBudgetCredit += cashAddedThisTick
	}

	// 2. Deduct logistics spend (bounded by current budget)
	logSpend := logisticsAddedThisTick
	if logSpend > bud.CurrentBudgetCredit {
		logSpend = bud.CurrentBudgetCredit
	}
	bud.CurrentBudgetCredit -= logSpend
	bud.LogisticsSpendCredit += logSpend

	// 3. POL_6 Forecast-based procurement (or emergency procurement when stock is critically low)
	if tick%6 == 0 && bud.CurrentBudgetCredit > 200 {
		forecastMult := 1.0
		if pol == stock.POL6ForecastProcurement {
			forecastMult = 1.35
			if disruption == stock.D8ForecastMiss && tick >= 210 && tick < 420 {
				forecastMult = 1.85 // forecast bias causes over-purchasing and later spoilage
			}
		}
		for e := 0; e < registry.NumEcosystems; e++ {
			if reg.Ecosystems[e].Category != registry.CatRecipient && reg.Ecosystems[e].Category != registry.CatHubStorage {
				continue
			}
			avail := stocks[e].TotalAvailable()
			target := int(float64(stocks[e].StockCapacity) * 0.45 * forecastMult)
			if avail < target && bud.CurrentBudgetCredit >= 20 {
				buy := (target - avail) / 3
				if buy < 1 {
					buy = 1
				}
				space := stocks[e].StockCapacity - avail
				if buy > space {
					buy = space
				}
				cost := int64(buy * 2)
				if cost > bud.CurrentBudgetCredit {
					buy = int(bud.CurrentBudgetCredit / 2)
					cost = int64(buy * 2)
				}
				if buy > 0 {
					stocks[e].AddStock(buy, 0)
					stocks[e].PurchasedFood += buy
					bud.CurrentBudgetCredit -= cost
					bud.ProcurementSpendCredit += cost
				}
			}
		}
	}
	_ = demands
}

// BudgetLedgerResidual returns init + donation_cash - (procurement + logistics + final_budget). Must be 0.
func (b *BudgetState) BudgetLedgerResidual() int64 {
	lhs := b.InitBudgetCredit + b.DonationCashCredit
	rhs := b.ProcurementSpendCredit + b.LogisticsSpendCredit + b.CurrentBudgetCredit
	return lhs - rhs
}
