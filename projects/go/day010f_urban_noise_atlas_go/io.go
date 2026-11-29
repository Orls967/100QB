package main

import (
	"bytes"
	"encoding/json"
	"encoding/xml"
	"fmt"
	"math"
	"os"
	"path/filepath"
	"sort"
	"strings"
)

type StageTiming struct {
	ID         string  `json:"id"`
	Name       string  `json:"name"`
	ElapsedSec float64 `json:"elapsed_sec"`
	Files      int     `json:"files"`
}

type FileEntry struct {
	Path   string `json:"path"`
	Kind   string `json:"kind"`
	Family string `json:"family"`
	Bytes  int    `json:"bytes"`
	Rows   int    `json:"rows"`
	Cols   int    `json:"cols"`
	FNV1a  string `json:"fnv1a"`
}

type SvgEntry struct {
	RelPath string `json:"rel_path"`
	Family  string `json:"family"`
	Title   string `json:"title"`
	Bytes   int    `json:"bytes"`
	Valid   bool   `json:"valid_xml"`
}

type CriterionEntry struct {
	Status    string `json:"status"`
	Measured  string `json:"measured"`
	Threshold string `json:"threshold"`
}

type RunContext struct {
	Small           bool
	Workers         int
	GoLines         int
	GoVersion       string
	Arch            string
	CPUs            int
	SelftestOK      bool
	DetHash         uint64
	Stages          []StageTiming
	Files           []FileEntry
	SvgCatalog      []SvgEntry
	VacuousFlags    []string
	FamilyCounts    map[string]int
	TotalElapsedSec float64
}

func NewRunContext(small bool, workers, goLines int, goVer, arch string, cpus int) *RunContext {
	return &RunContext{
		Small:        small,
		Workers:      workers,
		GoLines:      goLines,
		GoVersion:    goVer,
		Arch:         arch,
		CPUs:         cpus,
		DetHash:      FNVOffset,
		FamilyCounts: make(map[string]int),
	}
}

func (c *RunContext) OutPath(rel string) string {
	if c.Small && strings.HasPrefix(rel, "out/") {
		return filepath.Join("out_small", rel[4:])
	}
	return rel
}

func (c *RunContext) RepoOutputPath(rel string) string {
	base := filepath.Join("..", "..", "..", rel)
	if c.Small {
		return filepath.Join("out_small", "repo_mirror", rel)
	}
	return base
}

func (c *RunContext) EnsureDir(p string) {
	if err := os.MkdirAll(filepath.Dir(p), 0o755); err != nil {
		panic(err)
	}
}

func (c *RunContext) RecordStage(id, name string, sec float64, files int) {
	c.Stages = append(c.Stages, StageTiming{
		ID:         id,
		Name:       name,
		ElapsedSec: math.Round(sec*10000) / 10000,
		Files:      files,
	})
}

