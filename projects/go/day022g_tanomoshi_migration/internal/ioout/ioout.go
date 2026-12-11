package ioout

import (
	"bufio"
	"compress/gzip"
	"encoding/json"
	"fmt"
	"os"
	"path/filepath"
	"tanomoshi/internal/eval"
	"tanomoshi/internal/grid"
	"tanomoshi/internal/lattice"
	"tanomoshi/internal/metrics"
	"time"
)

// WriteResultsJSON writes results.json deterministically.
func WriteResultsJSON(outDir string, rep eval.ResultsReport) error {
	if err := os.MkdirAll(outDir, 0o755); err != nil {
		return err
	}
	b, err := json.MarshalIndent(rep, "", "  ")
	if err != nil {
		return err
	}
	b = append(b, '\n')
	return os.WriteFile(filepath.Join(outDir, "results.json"), b, 0o644)
}

// WriteGridCSVGZ writes grid.csv.gz with deterministic gzip header (mtime=0).
func WriteGridCSVGZ(outDir string, cells []grid.CellResult) error {
	f, err := os.Create(filepath.Join(outDir, "grid.csv.gz"))
	if err != nil {
		return err
	}
	defer f.Close()

	gw := gzip.NewWriter(f)
	gw.Header.ModTime = time.Unix(0, 0).UTC()
	gw.Header.OS = 255
	bw := bufio.NewWriter(gw)

	_, _ = bw.WriteString("cell_id,group_id,family,K,h,dscale,N,fail_rate,fail_det_nonpos_rate,fail_log_nonreal_rate,fail_offdiag_neg_rate,margin_median,margin_p10,repair_err_median,repair_err_p90,zero_default_entry_frac,round_embeddable,population_logerr,population_margin\n")
	for _, r := range cells {
		line := fmt.Sprintf("%s,%s,%s,%d,%s,%s,%d,%s,%s,%s,%s,%s,%s,%s,%s,%s,%t,%s,%s\n",
			r.CellID, r.GroupID, r.Family, r.K,
			metrics.FormatFloatDet(r.H),
			metrics.FormatFloatDet(r.DScale),
			r.N,
			metrics.FormatFloatDet(r.FailRate),
			metrics.FormatFloatDet(r.FailDetNonPosRate),
			metrics.FormatFloatDet(r.FailLogNonRealRate),
			metrics.FormatFloatDet(r.FailOffDiagNegRate),
			metrics.FormatFloatDet(r.MarginMedian),
			metrics.FormatFloatDet(r.MarginP10),
			metrics.FormatFloatDet(r.RepairErrMedian),
			metrics.FormatFloatDet(r.RepairErrP90),
			metrics.FormatFloatDet(r.ZeroDefaultEntryFrac),
			r.RoundEmbeddable,
			metrics.FormatFloatDet(r.PopulationLogErr),
			metrics.FormatFloatDet(r.PopulationMargin),
		)
		_, _ = bw.WriteString(line)
	}
	if err := bw.Flush(); err != nil {
		return err
	}
	return gw.Close()
}

// WriteLatticeCSVGZ writes lattice.csv.gz with deterministic gzip header (mtime=0).
func WriteLatticeCSVGZ(outDir string, lat lattice.Summary) error {
	f, err := os.Create(filepath.Join(outDir, "lattice.csv.gz"))
	if err != nil {
		return err
	}
	defer f.Close()

	gw := gzip.NewWriter(f)
	gw.Header.ModTime = time.Unix(0, 0).UTC()
	gw.Header.OS = 255
	bw := bufio.NewWriter(gw)

	_, _ = bw.WriteString("a0,a1,b0,b1,det,eigen_kind,embeddable_principal,embeddable_any\n")
	for _, r := range lat.Rows {
		line := fmt.Sprintf("%s,%s,%s,%s,%s,%s,%t,%t\n",
			metrics.FormatFloatDet(r.A0),
			metrics.FormatFloatDet(r.A1),
			metrics.FormatFloatDet(r.B0),
			metrics.FormatFloatDet(r.B1),
			metrics.FormatFloatDet(r.Det),
			r.Kind,
			r.EmbeddablePrincipal,
			r.EmbeddableAny,
		)
		_, _ = bw.WriteString(line)
	}
	if err := bw.Flush(); err != nil {
		return err
	}
	return gw.Close()
}
