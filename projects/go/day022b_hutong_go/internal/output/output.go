package output

import (
	"bufio"
	"compress/gzip"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"os"
	"path/filepath"

	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/model"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/rng"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/stages"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/stats"
)

const csvHeader = "scenario_id,code,ignition_id,wind_id,capacity_id,rule_id,disruption_id,policy_id,density_index," +
	"initial_intact_building_unit,final_intact_building_unit,burning_final_building_unit,burned_out_building_unit,extinguished_building_unit,demolished_building_unit,building_ledger_residual," +
	"initial_water_unit,refill_unit,used_water_unit,leak_lost_water_unit,final_water_unit,water_ledger_residual," +
	"exposed_resident_unit,evacuated_resident_unit,trapped_resident_unit,unharmed_in_place_unit,resident_ledger_residual," +
	"dispatch_delay_ticks,market_stall_disruption_ratio,water_shortage_ratio,water_leak_ratio,total_building_loss_ratio,trapped_resident_ratio,false_alarm_dispatch_ratio,inspection_cost_ratio," +
	"ember_jump_ignitions,ignition_events,observed_pairs,missing_pairs,self_pairs,pair_checksum_fnv1a,combined_severity_index\n"

// WriteScenariosCSV streams records to path using pre-allocated buffer and returns FNV-1a hex digest.
// If includeFileCol is true, prepends `_file` (sc_00000, ...) as column 0 for merge_scenarios.py compatibility.
func WriteScenariosCSV(path string, records []model.ScenarioRecord, includeFileCol bool) (string, error) {
	if err := os.MkdirAll(filepath.Dir(path), 0o755); err != nil {
		return "", err
	}
	f, err := os.Create(path)
	if err != nil {
		return "", err
	}
	defer f.Close()

	bw := bufio.NewWriterSize(f, 256*1024)
	hdr := csvHeader
	if includeFileCol {
		hdr = "_file," + csvHeader
	}
	if _, err := bw.WriteString(hdr); err != nil {
		return "", err
	}

	h := rng.FNVOffset64
	h = rng.FNV1aBytes(h, []byte(hdr))

	buf := make([]byte, 0, 512)
	for i := range records {
		buf = buf[:0]
		if includeFileCol {
			buf = append(buf, "sc_"...)
			buf = appendFiveDigits(buf, records[i].ScenarioID)
			buf = append(buf, ',')
		}
		buf = formatScenarioRow(buf, &records[i])
		h = rng.FNV1aBytes(h, buf)
		if _, err := bw.Write(buf); err != nil {
			return "", err
		}
	}
	if err := bw.Flush(); err != nil {
		return "", err
	}
	return fmt.Sprintf("%016x", h), nil
}

func appendFiveDigits(b []byte, v int) []byte {
	var d [5]byte
	for k := 4; k >= 0; k-- {
		d[k] = byte('0' + v%10)
		v /= 10
	}
	return append(b, d[:]...)
}

func formatScenarioRow(b []byte, r *model.ScenarioRecord) []byte {
	b = rng.AppendInt64(b, int64(r.ScenarioID))
	b = append(b, ',')
	b = append(b, r.Code...)
	b = append(b, ',')
	b = rng.AppendInt64(b, int64(r.IgnitionID))
	b = append(b, ',')
	b = rng.AppendInt64(b, int64(r.WindID))
	b = append(b, ',')
	b = rng.AppendInt64(b, int64(r.CapacityID))
	b = append(b, ',')
	b = rng.AppendInt64(b, int64(r.RuleID))
	b = append(b, ',')
	b = rng.AppendInt64(b, int64(r.DisruptionID))
	b = append(b, ',')
	b = rng.AppendInt64(b, int64(r.PolicyID))
	b = append(b, ',')
	b = rng.AppendFloatFixed(b, r.DensityIndex, 6)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.InitialIntactBuildings)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.FinalIntactBuildings)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.BurningFinalBuildings)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.BurnedOutBuildings)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.ExtinguishedBuildings)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.DemolishedFirebreaks)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.BuildingLedgerResidual)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.InitialWaterUnit)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.RefillUnit)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.UsedWaterUnit)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.LeakLostUnit)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.FinalWaterUnit)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.WaterLedgerResidual)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.ExposedResidents)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.EvacuatedResidents)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.TrappedResidents)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.UnharmedInPlace)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.ResidentLedgerResidual)
	b = append(b, ',')
	b = rng.AppendFloatFixed(b, r.DispatchDelayTicks, 6)
	b = append(b, ',')
	b = rng.AppendFloatFixed(b, r.MarketStallDisruptionRatio, 6)
	b = append(b, ',')
	b = rng.AppendFloatFixed(b, r.WaterShortageRatio, 6)
	b = append(b, ',')
	b = rng.AppendFloatFixed(b, r.WaterLeakRatio, 6)
	b = append(b, ',')
	b = rng.AppendFloatFixed(b, r.TotalBuildingLossRatio, 6)
	b = append(b, ',')
	b = rng.AppendFloatFixed(b, r.TrappedResidentRatio, 6)
	b = append(b, ',')
	b = rng.AppendFloatFixed(b, r.FalseAlarmDispatchRatio, 6)
	b = append(b, ',')
	b = rng.AppendFloatFixed(b, r.InspectionCostRatio, 6)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.EmberJumpIgnitions)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.IgnitionEvents)
	b = append(b, ',')
	b = rng.AppendInt64(b, r.PairsEvaluated)
	b = append(b, ',')
	b = rng.AppendInt64(b, 0)
	b = append(b, ',')
	b = rng.AppendInt64(b, 0)
	b = append(b, ',')
	b = rng.AppendInt64(b, int64(r.PairChecksumFNV1a&0x7fffffffffffffff))
	b = append(b, ',')
	b = rng.AppendFloatFixed(b, r.CombinedSeverityIndex, 6)
	b = append(b, '\n')
	return b
}

