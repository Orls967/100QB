package ioout

import (
	"bytes"
	"compress/gzip"
	"encoding/json"
	"os"
	"path/filepath"
	"sort"
	"strings"
	"time"
	"wuxing/internal/grid"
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

// WriteCellsGZ writes cells.csv.gz (408 base rows) deterministically with mtime=0.
func WriteCellsGZ(outDir string, cells []grid.CellResult) (int64, error) {
	if err := os.MkdirAll(outDir, 0755); err != nil {
		return 0, err
	}
	sorted := make([]grid.CellResult, len(cells))
	copy(sorted, cells)
	sort.Slice(sorted, func(i, j int) bool {
		return sorted[i].CellID < sorted[j].CellID
	})

	var sb strings.Builder
	sb.WriteString("cell_id,dist_key,family,theta,rho,mean_loss,excess,closed_form,closed_err,tilted_mean,kl_term,dual_gap,dual_random_max\n")
	for _, c := range sorted {
		if c.Kind != grid.KindBase {
			continue
		}
		sb.WriteString(c.CellID)
		sb.WriteByte(',')
		sb.WriteString(c.DistKey)
		sb.WriteByte(',')
		sb.WriteString(string(c.Family))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.Theta))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.Rho))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.MeanLoss))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.Excess))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.ClosedForm))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.ClosedErr))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.TiltedMean))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.KLTerm))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.DualGap))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.DualRandomMax))
		sb.WriteByte('\n')
	}
	return writeGzipDeterministic(filepath.Join(outDir, "cells.csv.gz"), []byte(sb.String()))
}

// WriteAdditiveGZ writes additive.csv.gz (336 additive rows) deterministically with mtime=0.
func WriteAdditiveGZ(outDir string, cells []grid.CellResult) (int64, error) {
	sorted := make([]grid.CellResult, len(cells))
	copy(sorted, cells)
	sort.Slice(sorted, func(i, j int) bool {
		return sorted[i].CellID < sorted[j].CellID
	})

	var sb strings.Builder
	sb.WriteString("cell_id,pair_key,theta,rho_sum,rho_1,rho_2,add_err\n")
	for _, c := range sorted {
		if c.Kind != grid.KindAdditive {
			continue
		}
		sb.WriteString(c.CellID)
		sb.WriteByte(',')
		sb.WriteString(c.PairKey)
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.Theta))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.Rho))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.Rho1))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.Rho2))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.AddErr))
		sb.WriteByte('\n')
	}
	return writeGzipDeterministic(filepath.Join(outDir, "additive.csv.gz"), []byte(sb.String()))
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