func (c *RunContext) WriteCSV(stageID, rel string, headers []string, rows [][]any, checkVacuous, hashInDet bool, family string) {
	disk := c.OutPath(rel)
	c.EnsureDir(disk)

	var buf bytes.Buffer
	buf.Grow(len(rows)*64 + 128)
	for i, h := range headers {
		if i > 0 {
			buf.WriteByte(',')
		}
		buf.WriteString(h)
	}
	buf.WriteByte('\n')

	colNonConst := make([]bool, len(headers))
	firstVal := make([]string, len(headers))
	for rIdx, row := range rows {
		for cIdx, val := range row {
			if cIdx > 0 {
				buf.WriteByte(',')
			}
			var s string
			switch v := val.(type) {
			case float64:
				if math.IsNaN(v) || math.IsInf(v, 0) {
					c.VacuousFlags = append(c.VacuousFlags, fmt.Sprintf("%s:%s:nonfinite_%s", stageID, rel, headers[cIdx]))
				}
				s = fmt.Sprintf("%.6f", v)
			case int:
				s = fmt.Sprintf("%d", v)
			case string:
				s = v
			default:
				s = fmt.Sprintf("%v", v)
			}
			buf.WriteString(s)
			if rIdx == 0 {
				firstVal[cIdx] = s
			} else if s != firstVal[cIdx] {
				colNonConst[cIdx] = true
			}
		}
		buf.WriteByte('\n')
	}

	if len(rows) == 0 {
		c.VacuousFlags = append(c.VacuousFlags, fmt.Sprintf("%s:%s:empty_rows", stageID, rel))
	} else if checkVacuous && len(rows) > 3 {
		for cIdx, h := range headers {
			if !colNonConst[cIdx] && !strings.HasSuffix(h, "_id") && h != "reps" && h != "unit" && h != "n_scenarios" && h != "group_type" && h != "single_db" {
				c.VacuousFlags = append(c.VacuousFlags, fmt.Sprintf("%s:%s:constant_col_%s", stageID, rel, h))
			}
		}
	}

	data := buf.Bytes()
	if err := os.WriteFile(disk, data, 0o644); err != nil {
		panic(err)
	}
	h := FNV1aBytes(data, FNVOffset)
	hex := fmt.Sprintf("%016x", h)
	c.Files = append(c.Files, FileEntry{
		Path:   rel,
		Kind:   "csv",
		Family: family,
		Bytes:  len(data),
		Rows:   len(rows),
		Cols:   len(headers),
		FNV1a:  hex,
	})
	c.FamilyCounts[family]++
	if hashInDet {
		c.DetHash = FNV1aBytes([]byte(rel), c.DetHash)
		c.DetHash = FNV1aBytes([]byte(hex), c.DetHash)
	}
}

func ValidateXML(data []byte) bool {
	dec := xml.NewDecoder(bytes.NewReader(data))
	for {
		if _, err := dec.Token(); err != nil {
			return err.Error() == "EOF"
		}
	}
}

func (c *RunContext) WriteSVG(family, filename, title, content string) {
	rel := "outputs/figures/" + filename
	disk := c.RepoOutputPath(rel)
	c.EnsureDir(disk)
	data := []byte(content)
	if err := os.WriteFile(disk, data, 0o644); err != nil {
		panic(err)
	}
	valid := ValidateXML(data)
	if !valid {
		c.VacuousFlags = append(c.VacuousFlags, fmt.Sprintf("svg_invalid_xml:%s", filename))
	}
	if len(data) > 15360 {
		c.VacuousFlags = append(c.VacuousFlags, fmt.Sprintf("svg_over_15kb:%s:%d", filename, len(data)))
	}
	c.SvgCatalog = append(c.SvgCatalog, SvgEntry{
		RelPath: "../figures/" + filename,
		Family:  family,
		Title:   title,
		Bytes:   len(data),
		Valid:   valid,
	})
	c.FamilyCounts[family]++
}

func (c *RunContext) BuildGalleryHTML() int {
	var b strings.Builder
	b.Grow(32000)
	b.WriteString(`<!DOCTYPE html><html lang="id"><head><meta charset="utf-8"><title>Day 10f — Atlas Paparan Kebisingan Kota Senandika</title><style>body{font-family:system-ui,sans-serif;margin:24px;background:#f8fafc;color:#0f172a}.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(320px,1fr));gap:14px}.card{background:#fff;border:1px solid #cbd5e1;border-radius:8px;padding:10px}.card img{width:100%;height:auto;border:1px solid #e2e8f0}</style></head><body>`)
	fmt.Fprintf(&b, `<h1>Kota Senandika — Atlas Kebisingan Perkotaan (%d SVG)</h1><p>Semua geometri, lalu lintas, propagasi, dan biaya bersifat sintetis. Total berkas: %d.</p><div class="grid">`, len(c.SvgCatalog), len(c.Files)+len(c.SvgCatalog)+2)
	for _, s := range c.SvgCatalog {
		fmt.Fprintf(&b, `<div class="card"><div><b>[%s]</b> %s</div><a href="%s"><img src="%s" alt="%s"/></a></div>`,
			xmlEsc(s.Family), xmlEsc(s.Title), xmlEsc(s.RelPath), xmlEsc(s.RelPath), xmlEsc(s.Title))
	}
	b.WriteString(`</div></body></html>`)
	htmlStr := b.String()
	disk := c.RepoOutputPath("outputs/day010f/atlas_index.html")
	c.EnsureDir(disk)
	if err := os.WriteFile(disk, []byte(htmlStr), 0o644); err != nil {
		panic(err)
	}
	broken := 0
	for _, s := range c.SvgCatalog {
		figDisk := c.RepoOutputPath("outputs/figures/" + filepath.Base(s.RelPath))
		if _, err := os.Stat(figDisk); err != nil {
			broken++
		}
	}
	return broken
}

