package main

import (
	"encoding/json"
	"fmt"
	"math"
	"os"
	"path/filepath"
	"strings"
)

type FileEntry struct {
	Path   string `json:"path"`
	Kind   string `json:"kind"`
	Family string `json:"family"`
	Bytes  int    `json:"bytes"`
	Rows   int    `json:"rows"`
	Cols   int    `json:"cols"`
	FNV1a  string `json:"fnv1a"`
}

type SvgCatalogEntry struct {
	Filename string
	Family   string
	Title    string
	Subtitle string
	Bytes    int
}

type StageRecord struct {
	ID         string  `json:"id"`
	Name       string  `json:"name"`
	ElapsedSec float64 `json:"elapsed_sec"`
	Files      int     `json:"files"`
}

type CriterionRecord struct {
	Status    string `json:"status"`
	Measured  string `json:"measured"`
	Threshold string `json:"threshold"`
}

type VacuousFlag struct {
	Stage  string `json:"stage"`
	File   string `json:"file"`
	Reason string `json:"reason"`
}

type RunContext struct {
	Small           bool
	Workers         int
	GoLines         int
	GoVer           string
	Arch            string
	Cores           int
	Stages          []StageRecord
	Files           []FileEntry
	Criteria        map[string]CriterionRecord
	VacuousFlags    []VacuousFlag
	SvgCatalog      []SvgCatalogEntry
	MadeDirs        map[string]bool
	DetHash         uint64
	SelftestOK      bool
	TotalElapsedSec float64
	ExemptCols      map[string]bool
}

func NewRunContext(small bool, workers, goLines int, goVer, arch string, cores int) *RunContext {
	exempt := map[string]bool{
		"stage": true, "step": true, "steps": true, "scenario_id": true, "sentinel_id": true,
		"rep": true, "reps": true, "workers": true, "arch_id": true, "inc_id": true,
		"phase_id": true, "layout_id": true, "failure_id": true, "epoch_id": true,
		"rule_id": true, "site_id": true, "id": true, "name": true, "label": true,
		"family": true, "status": true, "reason": true, "file": true, "path": true,
		"kind": true, "bytes": true, "rows": true, "cols": true, "fnv1a": true,
		"pass": true, "violations": true, "raw_bytes": true, "comp_bytes": true,
		"exact_roundtrip": true, "planes": true, "sats_per_plane": true, "total_sats": true,
		"alt_km": true, "inc_deg": true, "factor_f": true, "theta_deg": true,
		"mask_deg": true, "n_steps": true, "n_sites": true, "n_scenarios": true,
		"scenario_count": true, "dt_sec": true, "total_svgs": true, "invalid_svgs": true,
		"gallery_links": true, "broken_links": true, "match_1p": true, "reconcile_err": true,
	}
	return &RunContext{
		Small:        small,
		Workers:      workers,
		GoLines:      goLines,
		GoVer:        goVer,
		Arch:         arch,
		Cores:        cores,
		Criteria:     make(map[string]CriterionRecord),
		VacuousFlags: []VacuousFlag{},
		MadeDirs:     make(map[string]bool),
		DetHash:      FNVOffset,
		ExemptCols:   exempt,
	}
}

func (c *RunContext) OutPath(rel string) string {
	if c.Small {
		trimmed := strings.TrimPrefix(rel, "out/")
		return filepath.Join("out_small", trimmed)
	}
	return rel
}

func (c *RunContext) FigPath(filename string) string {
	if c.Small {
		return filepath.Join("tmp", "small_figures", filename)
	}
	return filepath.Join("..", "..", "..", "outputs", "figures", filename)
}

func (c *RunContext) DayOutputPath(filename string) string {
	if c.Small {
		return filepath.Join("tmp", "small_day010e", filename)
	}
	return filepath.Join("..", "..", "..", "outputs", "day010e", filename)
}

func (c *RunContext) EnsureDir(p string) {
	dir := filepath.Dir(p)
	if dir != "" && dir != "." && !c.MadeDirs[dir] {
		if err := os.MkdirAll(dir, 0o755); err != nil {
			panic(err)
		}
		c.MadeDirs[dir] = true
	}
}

func (c *RunContext) CombinedCSVHashHex() string {
	return fmt.Sprintf("%016x", c.DetHash)
}

func (c *RunContext) RecordStage(id, name string, elapsed float64, files int) {
	c.Stages = append(c.Stages, StageRecord{
		ID:         id,
		Name:       name,
		ElapsedSec: math.Round(elapsed*10000.0) / 10000.0,
		Files:      files,
	})
}

func (c *RunContext) AddCriterion(id, status, measured, threshold string) {
	c.Criteria[id] = CriterionRecord{Status: status, Measured: measured, Threshold: threshold}
}

func (c *RunContext) AddFlag(stage, file, reason string) {
	c.VacuousFlags = append(c.VacuousFlags, VacuousFlag{Stage: stage, File: file, Reason: reason})
}

