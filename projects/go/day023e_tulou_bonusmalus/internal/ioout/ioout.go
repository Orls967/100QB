package ioout

import (
	"bytes"
	"compress/gzip"
	"encoding/json"
	"os"
	"path/filepath"
	"sort"
	"strconv"
	"strings"
	"time"
	"tulou/internal/grid"
)

func writeGzipDeterministic(path string, payload []byte) (int64, error) {
	var buf bytes.Buffer
	gz, err := gzip.NewWriterLevel(&buf, gzip.BestCompression)
	if err != nil {
		return 0, err
	}
	gz.ModTime = time.Unix(0, 0).UTC()
	gz.Name = ""
	if _, err := gz.Write(payload); err != nil {
		return 0, err
	}
	if err := gz.Close(); err != nil {
		return 0, err
	}
	data := buf.Bytes()
	if err := os.WriteFile(path, data, 0644); err != nil {
		return 0, err
	}
	return int64(len(data)), nil
}

// WriteLambdaGZ writes lambda.csv.gz (480 rows) deterministically with mtime=0.
func WriteLambdaGZ(outDir string, cells []grid.CellResult) (int64, error) {
	if err := os.MkdirAll(outDir, 0755); err != nil {
		return 0, err
	}
	sorted := make([]grid.CellResult, len(cells))
	copy(sorted, cells)
	sort.Slice(sorted, func(i, j int) bool {
		return sorted[i].CellID < sorted[j].CellID
	})

	var sb strings.Builder
	sb.WriteString("cell_id,S,k,lambda_idx,lambda,mean_class,pi_top,eta,t_mix\n")
	for _, c := range sorted {
		if c.Kind != grid.KindLambda {
			continue
		}
		sb.WriteString(c.CellID)
		sb.WriteByte(',')
		sb.WriteString(strconv.Itoa(c.S))
		sb.WriteByte(',')
		sb.WriteString(strconv.Itoa(c.K))
		sb.WriteByte(',')
		sb.WriteString(strconv.Itoa(c.LambdaIdx))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.Lambda))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.MeanClass))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.PiTop))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.Eta))
		sb.WriteByte(',')
		sb.WriteString(strconv.Itoa(c.TMix))
		sb.WriteByte('\n')
	}
	return writeGzipDeterministic(filepath.Join(outDir, "lambda.csv.gz"), []byte(sb.String()))
}

// WritePortfolioGZ writes portfolio.csv.gz (90 cells in long format per class) deterministically with mtime=0.
func WritePortfolioGZ(outDir string, cells []grid.CellResult) (int64, error) {
	sorted := make([]grid.CellResult, len(cells))
	copy(sorted, cells)
	sort.Slice(sorted, func(i, j int) bool {
		return sorted[i].CellID < sorted[j].CellID
	})

	var sb strings.Builder
	sb.WriteString("cell_id,kind,a,m,S,k,class_c,p_c,r_c,r2_explained,balance_err\n")
	for _, c := range sorted {
		if c.Kind == grid.KindLambda {
			continue
		}
		for cls := 0; cls <= c.S; cls++ {
			sb.WriteString(c.CellID)
			sb.WriteByte(',')
			sb.WriteString(string(c.Kind))
			sb.WriteByte(',')
			sb.WriteString(grid.FormatFloatDet(c.A))
			sb.WriteByte(',')
			sb.WriteString(grid.FormatFloatDet(c.M))
			sb.WriteByte(',')
			sb.WriteString(strconv.Itoa(c.S))
			sb.WriteByte(',')
			sb.WriteString(strconv.Itoa(c.K))
			sb.WriteByte(',')
			sb.WriteString(strconv.Itoa(cls))
			sb.WriteByte(',')
			sb.WriteString(grid.FormatFloatDet(c.PC[cls]))
			sb.WriteByte(',')
			sb.WriteString(grid.FormatFloatDet(c.RC[cls]))
			sb.WriteByte(',')
			sb.WriteString(grid.FormatFloatDet(c.R2Explained))
			sb.WriteByte(',')
			sb.WriteString(grid.FormatFloatDet(c.BalanceErr))
			sb.WriteByte('\n')
		}
	}
	return writeGzipDeterministic(filepath.Join(outDir, "portfolio.csv.gz"), []byte(sb.String()))
}

// WriteResultsJSON serializes ResultsReport cleanly to results.json.
func WriteResultsJSON(outDir string, report any) error {
	if err := os.MkdirAll(outDir, 0755); err != nil {
		return err
	}
	b, err := json.MarshalIndent(report, "", "  ")
	if err != nil {
		return err
	}
	b = append(b, '\n')
	return os.WriteFile(filepath.Join(outDir, "results.json"), b, 0644)
}
