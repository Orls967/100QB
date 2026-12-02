package jsonout

import (
	"bufio"
	"encoding/json"
	"fmt"
	"os"
	"path/filepath"
)

type CriterionRecord struct {
	ID          string   `json:"id"`
	Description string   `json:"description"`
	Status      string   `json:"status"` // tercapai | sebagian | belum tercapai | hampa | belum diketahui
	Measured    string   `json:"measured"`
	Threshold   string   `json:"threshold"`
	SE          *float64 `json:"se,omitempty"`
	EffectSize  *float64 `json:"effect_size,omitempty"`
}

type CriteriaSummary struct {
	Total          int `json:"total"`
	Tercapai       int `json:"tercapai"`
	Sebagian       int `json:"sebagian"`
	BelumTercapai  int `json:"belum_tercapai"`
	Hampa          int `json:"hampa"`
	BelumDiketahui int `json:"belum_diketahui"`
}

func ComputeSummary(criteria []CriterionRecord) CriteriaSummary {
	s := CriteriaSummary{Total: len(criteria)}
	for _, c := range criteria {
		switch c.Status {
		case "tercapai":
			s.Tercapai++
		case "sebagian":
			s.Sebagian++
		case "belum tercapai":
			s.BelumTercapai++
		case "hampa":
			s.Hampa++
		default:
			s.BelumDiketahui++
		}
	}
	return s
}

type GridCSVRow struct {
	N          int
	Xi         float64
	HasJumps   bool
	Noise      string
	Estimator  string
	Param      int
	Mean       float64
	SEMean     float64
	Variance   float64
	Bias       float64
	RelBias    float64
	RMSE       float64
	Q05Err     float64
	Q50Err     float64
	Q95Err     float64
	CICoverage float64
}

func WriteGridCSV(path string, rows []GridCSVRow) error {
	f, err := os.Create(path)
	if err != nil {
		return err
	}
	defer f.Close()
	w := bufio.NewWriter(f)
	_, _ = w.WriteString("n,xi,jumps,noise,estimator,param,mean,se_mean,variance,bias,rel_bias,rmse,q05_err,q50_err,q95_err,ci_coverage\n")
	for _, r := range rows {
		fmt.Fprintf(w, "%d,%.2f,%t,%s,%s,%d,%.8e,%.8e,%.8e,%.8e,%.6f,%.8e,%.8e,%.8e,%.8e,%.6f\n",
			r.N, r.Xi, r.HasJumps, r.Noise, r.Estimator, r.Param, r.Mean, r.SEMean, r.Variance, r.Bias, r.RelBias, r.RMSE, r.Q05Err, r.Q50Err, r.Q95Err, r.CICoverage)
	}
	return w.Flush()
}

type RankCheckRecord struct {
	N           int     `json:"n"`
	Xi          float64 `json:"xi"`
	ExactWinner string  `json:"exact_winner"`
	MCWinner    string  `json:"mc_winner"`
	ExactOrder  string  `json:"exact_order"`
	MCOrder     string  `json:"mc_order"`
	RankMatch   bool    `json:"rank_match"`
}

type MisspecRecord struct {
	N           int     `json:"n"`
	Xi          float64 `json:"xi"`
	Noise       string  `json:"noise"`
	ExactWinner string  `json:"exact_winner"`
	MCWinner    string  `json:"mc_winner"`
	WinnerShift bool    `json:"winner_shift"`
	MaxRMSERel  float64 `json:"max_rmse_rel_miss"`
}

type ResultsDoc struct {
	Project                 string            `json:"project"`
	Seed                    uint64            `json:"seed"`
	Workers                 int               `json:"workers"`
	NSentinel               int               `json:"n_sentinel"`
	NGrid                   int               `json:"n_grid"`
	TestsCount              int               `json:"tests_count"`
	RunCompletedWithoutErrs bool              `json:"run_completed_without_errors"`
	SpecSHA256              string            `json:"spec_sha256"`
	GridChecksumFNV1a       string            `json:"grid_checksum_fnv1a"`
	SVGCount                int               `json:"svg_count"`
	Anchors                 map[string]any    `json:"anchors"`
	UniqueRankChecks        []RankCheckRecord `json:"unique_rank_checks"`
	MisspecChecks           []MisspecRecord   `json:"misspec_checks"`
	Hypotheses              map[string]any    `json:"hypotheses"`
	CriteriaSummary         CriteriaSummary   `json:"criteria_summary"`
	Criteria                []CriterionRecord `json:"criteria"`
}

func WriteResultsJSON(outDir string, doc *ResultsDoc) error {
	b, err := json.MarshalIndent(doc, "", "  ")
	if err != nil {
		return err
	}
	return os.WriteFile(filepath.Join(outDir, "results.json"), append(b, '\n'), 0644)
}