func fmtAny(v any) string {
	switch x := v.(type) {
	case string:
		return x
	case int:
		return fmt.Sprintf("%d", x)
	case int64:
		return fmt.Sprintf("%d", x)
	case float64:
		if math.IsNaN(x) || math.IsInf(x, 0) {
			return fmt.Sprintf("%v", x)
		}
		if x != 0.0 && (math.Abs(x) < 1e-4 || math.Abs(x) >= 1e7) {
			return fmt.Sprintf("%.6e", x)
		}
		return fmt.Sprintf("%.6f", x)
	default:
		return fmt.Sprintf("%v", x)
	}
}

func (c *RunContext) WriteCSV(stageID, relPath string, headers []string, rows [][]any, deterministic, skipVacuous bool, family string) {
	disk := c.OutPath(relPath)
	c.EnsureDir(disk)

	var sb strings.Builder
	sb.Grow(len(rows)*len(headers)*12 + 128)
	sb.WriteString(strings.Join(headers, ","))
	sb.WriteByte('\n')
	for _, r := range rows {
		for i, cell := range r {
			if i > 0 {
				sb.WriteByte(',')
			}
			s := fmtAny(cell)
			if strings.ContainsAny(s, ",\"\n") {
				sb.WriteByte('"')
				sb.WriteString(strings.ReplaceAll(s, "\"", "\"\""))
				sb.WriteByte('"')
			} else {
				sb.WriteString(s)
			}
		}
		sb.WriteByte('\n')
	}

	content := sb.String()
	if err := os.WriteFile(disk, []byte(content), 0o644); err != nil {
		panic(err)
	}
	h := FNV1aBytes([]byte(content), FNVOffset)
	hex := fmt.Sprintf("%016x", h)

	if !skipVacuous {
		c.AuditCSV(stageID, relPath, headers, rows)
	}

	c.Files = append(c.Files, FileEntry{
		Path:   relPath,
		Kind:   "csv",
		Family: family,
		Bytes:  len(content),
		Rows:   len(rows),
		Cols:   len(headers),
		FNV1a:  hex,
	})

	if deterministic {
		c.DetHash = FNV1aBytes([]byte(relPath), c.DetHash)
		c.DetHash = FNV1aBytes([]byte(hex), c.DetHash)
	}
}

func (c *RunContext) AuditCSV(stageID, path string, headers []string, rows [][]any) {
	if len(rows) == 0 {
		c.AddFlag(stageID, path, "zero_data_rows")
		return
	}
	for ci, col := range headers {
		vals := make([]float64, 0, len(rows))
		nonfinite := false
		for _, r := range rows {
			switch v := r[ci].(type) {
			case int:
				vals = append(vals, float64(v))
			case int64:
				vals = append(vals, float64(v))
			case float64:
				if math.IsNaN(v) || math.IsInf(v, 0) {
					nonfinite = true
				} else {
					vals = append(vals, v)
				}
			}
		}
		if nonfinite {
			c.AddFlag(stageID, path, fmt.Sprintf("nonfinite_in_%s", col))
		}
		if len(rows) >= 3 && !c.ExemptCols[col] && len(vals) == len(rows) {
			first := vals[0]
			allSame := true
			for _, v := range vals {
				if math.Abs(v-first) > 1e-12 {
					allSame = false
					break
				}
			}
			if allSame {
				c.AddFlag(stageID, path, fmt.Sprintf("constant_measured_col_%s=%.6g", col, first))
			}
		}
	}
}

func (c *RunContext) RegisterSVG(stageID, filename, family, title, subtitle, content string) {
	disk := c.FigPath(filename)
	c.EnsureDir(disk)
	if err := os.WriteFile(disk, []byte(content), 0o644); err != nil {
		panic(err)
	}
	bytes := len(content)
	if bytes > 30720 {
		c.AddFlag(stageID, filename, fmt.Sprintf("svg_oversize_%d", bytes))
	}
	if err := ValidateSVGXML(content); err != nil {
		c.AddFlag(stageID, filename, fmt.Sprintf("invalid_xml_%v", err))
	}
	h := FNV1aBytes([]byte(content), FNVOffset)
	rel := disk
	if !c.Small {
		rel = "outputs/figures/" + filename
	}
	c.Files = append(c.Files, FileEntry{
		Path:   rel,
		Kind:   "svg",
		Family: family,
		Bytes:  bytes,
		FNV1a:  fmt.Sprintf("%016x", h),
	})
	c.SvgCatalog = append(c.SvgCatalog, SvgCatalogEntry{
		Filename: filename, Family: family, Title: title, Subtitle: subtitle, Bytes: bytes,
	})
}

