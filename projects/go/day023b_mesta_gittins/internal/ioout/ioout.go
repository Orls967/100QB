package ioout

import (
	"bufio"
	"compress/gzip"
	"encoding/json"
	"mesta/internal/eval"
	"mesta/internal/grid"
	"mesta/internal/rng"
	"os"
	"path/filepath"
	"strconv"
	"time"
)

// WriteIndexCSVGZ writes the 16,872-row Gittins index archive with mtime=0.
func WriteIndexCSVGZ(path string, cells []grid.IndexCellResult) (int64, error) {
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

	header := "cell_id,beta,prior,a,b,s,f,nu,post_mean,bonus,iters,depth,tail_bound\n"
	if _, err := gw.Write([]byte(header)); err != nil {
		return 0, err
	}

	buf := make([]byte, 0, 256)
	for i := range cells {
		c := &cells[i]
		buf = buf[:0]
		buf = append(buf, c.CellID...)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Beta)
		buf = append(buf, ',')
		buf = append(buf, c.PriorCode...)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.PriorA)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.PriorB)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(c.S), 10)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(c.F), 10)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Nu)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.PostMean)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Bonus)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(c.Iters), 10)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(c.Depth), 10)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.TailBound)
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

// WritePolicyCSVGZ writes the 432-row two-arm policy evaluation archive with mtime=0.
func WritePolicyCSVGZ(path string, cells []grid.PolicyCellResult) (int64, error) {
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

	header := "cell_id,beta,prior_1,prior_2,horizon,v_opt,v_gittins,v_greedy,gap_gi,gap_gr,first_pull_gi,first_pull_gr,n_states\n"
	if _, err := gw.Write([]byte(header)); err != nil {
		return 0, err
	}

	buf := make([]byte, 0, 256)
	for i := range cells {
		c := &cells[i]
		buf = buf[:0]
		buf = append(buf, c.CellID...)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Beta)
		buf = append(buf, ',')
		buf = append(buf, c.Prior1Code...)
		buf = append(buf, ',')
		buf = append(buf, c.Prior2Code...)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(c.Horizon), 10)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.VOpt)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.VGittins)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.VGreedy)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.GapGi)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.GapGr)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(c.FirstPullGi), 10)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(c.FirstPullGr), 10)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(c.NStates), 10)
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
