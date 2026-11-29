package ioctx

import (
	"bufio"
	"fmt"
	"os"
	"path/filepath"
	"strings"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/rng"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/scenario"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/svg"
)

type StageMeta struct {
	ID         string
	Name       string
	ElapsedSec float64
	Files      int
}

type CriterionStatus struct {
	ID     string
	Status string
}

type SvgCatalogItem struct {
	RelPath  string
	Title    string
	Category string
	Bytes    int
}

type SharedMetrics11b struct {
	WorkerHashes     [4]uint64
	RepeatIdentical  bool
	SelftestOK       bool
	AllPairsFailures int
	TotalScenarios   int
	FactorialResults []sim.ScenarioResult
	Sentinels        []scenario.SentinelDef
	CrnRecords       []scenario.CrnRecord
}

type RunContext struct {
	OutDir          string
	Small           bool
	Workers         int
	EffectiveLines  int
	Toolchain       string
	Arch            string
	CPUs            int
	TotalElapsedSec float64

	CsvCount    int
	CsvBytes    int64
	SvgBytes    int64
	MaxSvgBytes int
	BadSvgCount int
	OtherFiles  int
	CsvHash     uint64
	SvgHash     uint64

	Stages       []StageMeta
	SvgCatalog   []SvgCatalogItem
	VacuousFlags []string
	Criteria     []CriterionStatus
}

func NewRunContext(outDir string, small bool, workers, effLines int, toolchain, arch string, cpus int) *RunContext {
	return &RunContext{
		OutDir:         outDir,
		Small:          small,
		Workers:        workers,
		EffectiveLines: effLines,
		Toolchain:      toolchain,
		Arch:           arch,
		CPUs:           cpus,
		CsvHash:        rng.FnvOffset,
		SvgHash:        rng.FnvOffset,
	}
}

func (c *RunContext) EnsureDirs() error {
	for _, sub := range []string{"", "scenarios", "traces", "figures", "ecosystems"} {
		if err := os.MkdirAll(filepath.Join(c.OutDir, sub), 0o755); err != nil {
			return err
		}
	}
	return nil
}

func (c *RunContext) WriteCSV(relPath, content string, trackDet bool) {
	p := filepath.Join(c.OutDir, relPath)
	_ = os.MkdirAll(filepath.Dir(p), 0o755)
	_ = os.WriteFile(p, []byte(content), 0o644)
	c.CsvCount++
	c.CsvBytes += int64(len(content))
	if trackDet {
		c.CsvHash = rng.Fnv1aStr(relPath, c.CsvHash)
		c.CsvHash = rng.Fnv1aStr(content, c.CsvHash)
	}
}

func (c *RunContext) WriteSVG(relPath, title, category, xml string) {
	if !svg.ValidateSVGXML(xml) {
		c.BadSvgCount++
	}
	if len(xml) > c.MaxSvgBytes {
		c.MaxSvgBytes = len(xml)
	}
	p := filepath.Join(c.OutDir, relPath)
	_ = os.MkdirAll(filepath.Dir(p), 0o755)
	_ = os.WriteFile(p, []byte(xml), 0o644)
	c.SvgBytes += int64(len(xml))
	c.SvgHash = rng.Fnv1aStr(relPath, c.SvgHash)
	c.SvgHash = rng.Fnv1aStr(xml, c.SvgHash)
	c.SvgCatalog = append(c.SvgCatalog, SvgCatalogItem{RelPath: relPath, Title: title, Category: category, Bytes: len(xml)})
}

func (c *RunContext) WriteText(relPath, content string) {
	p := filepath.Join(c.OutDir, relPath)
	_ = os.MkdirAll(filepath.Dir(p), 0o755)
	_ = os.WriteFile(p, []byte(content), 0o644)
	c.OtherFiles++
}

func (c *RunContext) AddStage(id, name string, elapsed float64, files int) {
	c.Stages = append(c.Stages, StageMeta{ID: id, Name: name, ElapsedSec: elapsed, Files: files})
}

func (c *RunContext) WorkerParityHex(wh [4]uint64) string {
	if wh[0] == wh[1] && wh[1] == wh[2] && wh[2] == wh[3] {
		return rng.HexU64(wh[0])
	}
	return "MISMATCH"
}

