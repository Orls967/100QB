package ioout

import (
	"bufio"
	"compress/gzip"
	"encoding/json"
	"forum/internal/eval"
	"forum/internal/grid"
	"forum/internal/rng"
	"os"
	"path/filepath"
	"strconv"
	"time"
)

// WriteResultsJSON writes results.json deterministically from the Go program (QNT-12).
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

// WriteGridCSVGZ writes grid.csv.gz with mtime=0 and custom deterministic formatting.
func WriteGridCSVGZ(outDir string, results []grid.CellResult) (int64, error) {
	if err := os.MkdirAll(outDir, 0o755); err != nil {
		return 0, err
	}
	p := filepath.Join(outDir, "grid.csv.gz")
	f, err := os.Create(p)
	if err != nil {
		return 0, err
	}
	gw := gzip.NewWriter(f)
	gw.Header.ModTime = time.Unix(0, 0).UTC()
	gw.Header.OS = 255
	bw := bufio.NewWriterSize(gw, 1<<18)

	_, _ = bw.WriteString("cell_id,n,b,prior,alpha,T,paths,loss_mean,loss_se,loss_max_worst,bound_worst,tightness_max,kl_mean_theory,kl_mean_emp,bound_violations,path_indep_err,scale_err,gibbs_gap_min\n")
	buf := make([]byte, 0, 320)
	for i := range results {
		r := &results[i]
		buf = buf[:0]
		buf = append(buf, r.CellID...)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(r.N), 10)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.B)
		buf = append(buf, ',')
		buf = append(buf, r.Prior...)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.Alpha)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(r.T), 10)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(r.Paths), 10)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.LossMean)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.LossSE)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.LossMaxWorst)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.BoundWorst)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.TightnessMax)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.KLMeanTheory)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.KLMeanEmp)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(r.BoundViolations), 10)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.PathIndepErr)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.ScaleErr)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.GibbsGapMin)
		buf = append(buf, '\n')
		_, _ = bw.Write(buf)
	}
	if err := bw.Flush(); err != nil {
		_ = gw.Close()
		_ = f.Close()
		return 0, err
	}
	if err := gw.Close(); err != nil {
		_ = f.Close()
		return 0, err
	}
	if err := f.Close(); err != nil {
		return 0, err
	}
	st, err := os.Stat(p)
	if err != nil {
		return 0, err
	}
	return st.Size(), nil
}
