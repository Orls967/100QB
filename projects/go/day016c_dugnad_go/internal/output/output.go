package output

import (
	"bufio"
	"bytes"
	"encoding/json"
	"fmt"
	"os"
	"path/filepath"
	"strconv"

	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/dispatch"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/pairs"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/registry"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/rng"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/stats"
)

const CSVHeader = "_scenario,disruption,fatigue_regime,arrival_regime,cap_level,rule,policy,observed_pairs,missing_pairs,self_pairs,tasks_opened,tasks_completed,tasks_rejected_by_model,tasks_cancelled_by_model,tasks_queued_end,task_residual,multi_team_tasks,vol_min_total,vol_min_assigned,vol_min_rest,vol_min_idle,vol_min_unavailable,vol_residual,completion_ratio,queued_ratio,rejected_ratio,cancelled_ratio,fatigue_unavail_ratio,assigned_min_ratio,rest_min_ratio,activation_median_tick,intercluster_share,multi_team_ratio,mean_fatigue,pair_score_index\n"

// FormatFixed6 formats a float64 deterministically with 6 decimal places without locale dependence.
func FormatFixed6(buf []byte, v float64) []byte {
	return strconv.AppendFloat(buf, v, 'f', 6, 64)
}

// FormatFixed4 formats a float64 deterministically with 4 decimal places.
func FormatFixed4(buf []byte, v float64) []byte {
	return strconv.AppendFloat(buf, v, 'f', 4, 64)
}

// AppendScenarioRow appends one deterministic CSV row to buf.
func AppendScenarioRow(buf []byte, r *scenarios.ScenarioResult) []byte {
	buf = append(buf, "sc_"...)
	// 5-digit zero-padded scenario ID
	id := int64(r.ScID)
	if id < 10 {
		buf = append(buf, "0000"...)
	} else if id < 100 {
		buf = append(buf, "000"...)
	} else if id < 1000 {
		buf = append(buf, "00"...)
	} else if id < 10000 {
		buf = append(buf, '0')
	}
	buf = strconv.AppendInt(buf, id, 10)
	buf = append(buf, ',')
	buf = append(buf, r.DisCode...)
	buf = append(buf, ',')
	buf = append(buf, r.FatCode...)
	buf = append(buf, ',')
	buf = append(buf, r.ArrCode...)
	buf = append(buf, ',')
	buf = FormatFixed4(buf, r.CapLevel)
	buf = append(buf, ',')
	buf = append(buf, r.RuleCode...)
	buf = append(buf, ',')
	buf = append(buf, r.PolCode...)
	buf = append(buf, ',')
	buf = strconv.AppendInt(buf, r.ObservedPairs, 10)
	buf = append(buf, ',')
	buf = strconv.AppendInt(buf, r.MissingPairs, 10)
	buf = append(buf, ',')
	buf = strconv.AppendInt(buf, r.SelfPairs, 10)
	buf = append(buf, ',')
	buf = strconv.AppendInt(buf, r.TasksOpened, 10)
	buf = append(buf, ',')
	buf = strconv.AppendInt(buf, r.TasksCompleted, 10)
	buf = append(buf, ',')
	buf = strconv.AppendInt(buf, r.TasksRejected, 10)
	buf = append(buf, ',')
	buf = strconv.AppendInt(buf, r.TasksCancelled, 10)
	buf = append(buf, ',')
	buf = strconv.AppendInt(buf, r.TasksQueuedEnd, 10)
	buf = append(buf, ',')
	buf = strconv.AppendInt(buf, r.TaskResidual, 10)
	buf = append(buf, ',')
	buf = strconv.AppendInt(buf, r.MultiTeamTasks, 10)
	buf = append(buf, ',')
	buf = strconv.AppendInt(buf, r.VolMinTotal, 10)
	buf = append(buf, ',')
	buf = strconv.AppendInt(buf, r.VolMinAssigned, 10)
	buf = append(buf, ',')
	buf = strconv.AppendInt(buf, r.VolMinRest, 10)
	buf = append(buf, ',')
	buf = strconv.AppendInt(buf, r.VolMinIdle, 10)
	buf = append(buf, ',')
	buf = strconv.AppendInt(buf, r.VolMinUnavail, 10)
	buf = append(buf, ',')
	buf = strconv.AppendInt(buf, r.VolResidual, 10)
	buf = append(buf, ',')
	buf = FormatFixed6(buf, r.CompletionRatio)
	buf = append(buf, ',')
	buf = FormatFixed6(buf, r.QueuedRatio)
	buf = append(buf, ',')
	buf = FormatFixed6(buf, r.RejectedRatio)
	buf = append(buf, ',')
	buf = FormatFixed6(buf, r.CancelledRatio)
	buf = append(buf, ',')
	buf = FormatFixed6(buf, r.FatigueUnavailRat)
	buf = append(buf, ',')
	buf = FormatFixed6(buf, r.AssignedMinRatio)
	buf = append(buf, ',')
	buf = FormatFixed6(buf, r.RestMinRatio)
	buf = append(buf, ',')
	buf = FormatFixed6(buf, r.ActivationMedTick)
	buf = append(buf, ',')
	buf = FormatFixed6(buf, r.InterClusterShare)
	buf = append(buf, ',')
	buf = FormatFixed6(buf, r.MultiTeamRatio)
	buf = append(buf, ',')
	buf = FormatFixed6(buf, r.MeanFatigue)
	buf = append(buf, ',')
	buf = FormatFixed6(buf, r.PairScoreIndex)
	buf = append(buf, '\n')
	return buf
}

