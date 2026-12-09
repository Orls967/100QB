package main

import (
	"flag"
	"fmt"
	"os"
	"path/filepath"

	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/grid"
)

func main() {
	outDir := flag.String("out", "../../../outputs/day021d", "output directory")
	workers := flag.Int("workers", 8, "number of worker goroutines")
	mode := flag.String("mode", "full", "grid mode: full or small")
	seed := flag.Uint64("seed", 0, "override base seed (0 = default locked seed)")
	flag.Parse()

	var cfg grid.Config
	if *mode == "small" {
		cfg = grid.SmallConfig()
	} else {
		cfg = grid.DefaultConfig()
	}
	cfg.Workers = *workers
	cfg.OutDir = *outDir
	if *seed != 0 {
		cfg.Seed = *seed
	}

	cwd, err := os.Getwd()
	if err == nil {
		cfg.ProjectDir = cwd
		cfg.SpecPath = filepath.Join(cwd, "SPEC.md")
		cfg.DocPath = filepath.Clean(filepath.Join(cwd, "../../../docs/project-explanations/day021d_quant_kosmos-sobol.md"))
	}

	report, err := grid.RunPipeline(cfg)
	if err != nil {
		fmt.Fprintf(os.Stderr, "kosmos error: %v\n", err)
		os.Exit(1)
	}

	fmt.Printf("Kosmos (%s) completed in %.3fs | workers=%d | checksum=%s\n",
		cfg.Mode, report.Runtime["seconds"], report.Workers, report.GridChecksumFNV1A)
	fmt.Printf("Criteria summary: total=%d tercapai=%d sebagian=%d belum_tercapai=%d hampa=%d belum_diketahui=%d\n",
		report.CriteriaSummary.Total,
		report.CriteriaSummary.Tercapai,
		report.CriteriaSummary.Sebagian,
		report.CriteriaSummary.BelumTercapai,
		report.CriteriaSummary.Hampa,
		report.CriteriaSummary.BelumDiketahui,
	)
}
