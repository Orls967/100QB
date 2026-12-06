package output

import (
	"bufio"
	"fmt"
	"os"
	"path/filepath"
	"strconv"
	"strings"

	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/model"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/rng"
)

const csvHeader = "_scenario,disruption,flow,weather,cap_level,rule,policy," +
	"served_demand_unit,lost_demand_unit,dock_imbalance_ratio,empty_dock_tick,full_dock_tick," +
	"truck_distance_unit,battery_depleted_vehicle_unit,charge_energy_unit,parking_violation_unit," +
	"average_walk_distance_unit,price_induced_loss_unit,median_recovery_tick,pair_interaction_score," +
	"demand_residual,vehicle_residual,battery_residual,observed_pairs,missing_pairs,self_pairs\n"

// FormatFloatFixed formats a float64 deterministically with 6 decimal places without locale dependency.
func FormatFloatFixed(v float64, prec int) string {
	return strconv.FormatFloat(v, 'f', prec, 64)
}

// FormatScenarioRow formats a single ScenarioResult into a deterministic CSV line (including trailing \n).
func FormatScenarioRow(r *model.ScenarioResult) string {
	return fmt.Sprintf(
		"%s,%d,%d,%d,%d,%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%s,%d,%s,%s,%d,%d,%d,%d,%d,%d\n",
		r.Code,
		r.Disruption,
		r.Flow,
		r.Weather,
		r.CapLevel,
		r.Rule,
		r.Policy,
		r.ServedDemandUnit,
		r.LostDemandUnit,
		FormatFloatFixed(r.DockImbalanceRatio, 6),
		r.EmptyDockTick,
		r.FullDockTick,
		r.TruckDistanceUnit,
		r.BatteryDepletedVehicleUnit,
		r.ChargeEnergyUnit,
		r.ParkingViolationUnit,
		FormatFloatFixed(r.AverageWalkDistanceUnit, 6),
		r.PriceInducedLossUnit,
		FormatFloatFixed(r.MedianRecoveryTick, 4),
		FormatFloatFixed(r.PairInteractionScore, 6),
		r.DemandResidual,
		r.VehicleResidual,
		r.BatteryResidual,
		r.ObservedPairs,
		r.MissingPairs,
		r.SelfPairs,
	)
}

// WriteScenariosCSV writes scenarios_all.csv, the first 60 sample CSVs, and returns the exact FNV-1a hex hash of scenarios_all.csv.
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

	for i := range results {
		row := FormatScenarioRow(&results[i])
		if _, err := bw.WriteString(row); err != nil {
			return "", err
		}
		h.WriteString(row)

		if writeSamples && i < 60 {
			sp := filepath.Join(samplesDir, fmt.Sprintf("sc_%05d.csv", i))
			hIdx := strings.IndexByte(csvHeader, ',')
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

// WriteTracesCSV writes reference and sentinel traces to traces/trace_all_018a.csv.
func WriteTracesCSV(outDir string, traces []model.TraceEntry) error {
	trDir := filepath.Join(outDir, "traces")
	if err := os.MkdirAll(trDir, 0o755); err != nil {
		return err
	}
	p := filepath.Join(trDir, "trace_all_018a.csv")
	f, err := os.Create(p)
	if err != nil {
		return err
	}
	defer f.Close()

	bw := bufio.NewWriter(f)
	if _, err := bw.WriteString("scenario,tick,event,served_demand_unit,lost_demand_unit,available_vehicle_unit,charge_unit\n"); err != nil {
		return err
	}
	for _, t := range traces {
		line := fmt.Sprintf("%s,%d,%s,%d,%d,%d,%d\n", t.ScenarioCode, t.Tick, t.Event, t.Served, t.Lost, t.Available, t.ChargeUnit)
		if _, err := bw.WriteString(line); err != nil {
			return err
		}
	}
	return bw.Flush()
}