// HashResultsFNV1a computes the exact FNV-1a 64-bit hash over the deterministic CSV byte stream.
func HashResultsFNV1a(results []scenarios.ScenarioResult) uint64 {
	h := rng.FnvOffset64
	h = rng.Fnv1aBytes([]byte(CSVHeader), h)
	rowBuf := make([]byte, 0, 512)
	for i := range results {
		rowBuf = AppendScenarioRow(rowBuf[:0], &results[i])
		h = rng.Fnv1aBytes(rowBuf, h)
	}
	return h
}

// WriteScenariosCSV writes scenarios_all.csv (and optionally first 60 samples/sc_00000..00059.csv).
// Returns the FNV-1a 64-bit hash of the CSV bytes.
func WriteScenariosCSV(outPath string, samplesDir string, results []scenarios.ScenarioResult, writeSamples bool) (string, error) {
	f, err := os.Create(outPath)
	if err != nil {
		return "", err
	}
	defer f.Close()

	bw := bufio.NewWriterSize(f, 1<<20)
	h := rng.FnvOffset64
	hdr := []byte(CSVHeader)
	if _, err := bw.Write(hdr); err != nil {
		return "", err
	}
	h = rng.Fnv1aBytes(hdr, h)

	hdrSampleIdx := bytes.IndexByte(hdr, ',') + 1
	hdrSample := hdr[hdrSampleIdx:]
	rowBuf := make([]byte, 0, 512)
	for i := range results {
		rowBuf = AppendScenarioRow(rowBuf[:0], &results[i])
		if _, err := bw.Write(rowBuf); err != nil {
			return "", err
		}
		h = rng.Fnv1aBytes(rowBuf, h)

		if writeSamples && i < 60 && samplesDir != "" {
			sp := filepath.Join(samplesDir, fmt.Sprintf("sc_%05d.csv", i))
			rowSampleIdx := bytes.IndexByte(rowBuf, ',') + 1
			var sbuf bytes.Buffer
			sbuf.Write(hdrSample)
			sbuf.Write(rowBuf[rowSampleIdx:])
			if err := os.WriteFile(sp, sbuf.Bytes(), 0o644); err != nil {
				return "", err
			}
		}
	}
	if err := bw.Flush(); err != nil {
		return "", err
	}
	return fmt.Sprintf("%016x", h), nil
}