func (c *RunContext) WriteResultsJSON(m *SharedMetrics11b) {
	totalFiles := c.CsvCount + len(c.SvgCatalog) + c.OtherFiles + 1
	scale := "full"
	if c.Small {
		scale = "small"
	}
	var sb strings.Builder
	sb.WriteString("{\n")
	sb.WriteString(fmt.Sprintf("  \"project\": \"day011b_open_science_consortium_go\",\n"))
	sb.WriteString(fmt.Sprintf("  \"language\": \"go\",\n"))
	sb.WriteString(fmt.Sprintf("  \"toolchain\": \"%s\",\n", c.Toolchain))
	sb.WriteString(fmt.Sprintf("  \"arch\": \"%s\",\n", c.Arch))
	sb.WriteString(fmt.Sprintf("  \"cpus\": %d,\n", c.CPUs))
	sb.WriteString(fmt.Sprintf("  \"workers\": %d,\n", c.Workers))
	sb.WriteString(fmt.Sprintf("  \"scale\": \"%s\",\n", scale))
	sb.WriteString(fmt.Sprintf("  \"entities\": %d,\n", config.NumEntities))
	sb.WriteString(fmt.Sprintf("  \"roles\": %d,\n", config.NumRoles))
	sb.WriteString(fmt.Sprintf("  \"ecosystems\": %d,\n", config.NumEcosystems))
	sb.WriteString(fmt.Sprintf("  \"steps_per_scenario\": %d,\n", config.NumSteps))
	sb.WriteString(fmt.Sprintf("  \"directed_pairs_per_scenario\": %d,\n", config.DirectedPairs))
	sb.WriteString(fmt.Sprintf("  \"scenarios\": %d,\n", m.TotalScenarios))
	sb.WriteString(fmt.Sprintf("  \"all_pairs_failures\": %d,\n", m.AllPairsFailures))
	sb.WriteString(fmt.Sprintf("  \"det_csv_fnv1a\": \"%s\",\n", rng.HexU64(c.CsvHash)))
	sb.WriteString(fmt.Sprintf("  \"det_svg_fnv1a\": \"%s\",\n", rng.HexU64(c.SvgHash)))
	sb.WriteString(fmt.Sprintf("  \"worker_parity_hex\": \"%s\",\n", c.WorkerParityHex(m.WorkerHashes)))
	sb.WriteString("  \"vacuous_flags\": [")
	for i, f := range c.VacuousFlags {
		if i > 0 {
			sb.WriteString(", ")
		}
		sb.WriteString(fmt.Sprintf("\"%s\"", f))
	}
	sb.WriteString("],\n  \"criteria\": {\n")
	for i, cr := range c.Criteria {
		comma := ","
		if i+1 == len(c.Criteria) {
			comma = ""
		}
		sb.WriteString(fmt.Sprintf("    \"%s\": {\"status\": \"%s\"}%s\n", cr.ID, cr.Status, comma))
	}
	sb.WriteString("  },\n  \"code_metrics\": {\n")
	sb.WriteString(fmt.Sprintf("    \"effective_lines\": %d,\n", c.EffectiveLines))
	sb.WriteString(fmt.Sprintf("    \"stages_completed\": %d,\n", len(c.Stages)))
	sb.WriteString(fmt.Sprintf("    \"csv_files\": %d,\n", c.CsvCount))
	sb.WriteString(fmt.Sprintf("    \"csv_total_bytes\": %d,\n", c.CsvBytes))
	sb.WriteString(fmt.Sprintf("    \"svg_files\": %d,\n", len(c.SvgCatalog)))
	sb.WriteString(fmt.Sprintf("    \"svg_total_bytes\": %d,\n", c.SvgBytes))
	sb.WriteString(fmt.Sprintf("    \"max_svg_bytes\": %d,\n", c.MaxSvgBytes))
	sb.WriteString(fmt.Sprintf("    \"total_output_files\": %d,\n", totalFiles))
	sb.WriteString(fmt.Sprintf("    \"total_elapsed_sec\": %.4f\n", c.TotalElapsedSec))
	sb.WriteString("  },\n  \"stages\": [\n")
	for i, st := range c.Stages {
		comma := ","
		if i+1 == len(c.Stages) {
			comma = ""
		}
		sb.WriteString(fmt.Sprintf("    {\"id\": \"%s\", \"name\": \"%s\", \"elapsed_sec\": %.6f, \"files\": %d}%s\n",
			st.ID, st.Name, st.ElapsedSec, st.Files, comma))
	}
	sb.WriteString("  ]\n}\n")
	_ = os.WriteFile(filepath.Join(c.OutDir, "results.json"), []byte(sb.String()), 0o644)
}

func CountEffectiveGoLines() int {
	count := 0
	for _, root := range []string{"cmd", "internal", "tests"} {
		_ = filepath.Walk(root, func(path string, info os.FileInfo, err error) error {
			if err != nil || info.IsDir() || !strings.HasSuffix(path, ".go") {
				return nil
			}
			f, err := os.Open(path)
			if err != nil {
				return nil
			}
			defer f.Close()
			sc := bufio.NewScanner(f)
			for sc.Scan() {
				t := strings.TrimSpace(sc.Text())
				if t == "" || strings.HasPrefix(t, "//") {
					continue
				}
				count++
			}
			return nil
		})
	}
	return count
}
