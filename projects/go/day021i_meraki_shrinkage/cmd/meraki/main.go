package main

import (
	"flag"
	"fmt"
	"os"
	"path/filepath"

	"github.com/Orls967/100QB/go/day021i_meraki_shrinkage/internal/grid"
)

func main() {
	mode := flag.String("mode", "full", "full or small")
	workers := flag.Int("workers", 4, "number of worker goroutines")
	outDir := flag.String("out", "out", "output directory")
	seed := flag.Uint64("seed", 0, "override seed")
	checkParity := flag.Bool("check-parity", false, "verify 1/2/4/8 worker parity")
	flag.Parse()

	cwd, _ := os.Getwd()
	specPath := filepath.Join(cwd, "SPEC.md")
	docPath := filepath.Clean(filepath.Join(cwd, "../../../docs/project-explanations/day021i_quant_meraki-shrinkage.md"))

	if *checkParity {
		checksums := make(map[int]string)
		for _, w := range []int{1, 2, 4, 8} {
			cfg := grid.SmallConfig()
			cfg.Workers = w
			cfg.WriteOutputs = false
			cfg.ProjectDir = cwd
			cfg.SpecPath = specPath
			cfg.DocPath = docPath
			rep, err := grid.RunPipeline(cfg)
			if err != nil {
				fmt.Fprintf(os.Stderr, "parity run w=%d error: %v\n", w, err)
				os.Exit(1)
			}
			checksums[w] = rep.GridChecksumFNV1A
			fmt.Printf("workers=%d checksum=%s time=%.3fs\n", w, rep.GridChecksumFNV1A, rep.Runtime["seconds"])
		}
		ref := checksums[1]
		for _, w := range []int{2, 4, 8} {
			if checksums[w] != ref {
				fmt.Fprintf(os.Stderr, "PARITY FAILURE: w=1 %s vs w=%d %s\n", ref, w, checksums[w])
				os.Exit(1)
			}
		}
		fmt.Printf("PARITY PASS: all workers (1,2,4,8) identical %s\n", ref)
		return
	}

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
	cfg.ProjectDir = cwd
	cfg.SpecPath = specPath
	cfg.DocPath = docPath

	rep, err := grid.RunPipeline(cfg)
	if err != nil {
		fmt.Fprintf(os.Stderr, "meraki error: %v\n", err)
		os.Exit(1)
	}
	cs := rep.CriteriaSummary
	fmt.Printf("Meraki (%s) completed in %.3fs | workers=%d | checksum=%s\n",
		cfg.Mode, rep.Runtime["seconds"], rep.Workers, rep.GridChecksumFNV1A)
	fmt.Printf("Criteria summary: total=%d tercapai=%d sebagian=%d belum_tercapai=%d hampa=%d belum_diketahui=%d\n",
		cs.Total, cs.Tercapai, cs.Sebagian, cs.BelumTercapai, cs.Hampa, cs.BelumDiketahui)
}