func (c *RunContext) WriteGalleryHTML() (int, int) {
	path := c.DayOutputPath("atlas_index.html")
	c.EnsureDir(path)

	var cards strings.Builder
	for _, item := range c.SvgCatalog {
		rel := "../figures/" + item.Filename
		if c.Small {
			rel = "../small_figures/" + item.Filename
		}
		cards.WriteString(fmt.Sprintf(
			"<div class=\"card\"><a href=\"%s\"><img src=\"%s\" alt=\"%s\" loading=\"lazy\"/></a><div class=\"meta\"><span class=\"badge\">%s</span><strong>%s</strong><div class=\"sub\">%s (%d B)</div></div></div>\n",
			rel, rel, EscapeXML(item.Title), EscapeXML(item.Family), EscapeXML(item.Title), EscapeXML(item.Subtitle), item.Bytes,
		))
	}

	html := fmt.Sprintf(
		"<!DOCTYPE html>\n<html lang=\"en\"><head><meta charset=\"utf-8\"/><title>Kepulauan Sagara — LeoCoverageAtlas Gallery (day010e)</title><style>body{font-family:system-ui,-apple-system,sans-serif;margin:20px;background:#f8fafc;color:#0f172a}header{margin-bottom:18px;border-bottom:2px solid #cbd5e1;padding-bottom:10px}.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(320px,1fr));gap:14px}.card{background:#fff;border:1px solid #cbd5e1;border-radius:8px;padding:10px}.card img{width:100%%;height:auto;border-radius:4px;background:#fff}.meta{margin-top:6px;font-size:12px}.badge{display:inline-block;background:#e2e8f0;color:#1e293b;padding:1px 6px;border-radius:4px;margin-right:6px;font-weight:600}.sub{color:#475569;margin-top:2px}</style></head><body><header><h1>LeoCoverageAtlas — Kepulauan Sagara (day010e)</h1><p>Synthetic LEO constellation connectivity atlas: 5 sites, 10,240 factorial scenarios, %d SVGs (no external JS). Synthetic geometric model only.</p></header><div class=\"grid\">\n%s</div></body></html>\n",
		len(c.SvgCatalog), cards.String(),
	)

	if err := os.WriteFile(path, []byte(html), 0o644); err != nil {
		panic(err)
	}

	baseDir := filepath.Dir(path)
	broken := 0
	for _, item := range c.SvgCatalog {
		rel := "../figures/" + item.Filename
		if c.Small {
			rel = "../small_figures/" + item.Filename
		}
		if _, err := os.Stat(filepath.Join(baseDir, rel)); err != nil {
			broken++
		}
	}
	return len(c.SvgCatalog) * 2, broken
}

func (c *RunContext) WriteResultsJSON(workerHashes [3]uint64, repeatIdentical bool) {
	path := c.DayOutputPath("results.json")
	c.EnsureDir(path)

	csvFiles, svgFiles, csvBytes, svgBytes := 0, 0, 0, 0
	famCounts := make(map[string]int)
	for _, f := range c.Files {
		famCounts[f.Family]++
		if f.Kind == "csv" {
			csvFiles++
			csvBytes += f.Bytes
		} else if f.Kind == "svg" {
			svgFiles++
			svgBytes += f.Bytes
		}
	}

	tercapai, sebagian := 0, 0
	for _, cr := range c.Criteria {
		if cr.Status == "tercapai" {
			tercapai++
		} else if cr.Status == "sebagian" {
			sebagian++
		}
	}

	scaleStr := "full"
	if c.Small {
		scaleStr = "small"
	}

	payload := map[string]any{
		"session":                      "day010e",
		"project_path":                 "projects/go/day010e_leo_coverage_atlas_go",
		"scientific_scope":             "synthetic_archipelago_kepulauan_sagara_no_real_sla_claim",
		"scale":                        scaleStr,
		"master_seed":                  MasterSeed,
		"workers":                      c.Workers,
		"run_completed_without_errors": true,
		"machine": map[string]any{
			"arch":       c.Arch,
			"cores":      c.Cores,
			"go_version": c.GoVer,
		},
		"code_metrics": map[string]any{
			"go_effective_lines": c.GoLines,
			"stages_completed":   len(c.Stages),
			"total_output_files": len(c.Files) + 2,
			"csv_files":          csvFiles,
			"svg_files":          svgFiles,
			"csv_total_bytes":    csvBytes,
			"svg_total_bytes":    svgBytes,
			"files_per_family":   famCounts,
			"total_elapsed_sec":  math.Round(c.TotalElapsedSec*10000.0) / 10000.0,
		},
		"determinism": map[string]any{
			"combined_deterministic_csv_fnv1a": c.CombinedCSVHashHex(),
			"workers_1_2_4_identical":          workerHashes[0] == workerHashes[1] && workerHashes[1] == workerHashes[2],
			"two_runs_identical":               repeatIdentical,
			"worker_hash_1p":                   fmt.Sprintf("%016x", workerHashes[0]),
			"worker_hash_2p":                   fmt.Sprintf("%016x", workerHashes[1]),
			"worker_hash_4p":                   fmt.Sprintf("%016x", workerHashes[2]),
		},
		"criteria_summary": map[string]any{
			"total":    len(c.Criteria),
			"tercapai": tercapai,
			"sebagian": sebagian,
			"lainnya":  len(c.Criteria) - tercapai - sebagian,
		},
		"criteria":      c.Criteria,
		"vacuous_flags": c.VacuousFlags,
		"stages":        c.Stages,
	}

	b, err := json.MarshalIndent(payload, "", "  ")
	if err != nil {
		panic(err)
	}
	b = append(b, '\n')
	if err := os.WriteFile(path, b, 0o644); err != nil {
		panic(err)
	}
}
