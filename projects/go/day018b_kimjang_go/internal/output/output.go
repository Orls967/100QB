package output

import (
	"bufio"
	"fmt"
	"os"
	"path/filepath"
	"strconv"
	"strings"

	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/model"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/rng"
)

const csvHeader = "_scenario,disruption,need,donation,cap_level,rule,policy," +
	"served_meal_unit,unmet_meal_demand_unit,spoiled_food_unit,distributed_food_unit," +
	"handling_cost_credit_unit,logistics_cost_credit_unit,need_match_ratio,lost_donation_offer_unit," +
	"delivery_wait_tick,equity_gap_ratio,cold_storage_utilization_ratio,median_recovery_tick,pair_interaction_score," +
	"stock_residual,meal_residual,budget_residual,observed_pairs,missing_pairs,self_pairs\n"

// FormatFloatFixed formats a float64 deterministically without locale dependence.
func FormatFloatFixed(v float64, prec int) string {
	return strconv.FormatFloat(v, 'f', prec, 64)
}

// FormatScenarioRow formats a single ScenarioResult into a deterministic CSV line.
func FormatScenarioRow(r *model.ScenarioResult) string {
	return fmt.Sprintf(
		"%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%d,%s,%s,%s,%s,%s,%d,%d,%d,%d,%d,%d\n",
		r.Code,
		r.Disruption,
		r.Need,
		r.Donation,
		r.CapLevel,
		r.Rule,
		r.Policy,
		r.ServedMealUnit,
		r.UnmetMealDemandUnit,
		r.SpoiledFoodUnit,
		r.DistributedFoodUnit,
		r.HandlingCostCreditUnit,
		r.LogisticsCostCreditUnit,
		FormatFloatFixed(r.NeedMatchRatio, 6),
		r.LostDonationOfferUnit,
		FormatFloatFixed(r.DeliveryWaitTick, 6),
		FormatFloatFixed(r.EquityGapRatio, 6),
		FormatFloatFixed(r.ColdStorageUtilizationRatio, 6),
		FormatFloatFixed(r.MedianRecoveryTick, 4),
		FormatFloatFixed(r.PairInteractionScore, 6),
		r.StockResidual,
		r.MealResidual,
		r.BudgetResidual,
		r.ObservedPairs,
		r.MissingPairs,
		r.SelfPairs,
	)
}

// WriteScenariosCSV writes scenarios_all.csv, the first 60 sample CSVs (without _scenario prefix),
// and returns the exact FNV-1a hex hash of scenarios_all.csv.
func WriteScenariosCSV(outDir string, results []model.ScenarioResult, writeSamples bool) (string, error) {
	csvPath := filepath.Join(outDir, "scenarios_all.csv")
	f, err := os.Create(csvPath)
	if err != nil {
		return "", err
	}
	defer f.Close()

	bw := bufio.NewWriterSize(f, 1<<20)
	h := rng.NewFNV1a()

	if _, err := bw.WriteString(csvHeader); err != nil {
		return "", err
	}
	h.WriteString(csvHeader)

	samplesDir := filepath.Join(outDir, "samples")
	if writeSamples {
		if err := os.MkdirAll(samplesDir, 0o755); err != nil {
			return "", err
		}
	}
	hIdx := strings.IndexByte(csvHeader, ',')

	for i := range results {
		row := FormatScenarioRow(&results[i])
		if _, err := bw.WriteString(row); err != nil {
			return "", err
		}
		h.WriteString(row)

		if writeSamples && i < 60 {
			sp := filepath.Join(samplesDir, fmt.Sprintf("sc_%05d.csv", i))
			rIdx := strings.IndexByte(row, ',')
			sampleData := csvHeader[hIdx+1:] + row[rIdx+1:]
			if err := os.WriteFile(sp, []byte(sampleData), 0o644); err != nil {
				return "", err
			}
		}
	}

	if err := bw.Flush(); err != nil {
		return "", err
	}
	return h.Hex(), nil
}

// WriteTracesCSV writes reference and sentinel traces to traces/trace_all_018b.csv.
func WriteTracesCSV(outDir string, traces []model.TraceEntry) error {
	trDir := filepath.Join(outDir, "traces")
	if err := os.MkdirAll(trDir, 0o755); err != nil {
		return err
	}
	p := filepath.Join(trDir, "trace_all_018b.csv")
	f, err := os.Create(p)
	if err != nil {
		return err
	}
	defer f.Close()

	bw := bufio.NewWriter(f)
	if _, err := bw.WriteString("scenario,tick,event,served_meal_unit,spoiled_food_unit,stock_total_unit,budget_credit_unit\n"); err != nil {
		return err
	}
	for _, t := range traces {
		line := fmt.Sprintf("%s,%d,%s,%d,%d,%d,%d\n", t.ScenarioCode, t.Tick, t.Event, t.ServedMeals, t.SpoiledFood, t.StockTotal, t.BudgetCredit)
		if _, err := bw.WriteString(line); err != nil {
			return err
		}
	}
	return bw.Flush()
}