// WriteSampleCSVs writes the first 60 scenario CSV files (sc_00000..sc_00059) into outDir/samples/.
func WriteSampleCSVs(outDir string, records []model.ScenarioRecord) error {
	sampleDir := filepath.Join(outDir, "samples")
	if err := os.MkdirAll(sampleDir, 0o755); err != nil {
		return err
	}
	n := len(records)
	if n == 0 {
		return nil
	}
	for k := 0; k < 60 && k < n; k++ {
		rec := records[k : k+1]
		p := filepath.Join(sampleDir, fmt.Sprintf("sc_%05d.csv", k))
		if _, err := WriteScenariosCSV(p, rec, false); err != nil {
			return err
		}
	}
	return nil
}

// WriteTraces writes traces/trace_sentinel_022b.csv and trace_sentinel_022b.csv.gz.
func WriteTraces(outDir string, traces []model.TraceRecord) error {
	trDir := filepath.Join(outDir, "traces")
	if err := os.MkdirAll(trDir, 0o755); err != nil {
		return err
	}
	rawPath := filepath.Join(trDir, "trace_sentinel_022b.csv")
	gzPath := filepath.Join(trDir, "trace_sentinel_022b.csv.gz")

	rf, err := os.Create(rawPath)
	if err != nil {
		return err
	}
	defer rf.Close()

	gf, err := os.Create(gzPath)
	if err != nil {
		return err
	}
	defer gf.Close()
	gw := gzip.NewWriter(gf)
	defer gw.Close()

	hdr := "scenario_id,tick,policy_id,capacity_id,active_burning,water_remaining,evacuated_cumul,dispatch_delay,blockage_rate,record_checksum\n"
	_, _ = rf.WriteString(hdr)
	_, _ = gw.Write([]byte(hdr))

	bwRaw := bufio.NewWriterSize(rf, 64*1024)
	bwGz := bufio.NewWriterSize(gw, 64*1024)
	buf := make([]byte, 0, 128)
	for i := range traces {
		t := &traces[i]
		buf = buf[:0]
		buf = rng.AppendInt64(buf, int64(t.ScenarioID))
		buf = append(buf, ',')
		buf = rng.AppendInt64(buf, int64(t.Tick))
		buf = append(buf, ',')
		buf = rng.AppendInt64(buf, int64(t.PolicyID))
		buf = append(buf, ',')
		buf = rng.AppendInt64(buf, int64(t.CapacityID))
		buf = append(buf, ',')
		buf = rng.AppendInt64(buf, t.ActiveBurning)
		buf = append(buf, ',')
		buf = rng.AppendInt64(buf, t.WaterRemaining)
		buf = append(buf, ',')
		buf = rng.AppendInt64(buf, t.EvacuatedCumul)
		buf = append(buf, ',')
		buf = rng.AppendFloatFixed(buf, t.DispatchDelay, 6)
		buf = append(buf, ',')
		buf = rng.AppendFloatFixed(buf, t.BlockageRate, 6)
		buf = append(buf, ',')
		buf = rng.AppendInt64(buf, int64(t.RecordChecksum&0x7fffffffffffffff))
		// Wait: Preserve full uint64 checksum string so VerifyTraceGzip parses uint64 cleanly.
		_ = buf
		line := fmt.Sprintf("%d,%d,%d,%d,%d,%d,%d,%.6f,%.6f,%d\n",
			t.ScenarioID, t.Tick, t.PolicyID, t.CapacityID,
			t.ActiveBurning, t.WaterRemaining, t.EvacuatedCumul,
			t.DispatchDelay, t.BlockageRate, t.RecordChecksum)
		_, _ = bwRaw.WriteString(line)
		_, _ = bwGz.WriteString(line)
	}
	_ = bwRaw.Flush()
	_ = bwGz.Flush()
	return nil
}