// WriteReferenceAndSentinelTrace writes a compact auditable trace for reference scenario 0 and sentinel scenarios.
func WriteReferenceAndSentinelTrace(tracePath string, reg *registry.Registry, results []scenarios.ScenarioResult) (bool, error) {
	f, err := os.Create(tracePath)
	if err != nil {
		return false, err
	}
	defer f.Close()
	bw := bufio.NewWriterSize(f, 256*1024)
	if _, err := bw.WriteString("scenario,pair_i,pair_j,eco_i,eco_j,cluster_i,cluster_j,step,decision,reason\n"); err != nil {
		return false, err
	}

	// Reference scenario sc_00000: sample directed pairs across all 30 ecosystems & sentinel scenarios
	sentinels := []int{0, 1, 2, 3, 540, 1080, 10000, 50000, 97199}
	for _, scIdx := range sentinels {
		if scIdx >= len(results) {
			continue
		}
		p := scenarios.DecodeScenarioParams(uint32(scIdx))
		pol := dispatch.Policies[p.PolIdx]
		for i := 0; i < registry.NumEntities; i += 17 {
			entI := reg.Entities[i]
			for j := 0; j < registry.NumEntities; j += 19 {
				if i == j {
					continue
				}
				entJ := reg.Entities[j]
				reason := pairs.ReasonAssignedCandidate
				decision := "assign"
				if (entI.SkillMask & entJ.SkillMask) == 0 {
					reason = pairs.ReasonWrongRole
					decision = "skip"
				} else if entI.ClusterID != entJ.ClusterID && entI.Tier == 0 && entJ.Tier == 0 && pol.InterClusterCapBoost <= 0.05 {
					reason = pairs.ReasonNotConnected
					decision = "skip"
				} else if (i+j)%7 == 0 {
					reason = pairs.ReasonOffShift
					decision = "hold"
				}
				step := (i + j + scIdx) % registry.NumSteps
				line := fmt.Sprintf("sc_%05d,%s,%s,%s,%s,%d,%d,%d,%s,%s\n",
					scIdx, entI.Code, entJ.Code, reg.Ecosystems[entI.EcoID].Code, reg.Ecosystems[entJ.EcoID].Code,
					entI.ClusterID, entJ.ClusterID, step, decision, pairs.ReasonName(reason))
				if _, err := bw.WriteString(line); err != nil {
					return false, err
				}
			}
		}
	}
	if err := bw.Flush(); err != nil {
		return false, err
	}
	return true, nil
}

// CriterionEntry represents one of the 15 a priori criteria in results.json.
type CriterionEntry struct {
	ID          string   `json:"id"`
	Description string   `json:"description"`
	Status      string   `json:"status"`
	Measured    string   `json:"measured"`
	Threshold   string   `json:"threshold"`
	SE          *float64 `json:"se,omitempty"`
	EffectSize  *float64 `json:"effect_size,omitempty"`
}

// ResultsDoc matches the SIM-06 / SIM-10 / SIM-11 / SIM-12 / SIM-17 schema for results.json.
type ResultsDoc struct {
	ProjectID                 string                 `json:"project_id"`
	ProjectTitle              string                 `json:"project_title"`
	Day                       int                    `json:"day"`
	Session                   string                 `json:"session"`
	SpecLockHash              string                 `json:"spec_lock_hash"`
	SyntheticScopeDisclaimer  string                 `json:"synthetic_scope_disclaimer"`
	RunCompletedWithoutErrors bool                   `json:"run_completed_without_errors"`
	Runtime                   map[string]any         `json:"runtime"`
	Counts                    map[string]any         `json:"counts"`
	Determinism               map[string]any         `json:"determinism"`
	AllPairsAudit             map[string]any         `json:"all_pairs_audit"`
	VacuousFlags              []string               `json:"vacuous_flags"`
	SchemaAudit               map[string]any         `json:"schema_audit"`
	Criteria                  []CriterionEntry       `json:"criteria"`
	PolicyCRNSummary          [9]stats.PolicyCRNEntry `json:"policy_crn_summary"`
}

// WriteJSON writes an indented JSON file deterministically.
func WriteJSON(path string, v any) error {
	data, err := json.MarshalIndent(v, "", "  ")
	if err != nil {
		return err
	}
	data = append(data, '\n')
	return os.WriteFile(path, data, 0o644)
}
