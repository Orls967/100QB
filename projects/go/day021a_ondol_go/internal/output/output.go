package output

import (
	"bufio"
	"bytes"
	"fmt"
	"os"
	"path/filepath"

	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/model"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/rng"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/stages"
)

const scenariosHeader = "_scenario,disruption,heat_regime,clim_regime,capacity,rule,policy," +
	"init_buf_heat_unit,gen_heat_unit,delivered_heat_unit,pipe_loss_heat_unit,final_buf_heat_unit,internal_xfer_heat_unit," +
	"init_backlog_retrofit_unit,req_retrofit_unit,completed_retrofit_unit,deferred_retrofit_unit,final_backlog_retrofit_unit," +
	"init_free_slot_unit,opened_slot_unit,used_slot_unit,idle_lost_slot_unit,final_free_slot_unit," +
	"unmet_heat_unit,peak_heat_load_unit,retrofit_wait_tick,newblock_wait_tick,cold_wait_tick," +
	"no_show_idle_slot_unit,summer_idle_slot_unit,insulation_gap_ratio,median_recovery_tick,pair_coupling_score," +
	"expected_pairs,observed_pairs,missing_pairs,self_pairs\n"

// FormatScenarioRow appends one deterministic CSV row to buf.
func FormatScenarioRow(buf []byte, r model.ScenarioResult) []byte {
	buf = append(buf, "sc_"...)
	buf = appendZeroPadded(buf, r.Spec.ID, 5)
	buf = append(buf, ',')
	buf = rng.AppendInt64(buf, int64(r.Spec.Disruption))
	buf = append(buf, ',')
	buf = rng.AppendInt64(buf, int64(r.Spec.HeatRegime))
	buf = append(buf, ',')
	buf = rng.AppendInt64(buf, int64(r.Spec.ClimRegime))
	buf = append(buf, ',')
	buf = rng.AppendInt64(buf, int64(r.Spec.Capacity))
	buf = append(buf, ',')
	buf = rng.AppendInt64(buf, int64(r.Spec.Rule))
	buf = append(buf, ',')
	buf = rng.AppendInt64(buf, int64(r.Spec.Policy))
	buf = append(buf, ',')

	ints := [16]int64{
		r.InitBufHeatUnit, r.GeneratedHeatUnit, r.DeliveredHeatUnit, r.PipeLossHeatUnit, r.FinalBufHeatUnit, r.InternalXferHeatUnit,
		r.InitBacklogRetrofitUnit, r.ReqRetrofitUnit, r.CompletedRetrofitUnit, r.DeferredRetrofitUnit, r.FinalBacklogRetrofitUnit,
		r.InitFreeSlotUnit, r.OpenedSlotUnit, r.UsedSlotUnit, r.IdleLostSlotUnit, r.FinalFreeSlotUnit,
	}
	for _, v := range ints {
		buf = rng.AppendInt64(buf, v)
		buf = append(buf, ',')
	}

	buf = rng.AppendInt64(buf, r.UnmetHeatUnit)
	buf = append(buf, ',')
	buf = rng.AppendInt64(buf, r.PeakHeatLoadUnit)
	buf = append(buf, ',')
	buf = rng.AppendFloatFixed(buf, r.RetrofitWaitTick, 4)
	buf = append(buf, ',')
	buf = rng.AppendFloatFixed(buf, r.NewblockWaitTick, 4)
	buf = append(buf, ',')
	buf = rng.AppendFloatFixed(buf, r.ColdWaitTick, 4)
	buf = append(buf, ',')
	buf = rng.AppendInt64(buf, r.NoShowIdleSlotUnit)
	buf = append(buf, ',')
	buf = rng.AppendInt64(buf, r.SummerIdleSlotUnit)
	buf = append(buf, ',')
	buf = rng.AppendFloatFixed(buf, r.InsulationGapRatio, 6)
	buf = append(buf, ',')
	buf = rng.AppendFloatFixed(buf, r.MedianRecoveryTick, 2)
	buf = append(buf, ',')
	buf = rng.AppendFloatFixed(buf, r.PairCouplingScore, 6)
	buf = append(buf, ',')
	buf = rng.AppendInt64(buf, r.ExpectedPairs)
	buf = append(buf, ',')
	buf = rng.AppendInt64(buf, r.ObservedPairs)
	buf = append(buf, ',')
	buf = rng.AppendInt64(buf, r.MissingPairs)
	buf = append(buf, ',')
	buf = rng.AppendInt64(buf, r.SelfPairs)
	buf = append(buf, '\n')
	return buf
}

func appendZeroPadded(buf []byte, v int, width int) []byte {
	var tmp [16]byte
	for i := width - 1; i >= 0; i-- {
		tmp[i] = byte('0' + v%10)
		v /= 10
	}
	return append(buf, tmp[:width]...)
}

// WriteScenariosCSV writes all scenario rows deterministically and returns the 64-bit FNV-1a hex hash.
func WriteScenariosCSV(path string, results []model.ScenarioResult) (string, error) {
	f, err := os.Create(path)
	if err != nil {
		return "", err
	}
	defer f.Close()

	bw := bufio.NewWriterSize(f, 1<<20)
	h := rng.NewFNV1a()
	h.WriteString(scenariosHeader)
	if _, err := bw.WriteString(scenariosHeader); err != nil {
		return "", err
	}

	rowBuf := make([]byte, 0, 512)
	for _, r := range results {
		rowBuf = FormatScenarioRow(rowBuf[:0], r)
		h.WriteBytes(rowBuf)
		if _, err := bw.Write(rowBuf); err != nil {
			return "", err
		}
	}
	if err := bw.Flush(); err != nil {
		return "", err
	}
	return h.Hex(), nil
}