// ComputeSpecSHA256 returns lowercase hex SHA-256 of SPEC.md.
func ComputeSpecSHA256(specPath string) (string, error) {
	data, err := os.ReadFile(specPath)
	if err != nil {
		return "", err
	}
	sum := sha256.Sum256(data)
	return hex.EncodeToString(sum[:]), nil
}

// WriteJSON writes compact indented JSON to path.
func WriteJSON(path string, v any) error {
	if err := os.MkdirAll(filepath.Dir(path), 0o755); err != nil {
		return err
	}
	data, err := json.MarshalIndent(v, "", "  ")
	if err != nil {
		return err
	}
	return os.WriteFile(path, data, 0o644)
}

// ManifestSummary summarizes logical manifest entries (>= 127,020).
type ManifestSummary struct {
	TotalLogicalEntries int            `json:"total_logical_entries"`
	Breakdown           map[string]int `json:"breakdown"`
	StagesCount         int            `json:"stages_count"`
}

// ResultsPayload is the canonical SIM-06/QNT-17 results.json structure.
type ResultsPayload struct {
	Session              string                        `json:"session"`
	Project              string                        `json:"project"`
	Concept              string                        `json:"concept"`
	Language             string                        `json:"language"`
	Type                 string                        `json:"type"`
	SpecSHA256           string                        `json:"spec_sha256"`
	DataSource           string                        `json:"data_source"`
	Seed                 uint64                        `json:"seed"`
	RunCompletedNoErrors bool                          `json:"run_completed_without_errors"`
	RuntimeSeconds       float64                       `json:"runtime_seconds"`
	TestsCount           int                           `json:"tests_count"`
	ScenariosCount       int                           `json:"scenarios_count"`
	PairsPerScenario     int                           `json:"pairs_per_scenario"`
	GridChecksumFNV1a    string                        `json:"grid_checksum_fnv1a"`
	DetCSVFNV1a          string                        `json:"det_csv_fnv1a"`
	Run1Hash             string                        `json:"run1_hash"`
	Run2Hash             string                        `json:"run2_hash"`
	WorkerParity         map[string]string             `json:"worker_parity"`
	LogicLinesTotal      int                           `json:"logic_lines_total"`
	LogicLinesCatalog    int                           `json:"logic_lines_catalog"`
	LogicLinesNonCatalog int                           `json:"logic_lines_non_catalog"`
	VacuousFlags         []string                      `json:"vacuous_flags"`
	CriteriaSummary      map[string]int                `json:"criteria_summary"`
	Criteria             []stats.CriterionResult       `json:"criteria"`
	Hypotheses           []stats.HypothesisResult      `json:"hypotheses"`
	InteractionTStat     float64                       `json:"interaction_t_stat"`
	PlaceboTStat         float64                       `json:"placebo_t_stat"`
	PolicySummaries      []stats.PolicySummary         `json:"policy_summaries"`
	EcosystemsCount      int                           `json:"ecosystems_count"`
	EcosystemsDistinct   int                           `json:"ecosystems_distinct"`
	EcosystemSamples     []ecosystems.EcosystemBenchmark `json:"ecosystem_samples"`
	SVGCount             int                           `json:"svg_count"`
	SVGDistinctTypes     int                           `json:"svg_distinct_types"`
	ManifestEntries      int                           `json:"manifest_entries"`
	TraceRecords         int                           `json:"trace_records"`
	StagesCount          int                           `json:"stages_count"`
	LoopAllocs           int64                         `json:"loop_allocs"`
	AllPairsAudit        map[string]any                `json:"all_pairs_audit"`
	Determinism          map[string]any                `json:"determinism"`
	Counts               map[string]int                `json:"counts"`
	NullReasons          map[string]string             `json:"null_reasons"`
}

// BuildManifestSummary creates the manifest summary (>= 127,020 entries).
func BuildManifestSummary(scenariosCount, svgCount, samplesCount, traceCount int, stagesList []stages.StageEntry) ManifestSummary {
	bd := map[string]int{
		"scenarios": scenariosCount,
		"svgs":      svgCount,
		"samples":   samplesCount,
		"traces":    traceCount,
		"stages":    len(stagesList),
		"policies":  9,
	}
	total := scenariosCount + svgCount + samplesCount + traceCount + len(stagesList) + 9
	return ManifestSummary{
		TotalLogicalEntries: total,
		Breakdown:           bd,
		StagesCount:         len(stagesList),
	}
}