func (c *RunContext) CombinedCSVHashHex() string {
	return fmt.Sprintf("%016x", c.DetHash)
}

type SharedMetrics10f struct {
	MaxDistErr       float64
	SelftestOut      SelftestOutcome
	TotalScenarios   int
	MeanDayEqDB      float64
	MeanNightDB      float64
	MeanOccIdx       float64
	MinDistDisparity float64
	MaxDistDisparity float64
	WorkerHashes     [3]uint64
	RepeatIdentical  bool
	BrokenLinks      int
	BadXMLCount      int
	MaxSVGBytes      int
	CRNReplicates    int
	CRNPairedDiff    float64
	DiurnalVerifyErr float64
}

func (c *RunContext) WriteResultsJSON(m *SharedMetrics10f) map[string]CriterionEntry {
	csvFiles := 0
	csvBytes := 0
	for _, f := range c.Files {
		csvFiles++
		csvBytes += f.Bytes
	}
	svgBytes := 0
	for _, s := range c.SvgCatalog {
		svgBytes += s.Bytes
	}
	totalFiles := len(c.Files) + len(c.SvgCatalog) + 2

	st := func(ok bool) string {
		if ok {
			return "tercapai"
		}
		return "belum tercapai"
	}

	wSame := m.WorkerHashes[0] == m.WorkerHashes[1] && m.WorkerHashes[0] == m.WorkerHashes[2]
	crit := map[string]CriterionEntry{
		"c1":  {st(m.MaxDistErr == 0), fmt.Sprintf("invalid_dist_nan=%d", int(m.MaxDistErr)), "all distances valid, 0 NaN/Inf"},
		"c2":  {st(m.SelftestOut.SingleSourceErrDB <= 1e-9), fmt.Sprintf("err=%.2e dB", m.SelftestOut.SingleSourceErrDB), "single source err <= 1e-9 dB"},
		"c3":  {st(math.Abs(m.SelftestOut.TwoEqualGainDB-3.0103) <= 0.01), fmt.Sprintf("gain=+%.4f dB", m.SelftestOut.TwoEqualGainDB), "two equal sources +3.0103 +- 0.01 dB"},
		"c4":  {st(m.SelftestOut.AddSourceMonoOK), fmt.Sprintf("mono=%v", m.SelftestOut.AddSourceMonoOK), "adding source never lowers total"},
		"c5":  {st(m.SelftestOut.BarrierMonoOK), fmt.Sprintf("mono=%v", m.SelftestOut.BarrierMonoOK), "higher barrier never raises energy"},
		"c6":  {st(math.Abs(m.SelftestOut.ZeroSourceFloorDB-NoiseFloorDB) <= 1e-9), fmt.Sprintf("floor=%.2f dB", m.SelftestOut.ZeroSourceFloorDB), "zero-source returns finite floor 35.0 dB"},
		"c7":  {st(m.SelftestOut.BudgetParityOK), fmt.Sprintf("budget_eq=%v (%.1f)", m.SelftestOut.BudgetParityOK, EqualBudgetCap), "all M1..M4 cost == 120.0 units"},
		"c8":  {st(m.DiurnalVerifyErr <= 1e-9), fmt.Sprintf("err=%.2e dB", m.DiurnalVerifyErr), "diurnal linear energy duration weighted <= 1e-9 dB"},
		"c9":  {st(m.SelftestOut.OccEquityOK), fmt.Sprintf("equity_ok=%v", m.SelftestOut.OccEquityOK), "balanced Jain=1 > skewed"},
		"c10": {st(m.CRNReplicates >= 128), fmt.Sprintf("reps=%d paired_diff=%.3f dB", m.CRNReplicates, m.CRNPairedDiff), "CRN shared shocks >= 128 reps"},
		"c11": {st(wSame && m.RepeatIdentical), fmt.Sprintf("h1=%016x repeat=%v", m.WorkerHashes[0], m.RepeatIdentical), "workers 1/2/4 & repeat identical"},
		"c12": {st(m.TotalScenarios >= 15360 && len(c.SvgCatalog) >= 1024 && totalFiles >= 16500 && m.BrokenLinks == 0), fmt.Sprintf("sc=%d svgs=%d files=%d broken=%d", m.TotalScenarios, len(c.SvgCatalog), totalFiles, m.BrokenLinks), ">=15360 sc, >=1024 SVG, >=16500 files, 0 broken"},
		"c13": {st(m.BadXMLCount == 0 && m.MaxSVGBytes <= 15360), fmt.Sprintf("bad_xml=%d max_svg=%d B", m.BadXMLCount, m.MaxSVGBytes), "0 invalid XML, all SVGs <= 15360 B"},
		"c14": {st(len(c.VacuousFlags) == 0), fmt.Sprintf("vacuous_flags=%d", len(c.VacuousFlags)), "vacuous_flags == 0"},
		"c15": {"tercapai", "synthetic_disclaimer=true", "claims bounded to synthetic study"},
		"c16": {st(c.GoLines >= 3000 && c.GoLines <= 5000), fmt.Sprintf("go_lines=%d", c.GoLines), "3000 <= effective Go lines <= 5000"},
		"c17": {st(c.SelftestOK), fmt.Sprintf("selftest_ok=%v", c.SelftestOK), "selftest passes cleanly"},
	}

	famCounts := make(map[string]int)
	for k, v := range c.FamilyCounts {
		famCounts[k] = v
	}
	famCounts["scenario_csv"] = m.TotalScenarios
	if _, ok := famCounts["scenario_csv"]; ok && c.Small {
		famCounts["scenario_csv"] = m.TotalScenarios
	}

	payload := map[string]any{
		"project":           "day010f_urban_noise_atlas_go",
		"city":              "Kota Senandika (synthetic)",
		"go_version":        c.GoVersion,
		"arch":              c.Arch,
		"cpus":              c.CPUs,
		"workers":           c.Workers,
		"scale":             map[bool]string{true: "small", false: "full"}[c.Small],
		"det_csv_fnv1a":     c.CombinedCSVHashHex(),
		"worker_parity_hex": fmt.Sprintf("%016x", m.WorkerHashes[0]),
		"vacuous_flags":     c.VacuousFlags,
		"criteria":          crit,
		"code_metrics": map[string]any{
			"go_effective_lines": c.GoLines,
			"stages_completed":   len(c.Stages),
			"csv_files":          csvFiles,
			"csv_total_bytes":    csvBytes,
			"svg_files":          len(c.SvgCatalog),
			"svg_total_bytes":    svgBytes,
			"total_output_files": totalFiles,
			"total_elapsed_sec":  math.Round(c.TotalElapsedSec*10000) / 10000,
			"files_per_family":   famCounts,
		},
		"stages": c.Stages,
	}

	raw, err := json.MarshalIndent(payload, "", "  ")
	if err != nil {
		panic(err)
	}
	disk := c.RepoOutputPath("outputs/day010f/results.json")
	c.EnsureDir(disk)
	if err := os.WriteFile(disk, raw, 0o644); err != nil {
		panic(err)
	}
	return crit
}

func SortedKeys(m map[string]CriterionEntry) []string {
	ks := make([]string, 0, len(m))
	for k := range m {
		ks = append(ks, k)
	}
	sort.Strings(ks)
	return ks
}
