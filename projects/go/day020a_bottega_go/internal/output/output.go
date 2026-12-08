package output

import (
	"bufio"
	"encoding/json"
	"fmt"
	"os"
	"path/filepath"
	"strconv"
	"strings"

	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/model"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/rng"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/stages"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/stats"
)

// CSVHeader is the deterministic header for scenarios_all.csv and sample CSVs.
const CSVHeader = "_scenario,disruption,demand,supply,capacity,rule,policy,placed_apprentice_unit,dropped_apprentice_unit,certified_skill_unit,turnover_lost_skill_unit,mentor_load_peak_unit,placement_wait_tick,underqualified_wait_tick,farm_wait_tick,referral_wait_tick,no_show_idle_mentor_hour_unit,offseason_idle_mentor_hour_unit,training_access_gap_ratio,median_recovery_tick,pair_interaction_score,apprentice_ledger_residual,skill_ledger_residual,mentor_ledger_residual,observed_pairs,missing_pairs,self_pairs\n"

// FormatScenarioRow formats a single ScenarioResult deterministically without locale dependence.
func FormatScenarioRow(r *model.ScenarioResult) string {
	var b strings.Builder
	b.Grow(220)
	b.WriteString(fmt.Sprintf("sc_%05d,", r.ScenarioID))
	b.WriteString(scenarios.DisruptionNames[r.Disruption])
	b.WriteByte(',')
	b.WriteString(scenarios.DemandNames[r.Demand])
	b.WriteByte(',')
	b.WriteString(scenarios.SupplyNames[r.Supply])
	b.WriteByte(',')
	b.WriteString(scenarios.CapacityNames[r.Capacity])
	b.WriteByte(',')
	b.WriteString(scenarios.RuleNames[r.Rule])
	b.WriteByte(',')
	b.WriteString(scenarios.PolicyNames[r.Policy])
	b.WriteByte(',')
	b.WriteString(strconv.Itoa(r.PlacedApprenticeUnit))
	b.WriteByte(',')
	b.WriteString(strconv.Itoa(r.DroppedApprenticeUnit))
	b.WriteByte(',')
	b.WriteString(strconv.Itoa(r.CertifiedSkillUnit))
	b.WriteByte(',')
	b.WriteString(strconv.Itoa(r.TurnoverLostSkillUnit))
	b.WriteByte(',')
	b.WriteString(strconv.FormatFloat(r.MentorLoadPeakUnit, 'f', 4, 64))
	b.WriteByte(',')
	b.WriteString(strconv.FormatFloat(r.PlacementWaitTick, 'f', 4, 64))
	b.WriteByte(',')
	b.WriteString(strconv.FormatFloat(r.UnderqualifiedWaitTick, 'f', 4, 64))
	b.WriteByte(',')
	b.WriteString(strconv.FormatFloat(r.FarmWaitTick, 'f', 4, 64))
	b.WriteByte(',')
	b.WriteString(strconv.FormatFloat(r.ReferralWaitTick, 'f', 4, 64))
	b.WriteByte(',')
	b.WriteString(strconv.Itoa(r.NoShowIdleMentorHourUnit))
	b.WriteByte(',')
	b.WriteString(strconv.Itoa(r.OffseasonIdleMentorHour))
	b.WriteByte(',')
	b.WriteString(strconv.FormatFloat(r.TrainingAccessGapRatio, 'f', 4, 64))
	b.WriteByte(',')
	b.WriteString(strconv.FormatFloat(r.MedianRecoveryTick, 'f', 1, 64))
	b.WriteByte(',')
	b.WriteString(strconv.FormatFloat(r.PairInteractionScore, 'f', 6, 64))
	b.WriteByte(',')
	b.WriteString(strconv.Itoa(r.ApprenticeLedgerResidual))
	b.WriteByte(',')
	b.WriteString(strconv.Itoa(r.SkillLedgerResidual))
	b.WriteByte(',')
	b.WriteString(strconv.Itoa(r.MentorLedgerResidual))
	b.WriteByte(',')
	b.WriteString(strconv.Itoa(r.ObservedPairs))
	b.WriteByte(',')
	b.WriteString(strconv.Itoa(r.MissingPairs))
	b.WriteByte(',')
	b.WriteString(strconv.Itoa(r.SelfPairs))
	b.WriteByte('\n')
	return b.String()
}

