package ioout

import (
	"bufio"
	"compress/gzip"
	"encoding/json"
	"hyangyak/internal/eval"
	"hyangyak/internal/grid"
	"hyangyak/internal/rng"
	"os"
	"path/filepath"
	"strconv"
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

func WriteDiagnosticsJSON(outDir string, diag eval.DiagnosticsReport) error {
	if err := os.MkdirAll(outDir, 0o755); err != nil {
		return err
	}
	b, err := json.MarshalIndent(diag, "", "  ")
	if err != nil {
		return err
	}
	b = append(b, '\n')
	return os.WriteFile(filepath.Join(outDir, "diagnostics.json"), b, 0o644)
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
	buf := make([]byte, 0, 512)
	for _, r := range results {
		lStr := rng.FormatFloatDet(r.Spec.L)
		svStr := rng.FormatFloatDet(r.Spec.SigV)
		tStr := rng.FormatFloatDet(r.Spec.T)
		rStr := rng.FormatFloatDet(r.Spec.R)
		coStr := rng.FormatFloatDet(r.ContractionRateObs)
		ctStr := rng.FormatFloatDet(r.ContractionRateTheory)
		ddStr := rng.FormatFloatDet(r.DDTrue)
		pdStr := rng.FormatFloatDet(r.PDTrue)
		for _, nr := range r.NuRows {
			buf = buf[:0]
			buf = append(buf, r.Spec.ID...)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.Nu)...)
			buf = append(buf, ',')
			buf = append(buf, lStr...)
			buf = append(buf, ',')
			buf = append(buf, svStr...)
			buf = append(buf, ',')
			buf = append(buf, tStr...)
			buf = append(buf, ',')
			buf = append(buf, rStr...)
			buf = append(buf, ',')
			buf = strconv.AppendInt(buf, int64(r.IterExact), 10)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.IterMedian)...)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.IterP90)...)
			buf = append(buf, ',')
			buf = strconv.AppendInt(buf, int64(nr.IterMax), 10)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.FailFrac)...)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.DDErrMean)...)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.DDErrSD)...)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.DDErrRMSE)...)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.SigVErrSD)...)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.VErrSD)...)
			buf = append(buf, ',')
			buf = append(buf, rng.FormatFloatDet(nr.PDErrSD)...)
			buf = append(buf, ',')
			buf = append(buf, coStr...)
			buf = append(buf, ',')
			buf = append(buf, ctStr...)
			buf = append(buf, ',')
			buf = append(buf, ddStr...)
			buf = append(buf, ',')
			buf = append(buf, pdStr...)
			buf = append(buf, '\n')
			_, _ = bw.Write(buf)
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