// HashScenariosCSV computes the FNV-1a hex hash in memory without writing to disk.
func HashScenariosCSV(results []model.ScenarioResult) string {
	h := rng.NewFNV1a()
	h.WriteString(scenariosHeader)
	rowBuf := make([]byte, 0, 512)
	for _, r := range results {
		rowBuf = FormatScenarioRow(rowBuf[:0], r)
		h.WriteBytes(rowBuf)
	}
	return h.Hex()
}

// WriteSamples writes the first 60 scenario samples (sc_00000.csv .. sc_00059.csv) without the leading _scenario column,
// matching scripts/merge_scenarios.py verify expectations.
func WriteSamples(dir string, results []model.ScenarioResult) error {
	if err := os.MkdirAll(dir, 0o755); err != nil {
		return err
	}
	limit := 60
	if len(results) < limit {
		limit = len(results)
	}
	_, headRest, _ := bytes.Cut([]byte(scenariosHeader), []byte(","))
	rowBuf := make([]byte, 0, 512)
	outBuf := make([]byte, 0, 512)
	for i := 0; i < limit; i++ {
		p := filepath.Join(dir, fmt.Sprintf("sc_%05d.csv", i))
		rowBuf = FormatScenarioRow(rowBuf[:0], results[i])
		_, rowRest, _ := bytes.Cut(rowBuf, []byte(","))
		outBuf = outBuf[:0]
		outBuf = append(outBuf, headRest...)
		outBuf = append(outBuf, rowRest...)
		if err := os.WriteFile(p, outBuf, 0o644); err != nil {
			return err
		}
	}
	return nil
}

// WriteTraces writes reference and sentinel trace events to CSV.
func WriteTraces(path string, traces []model.TraceRecord) error {
	if err := os.MkdirAll(filepath.Dir(path), 0o755); err != nil {
		return err
	}
	f, err := os.Create(path)
	if err != nil {
		return err
	}
	defer f.Close()
	bw := bufio.NewWriterSize(f, 256*1024)
	_, _ = bw.WriteString("scenario_id,tick,src_ent,dst_ent,route_kind,delivered_heat,pipe_loss_heat,completed_retrofit,slots_used\n")
	buf := make([]byte, 0, 128)
	for _, tr := range traces {
		buf = buf[:0]
		buf = rng.AppendInt64(buf, int64(tr.ScenarioID))
		buf = append(buf, ',')
		buf = rng.AppendInt64(buf, int64(tr.Tick))
		buf = append(buf, ',')
		buf = rng.AppendInt64(buf, int64(tr.SrcEnt))
		buf = append(buf, ',')
		buf = rng.AppendInt64(buf, int64(tr.DstEnt))
		buf = append(buf, ',')
		buf = rng.AppendInt64(buf, int64(tr.RouteKind))
		buf = append(buf, ',')
		buf = rng.AppendInt64(buf, tr.Delivered)
		buf = append(buf, ',')
		buf = rng.AppendInt64(buf, tr.PipeLoss)
		buf = append(buf, ',')
		buf = rng.AppendInt64(buf, tr.Completed)
		buf = append(buf, ',')
		buf = rng.AppendInt64(buf, tr.SlotsUsed)
		buf = append(buf, '\n')
		_, _ = bw.Write(buf)
	}
	return bw.Flush()
}

// WriteStages writes the 165-stage manifest file and returns the logical entry count.
func WriteStages(dir string, list []stages.StageArtifact) error {
	if err := os.MkdirAll(dir, 0o755); err != nil {
		return err
	}
	p := filepath.Join(dir, "stages_manifest.csv")
	f, err := os.Create(p)
	if err != nil {
		return err
	}
	defer f.Close()
	bw := bufio.NewWriter(f)
	_, _ = bw.WriteString("stage_id,group,title,artifact,status\n")
	for _, s := range list {
		_, _ = fmt.Fprintf(bw, "%s,%s,%s,%s,%s\n", s.ID, s.Group, s.Title, s.Artifact, s.Status)
	}
	return bw.Flush()
}

// WriteManifest writes real logical manifest entries (scenarios + SVGs + stages + samples + traces) to manifest_summary.json.
func WriteManifest(dir string, numScenarios, numSVGs, numStages, numTraces, numSamples int) (int, error) {
	total := numScenarios + numSVGs + numStages + numTraces + numSamples
	doc := fmt.Sprintf("{\n  \"scenarios\": %d,\n  \"svgs\": %d,\n  \"stages\": %d,\n  \"traces\": %d,\n  \"samples\": %d,\n  \"logical_manifest_entries\": %d\n}\n",
		numScenarios, numSVGs, numStages, numTraces, numSamples, total)
	if err := os.WriteFile(filepath.Join(dir, "manifest_summary.json"), []byte(doc), 0o644); err != nil {
		return 0, err
	}
	return total, nil
}
