package ioout

import (
	"bufio"
	"compress/gzip"
	"encoding/json"
	"fmt"
	"hyangyak/internal/eval"
	"hyangyak/internal/grid"
	"hyangyak/internal/rng"
	"os"
	"path/filepath"
	"time"
)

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

func WriteGridCSVGZ(outDir string, results []grid.SetResult) (int64, error) {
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
	bw := bufio.NewWriterSize(gw, 1<<20)

	_, _ = bw.WriteString("set_id,nu,L,sigV,T,r,iter_exact,iter_median,iter_p90,iter_max,fail_frac,dd_err_mean,dd_err_sd,dd_err_rmse,sigv_err_sd,v_err_sd,pd_err_sd,contraction_obs,contraction_theory,dd_true,pd_true\n")
	for _, r := range results {
		for _, nr := range r.NuRows {
			line := fmt.Sprintf("%s,%s,%s,%s,%s,%s,%d,%s,%s,%d,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n",
				r.Spec.ID,
				rng.FormatFloatDet(nr.Nu),
				rng.FormatFloatDet(r.Spec.L),
				rng.FormatFloatDet(r.Spec.SigV),
				rng.FormatFloatDet(r.Spec.T),
				rng.FormatFloatDet(r.Spec.R),
				r.IterExact,
				rng.FormatFloatDet(nr.IterMedian),
				rng.FormatFloatDet(nr.IterP90),
				nr.IterMax,
				rng.FormatFloatDet(nr.FailFrac),
				rng.FormatFloatDet(nr.DDErrMean),
				rng.FormatFloatDet(nr.DDErrSD),
				rng.FormatFloatDet(nr.DDErrRMSE),
				rng.FormatFloatDet(nr.SigVErrSD),
				rng.FormatFloatDet(nr.VErrSD),
				rng.FormatFloatDet(nr.PDErrSD),
				rng.FormatFloatDet(r.ContractionRateObs),
				rng.FormatFloatDet(r.ContractionRateTheory),
				rng.FormatFloatDet(r.DDTrue),
				rng.FormatFloatDet(r.PDTrue),
			)
			_, _ = bw.WriteString(line)
		}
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
