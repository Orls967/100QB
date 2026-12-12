package ioout

import (
	"bytes"
	"compress/gzip"
	"day024b_jeong_fdr/internal/eval"
	"day024b_jeong_fdr/internal/grid"
	"day024b_jeong_fdr/internal/rng"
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

// ResultsDoc matches the QNT-17 schema for outputs/day024b/results.json.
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
	buf.WriteString("cell_id,m,pi0,mu,dep,q,reps,fdr_bh,fdr_by,fdr_holm,fdr_bonf,fwer_bh,fwer_holm,power_bh,power_by,power_holm,power_bonf,fdr_se,target,pi0_storey_mean,viol_bh_superset,viol_by_subset\n")
	for _, r := range results {
		line := fmt.Sprintf("%s,%d,%s,%s,%s,%s,%d,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%d,%d\n",
			r.Spec.ID, r.Spec.M,
			rng.FormatFloat(r.Spec.Pi0), rng.FormatFloat(r.Spec.Mu),
			string(r.Spec.Dep), rng.FormatFloat(r.Spec.Q),
			r.Replications,
			rng.FormatFloat(r.FDRBH), rng.FormatFloat(r.FDRBY),
			rng.FormatFloat(r.FDRHolm), rng.FormatFloat(r.FDRBonf),
			rng.FormatFloat(r.FWERBH), rng.FormatFloat(r.FWERHolm),
			rng.FormatFloat(r.PowerBH), rng.FormatFloat(r.PowerBY),
			rng.FormatFloat(r.PowerHolm), rng.FormatFloat(r.PowerBonf),
			rng.FormatFloat(r.FDRSE), rng.FormatFloat(r.Target),
			rng.FormatFloat(r.Pi0StoreyMean),
			r.ViolBHSuperset, r.ViolBYSubset,
		)
		buf.WriteString(line)
	}
	return writeGzipDeterministic(path, buf.Bytes())
}

// WriteReplSampleGZ writes repl_sample.csv.gz (288 * 20 rows) deterministically with mtime=0.
func WriteReplSampleGZ(path string, results []grid.CellResult) error {
	var buf bytes.Buffer
	buf.WriteString("cell_id,rep,R,V,FDP\n")
	for _, r := range results {
		for _, s := range r.Samples {
			line := fmt.Sprintf("%s,%d,%d,%d,%s\n",
				s.CellID, s.Rep, s.R, s.V, rng.FormatFloat(s.FDP),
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
