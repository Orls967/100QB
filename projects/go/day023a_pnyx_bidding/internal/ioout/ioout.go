package ioout

import (
	"bufio"
	"compress/gzip"
	"encoding/json"
	"os"
	"path/filepath"
	"pnyx/internal/eval"
	"pnyx/internal/grid"
	"pnyx/internal/rng"
	"strconv"
	"time"
)

// WriteGridCSVGZ writes the 896-row canonical cell summary archive with mtime=0 for bit-exact determinism.
func WriteGridCSVGZ(path string, cells []grid.CellResult) (int64, error) {
	if err := os.MkdirAll(filepath.Dir(path), 0o755); err != nil {
		return 0, err
	}
	f, err := os.Create(path)
	if err != nil {
		return 0, err
	}
	defer f.Close()

	bw := bufio.NewWriterSize(f, 65536)
	gw := gzip.NewWriter(bw)
	gw.Header.ModTime = time.Unix(0, 0).UTC()
	gw.Header.OS = 255

	header := "cell_id,n,alpha,lambda,V,B,kappa,rev_bne,err_final_mean,err_min_best,osc_mean,converged_count,rev_dynamics_mean,rev_rel_err_mean,mono_frac_mean,start_spread\n"
	if _, err := gw.Write([]byte(header)); err != nil {
		return 0, err
	}

	buf := make([]byte, 0, 256)
	for i := range cells {
		c := &cells[i]
		buf = buf[:0]
		buf = append(buf, c.CellID...)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(c.N), 10)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Alpha)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Lambda)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(c.V), 10)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(c.B), 10)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Kappa)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.RevBNE)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.ErrFinalMean)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.ErrMinBest)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.OscMean)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(c.ConvergedCount), 10)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.RevDynMean)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.RevRelErrMean)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.MonoFracMean)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.StartSpread)
		buf = append(buf, '\n')
		if _, err := gw.Write(buf); err != nil {
			return 0, err
		}
	}
	if err := gw.Close(); err != nil {
		return 0, err
	}
	if err := bw.Flush(); err != nil {
		return 0, err
	}
	info, err := f.Stat()
	if err != nil {
		return 0, err
	}
	return info.Size(), nil
}

// WriteRunsCSVGZ writes all 2,688 individual start-point runs (896 cells x 3 starts) with mtime=0.
func WriteRunsCSVGZ(path string, cells []grid.CellResult) (int64, error) {
	if err := os.MkdirAll(filepath.Dir(path), 0o755); err != nil {
		return 0, err
	}
	f, err := os.Create(path)
	if err != nil {
		return 0, err
	}
	defer f.Close()

	bw := bufio.NewWriterSize(f, 65536)
	gw := gzip.NewWriter(bw)
	gw.Header.ModTime = time.Unix(0, 0).UTC()
	gw.Header.OS = 255

	header := "cell_id,start,n,alpha,lambda,V,B,err_final,err_min,osc,converged,rev_dynamics,rev_bne,rev_rel_err,mono_frac,start_spread\n"
	if _, err := gw.Write([]byte(header)); err != nil {
		return 0, err
	}

	startLabels := [3]string{"S0", "S1", "S2"}
	buf := make([]byte, 0, 256)
	for i := range cells {
		c := &cells[i]
		for s := 0; s < 3; s++ {
			rm := &c.Runs[s]
			buf = buf[:0]
			buf = append(buf, c.CellID...)
			buf = append(buf, ',')
			buf = append(buf, startLabels[s]...)
			buf = append(buf, ',')
			buf = strconv.AppendInt(buf, int64(c.N), 10)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, c.Alpha)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, c.Lambda)
			buf = append(buf, ',')
			buf = strconv.AppendInt(buf, int64(c.V), 10)
			buf = append(buf, ',')
			buf = strconv.AppendInt(buf, int64(c.B), 10)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, rm.ErrFinal)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, rm.ErrMin)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, rm.Osc)
			buf = append(buf, ',')
			if rm.Converged {
				buf = append(buf, "true"...)
			} else {
				buf = append(buf, "false"...)
			}
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, rm.RevDynamics)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, rm.RevBNE)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, rm.RevRelErr)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, rm.MonoFrac)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, c.StartSpread)
			buf = append(buf, '\n')
			if _, err := gw.Write(buf); err != nil {
				return 0, err
			}
		}
	}
	if err := gw.Close(); err != nil {
		return 0, err
	}
	if err := bw.Flush(); err != nil {
		return 0, err
	}
	info, err := f.Stat()
	if err != nil {
		return 0, err
	}
	return info.Size(), nil
}

// WriteResultsJSON writes results.json deterministically (2-space indented).
func WriteResultsJSON(path string, report eval.ResultsReport) error {
	if err := os.MkdirAll(filepath.Dir(path), 0o755); err != nil {
		return err
	}
	data, err := json.MarshalIndent(report, "", "  ")
	if err != nil {
		return err
	}
	data = append(data, '\n')
	return os.WriteFile(path, data, 0o644)
}
