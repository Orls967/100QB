package ioout

import (
	"bytes"
	"compress/gzip"
	"day024a_kaizen_hazard/internal/eval"
	"day024a_kaizen_hazard/internal/grid"
	"day024a_kaizen_hazard/internal/rng"
	"encoding/json"
	"fmt"
	"os"
	"path/filepath"
	"time"
)

// RuntimeInfo records execution metadata.
type RuntimeInfo struct {
	ElapsedSec float64 `json:"elapsed_sec"`
	PeakRSSMB  float64 `json:"peak_rss_mb"`
	GoVersion  string  `json:"go_version"`
	Arch       string  `json:"arch"`
	Workers    int     `json:"workers"`
}

// ResultsDoc matches the QNT-17 schema for outputs/day024a/results.json.
type ResultsDoc struct {
	Project                string                  `json:"project"`
	Seed                   uint64                  `json:"seed"`
	Workers                int                     `json:"workers"`
	TestsCount             int                     `json:"tests_count"`
	RunCompletedWithoutErr bool                    `json:"run_completed_without_errors"`
	SpecSHA256             string                  `json:"spec_sha256"`
	GridChecksumFNV1A      string                  `json:"grid_checksum_fnv1a"`
	Anchors                []eval.AnchorResult     `json:"anchors"`
	Hypotheses             []eval.HypothesisResult `json:"hypotheses"`
	CriteriaSummary        eval.CriteriaSummary    `json:"criteria_summary"`
	Criteria               []eval.CriterionResult  `json:"criteria"`
	Runtime                RuntimeInfo             `json:"runtime"`
	VacuousFlags           []eval.VacuousFlag      `json:"vacuous_flags"`
	LogicLinesTotal        int                     `json:"logic_lines_total"`
	LogicLinesCatalog      int                     `json:"logic_lines_catalog"`
	LogicLinesNonCatalog   int                     `json:"logic_lines_non_catalog"`
	TheoryItemsTotal       int                     `json:"theory_items_total"`
	TheoryItemsUnique      int                     `json:"theory_items_unique"`
	DataSource             string                  `json:"data_source"`
}

// WriteCellsGZ writes cells.csv.gz deterministically with mtime=0.
func WriteCellsGZ(path string, results []grid.CellResult) error {
	var buf bytes.Buffer
	buf.WriteString("cell_id,n,c,k,t0,reps,km_mean,km_sd,se_mean,se_ratio,cover95,na_km_gap_mean,lambda_bias,k_hat_mean,weibull_fail_frac,omitted_ni1_total,viol_na_km,viol_km_monotone,viol_no_censor\n")
	for _, r := range results {
		line := fmt.Sprintf("%s,%d,%s,%s,%s,%d,%s,%s,%s,%s,%s,%s,%s,%s,%s,%d,%d,%d,%d\n",
			r.Spec.ID, r.Spec.N,
			rng.FormatFloat(r.Spec.C), rng.FormatFloat(r.Spec.K), rng.FormatFloat(r.Spec.T0),
			r.Replications,
			rng.FormatFloat(r.KMMean), rng.FormatFloat(r.KMSD),
			rng.FormatFloat(r.SEMean), rng.FormatFloat(r.SERatio),
			rng.FormatFloat(r.Cover95), rng.FormatFloat(r.NAKMGapMean),
			rng.FormatFloat(r.LambdaBias), rng.FormatFloat(r.KHatMean),
			rng.FormatFloat(r.WeibullFailFrac),
			r.OmittedNi1Total, r.ViolNAKM, r.ViolKMMonotone, r.ViolNoCensor,
		)
		buf.WriteString(line)
	}
	return writeGzipDeterministic(path, buf.Bytes())
}

// WriteCurvesGZ writes curves.csv.gz (180 * 8 rows) deterministically with mtime=0.
func WriteCurvesGZ(path string, results []grid.CellResult) error {
	var buf bytes.Buffer
	buf.WriteString("cell_id,n,c,k,t,km_mean\n")
	for _, r := range results {
		for ti, tVal := range grid.CurveTimes {
			line := fmt.Sprintf("%s,%d,%s,%s,%s,%s\n",
				r.Spec.ID, r.Spec.N,
				rng.FormatFloat(r.Spec.C), rng.FormatFloat(r.Spec.K),
				rng.FormatFloat(tVal), rng.FormatFloat(r.CurveMeans[ti]),
			)
			buf.WriteString(line)
		}
	}
	return writeGzipDeterministic(path, buf.Bytes())
}

func writeGzipDeterministic(path string, data []byte) error {
	if err := os.MkdirAll(filepath.Dir(path), 0o755); err != nil {
		return err
	}
	var gzBuf bytes.Buffer
	zw, err := gzip.NewWriterLevel(&gzBuf, gzip.BestCompression)
	if err != nil {
		return err
	}
	zw.Header.ModTime = time.Unix(0, 0).UTC()
	zw.Header.OS = 255
	if _, err := zw.Write(data); err != nil {
		return err
	}
	if err := zw.Close(); err != nil {
		return err
	}
	return os.WriteFile(path, gzBuf.Bytes(), 0o644)
}

// WriteResultsJSON writes results.json with 2-space indentation.
func WriteResultsJSON(path string, doc ResultsDoc) error {
	if doc.VacuousFlags == nil {
		doc.VacuousFlags = []eval.VacuousFlag{}
	}
	if err := os.MkdirAll(filepath.Dir(path), 0o755); err != nil {
		return err
	}
	b, err := json.MarshalIndent(doc, "", "  ")
	if err != nil {
		return err
	}
	b = append(b, '\n')
	return os.WriteFile(path, b, 0o644)
}