// WriteScenariosCSV writes scenarios_all.csv (with _file prefix matching merge_scenarios.py verify)
// and returns the exact FNV-1a 64-bit hash over the CSV bytes.
func WriteScenariosCSV(path string, results []model.ScenarioResult) (string, error) {
	f, err := os.Create(path)
	if err != nil {
		return "", err
	}
	defer f.Close()

	w := bufio.NewWriterSize(f, 1<<20)
	h := rng.NewFNV1a()

	header := "_file," + CSVHeader
	if _, err := w.WriteString(header); err != nil {
		return "", err
	}
	h.WriteString(header)

	for i := range results {
		row := fmt.Sprintf("sc_%05d,", results[i].ScenarioID) + FormatScenarioRow(&results[i])
		if _, err := w.WriteString(row); err != nil {
			return "", err
		}
		h.WriteString(row)
	}
	if err := w.Flush(); err != nil {
		return "", err
	}
	return h.Hex(), nil
}

// WriteSamples writes the first 60 scenario sample CSVs (samples/sc_00000.csv .. sc_00059.csv).
func WriteSamples(samplesDir string, results []model.ScenarioResult) error {
	if err := os.MkdirAll(samplesDir, 0o755); err != nil {
		return err
	}
	n := 60
	if len(results) < n {
		n = len(results)
	}
	for i := 0; i < n; i++ {
		p := filepath.Join(samplesDir, fmt.Sprintf("sc_%05d.csv", i))
		content := CSVHeader + FormatScenarioRow(&results[i])
		if err := os.WriteFile(p, []byte(content), 0o644); err != nil {
			return err
		}
	}
	return nil
}

// WriteTraces writes sentinel & reference tick traces to traces/trace_sentinel_020a.csv.
func WriteTraces(path string, records []model.TraceRecord) error {
	if err := os.MkdirAll(filepath.Dir(path), 0o755); err != nil {
		return err
	}
	f, err := os.Create(path)
	if err != nil {
		return err
	}
	defer f.Close()
	w := bufio.NewWriter(f)
	if _, err := w.WriteString("scenario_id,tick,event,placed,dropped,used_hours,certified_skill\n"); err != nil {
		return err
	}
	for _, rec := range records {
		line := fmt.Sprintf("%d,%d,%s,%d,%d,%d,%d\n", rec.ScenarioID, rec.Tick, rec.Event, rec.Placed, rec.Dropped, rec.UsedHours, rec.CertSkill)
		if _, err := w.WriteString(line); err != nil {
			return err
		}
	}
	return w.Flush()
}

// WriteStages writes stages_summary.json for S001..S165.
func WriteStages(stagesDir string, list []stages.StageEntry) error {
	if err := os.MkdirAll(stagesDir, 0o755); err != nil {
		return err
	}
	raw, err := json.MarshalIndent(list, "", "  ")
	if err != nil {
		return err
	}
	return os.WriteFile(filepath.Join(stagesDir, "stages_summary.json"), raw, 0o644)
}

// WriteManifest writes a logical manifest summary and returns total logical manifest entries.
func WriteManifest(outDir string, scenarioCount, svgCount, stageCount, traceCount, sampleCount int) (int, error) {
	total := scenarioCount + svgCount + stageCount + traceCount + sampleCount
	doc := map[string]any{
		"scenario_rows":            scenarioCount,
		"svg_files":                svgCount,
		"stages_completed":         stageCount,
		"trace_records":            traceCount,
		"sample_files":             sampleCount,
		"logical_manifest_entries": total,
	}
	raw, err := json.MarshalIndent(doc, "", "  ")
	if err != nil {
		return 0, err
	}
	if err := os.WriteFile(filepath.Join(outDir, "manifest_summary.json"), raw, 0o644); err != nil {
		return 0, err
	}
	return total, nil
}

// WriteResultsJSON writes outputs/day020a/results.json with full SIM-06 schema.
func WriteResultsJSON(path string, payload map[string]any) error {
	raw, err := json.MarshalIndent(payload, "", "  ")
	if err != nil {
		return err
	}
	return os.WriteFile(path, append(raw, '\n'), 0o644)
}

// Unused import guard for stats if needed
var _ = stats.CriterionResult{}
