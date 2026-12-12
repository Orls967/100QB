package ioout

import (
	"bufio"
	"compress/gzip"
	"encoding/json"
	"koinonia/internal/eval"
	"koinonia/internal/grid"
	"koinonia/internal/rng"
	"os"
	"path/filepath"
	"strconv"
	"time"
)

// WriteCellsCSVGZ writes the 858-row cell summary archive with mtime=0.
func WriteCellsCSVGZ(path string, cells []grid.CellResult) (int64, error) {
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

	header := "cell_id,mu,p0,q,truth_v,ask_0,bid_0,spread_0,ask_300,bid_300,spread_300,post_mean_300,spread_ratio,t_learn,informed_gain_rate,uninformed_loss_rate\n"
	if _, err := gw.Write([]byte(header)); err != nil {
		return 0, err
	}

	buf := make([]byte, 0, 256)
	for i := range cells {
		c := &cells[i]
		buf = buf[:0]
		buf = append(buf, c.CellID...)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Mu)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.P0)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Q)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(c.TruthV), 10)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Traj.Ask0)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Traj.Bid0)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Traj.Spread0)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Traj.Ask300)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Traj.Bid300)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Traj.Spread300)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Traj.PostMean300)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Traj.SpreadRatio)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(c.Traj.TLearn), 10)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.InformedGainRate)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.UninformedLossRate)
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

// WritePathsCSVGZ writes the 858 * 10 = 8,580 sampled exact trajectory rows with mtime=0.
func WritePathsCSVGZ(path string, cells []grid.CellResult) (int64, error) {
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

	header := "cell_id,t,mu,p0,q,truth_v,ask_t,bid_t,spread_t,post_mean_t\n"
	if _, err := gw.Write([]byte(header)); err != nil {
		return 0, err
	}

	buf := make([]byte, 0, 256)
	for i := range cells {
		c := &cells[i]
		for k := 0; k < 10; k++ {
			s := &c.Traj.Snapshots[k]
			buf = buf[:0]
			buf = append(buf, c.CellID...)
			buf = append(buf, ',')
			buf = strconv.AppendInt(buf, int64(s.T), 10)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, c.Mu)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, c.P0)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, c.Q)
			buf = append(buf, ',')
			buf = strconv.AppendInt(buf, int64(c.TruthV), 10)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, s.Ask)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, s.Bid)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, s.Spread)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, s.PostMean)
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
