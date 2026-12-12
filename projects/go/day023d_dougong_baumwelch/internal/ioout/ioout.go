package ioout

import (
	"bytes"
	"compress/gzip"
	"dougong/internal/grid"
	"encoding/json"
	"os"
	"path/filepath"
	"sort"
	"strconv"
	"strings"
	"time"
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

// WriteCellsGZ writes cells.csv.gz (39 rows) deterministically with mtime=0.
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
	sb.WriteString("cell_id,cell_idx,is_iid,rho,sep,T,mean_ll_true,mean_ll_best,mean_iters_best,mean_frac_best,mean_err_A,mean_viterbi_logprob,mean_bic_K1,mean_bic_K2,prop_bic_K2,total_mono_viol\n")
	for _, c := range sorted {
		iidStr := "false"
		if c.IsIID {
			iidStr = "true"
		}
		sb.WriteString(c.CellID)
		sb.WriteByte(',')
		sb.WriteString(strconv.Itoa(c.CellIdx))
		sb.WriteByte(',')
		sb.WriteString(iidStr)
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.Rho))
		sb.WriteByte(',')
		sb.WriteString(c.Sep)
		sb.WriteByte(',')
		sb.WriteString(strconv.Itoa(c.T))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.MeanLLTrue))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.MeanLLBest))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.MeanItersBest))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.MeanFracBest))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.MeanErrA))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.MeanViterbiLogProb))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.MeanBICK1))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.MeanBICK2))
		sb.WriteByte(',')
		sb.WriteString(grid.FormatFloatDet(c.PropBICK2))
		sb.WriteByte(',')
		sb.WriteString(strconv.Itoa(c.TotalMonoViol))
		sb.WriteByte('\n')
	}
	return writeGzipDeterministic(filepath.Join(outDir, "cells.csv.gz"), []byte(sb.String()))
}

// WriteDatasetsGZ writes datasets.csv.gz (936 rows) deterministically with mtime=0.
func WriteDatasetsGZ(outDir string, cells []grid.CellResult) (int64, error) {
	sorted := make([]grid.CellResult, len(cells))
	copy(sorted, cells)
	sort.Slice(sorted, func(i, j int) bool {
		return sorted[i].CellID < sorted[j].CellID
	})

	var sb strings.Builder
	sb.WriteString("cell_id,dataset_idx,is_iid,rho,sep,T,ll_true,ll_best,iters_best,frac_best,err_A,viterbi_logprob,bic_K1,bic_K2,bic_choice\n")
	for _, c := range sorted {
		iidStr := "false"
		if c.IsIID {
			iidStr = "true"
		}
		for _, d := range c.Datasets {
			sb.WriteString(d.CellID)
			sb.WriteByte(',')
			sb.WriteString(strconv.Itoa(d.DatasetIdx))
			sb.WriteByte(',')
			sb.WriteString(iidStr)
			sb.WriteByte(',')
			sb.WriteString(grid.FormatFloatDet(d.Rho))
			sb.WriteByte(',')
			sb.WriteString(d.Sep)
			sb.WriteByte(',')
			sb.WriteString(strconv.Itoa(d.T))
			sb.WriteByte(',')
			sb.WriteString(grid.FormatFloatDet(d.LLTrue))
			sb.WriteByte(',')
			sb.WriteString(grid.FormatFloatDet(d.LLBest))
			sb.WriteByte(',')
			sb.WriteString(strconv.Itoa(d.ItersBest))
			sb.WriteByte(',')
			sb.WriteString(grid.FormatFloatDet(d.FracBest))
			sb.WriteByte(',')
			sb.WriteString(grid.FormatFloatDet(d.ErrA))
			sb.WriteByte(',')
			sb.WriteString(grid.FormatFloatDet(d.ViterbiLogProb))
			sb.WriteByte(',')
			sb.WriteString(grid.FormatFloatDet(d.BICK1))
			sb.WriteByte(',')
			sb.WriteString(grid.FormatFloatDet(d.BICK2))
			sb.WriteByte(',')
			sb.WriteString(strconv.Itoa(d.BICChoice))
			sb.WriteByte('\n')
		}
	}
	return writeGzipDeterministic(filepath.Join(outDir, "datasets.csv.gz"), []byte(sb.String()))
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
