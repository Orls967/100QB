package main

import (
	"fmt"
	"os"
	"runtime"

	"github.com/Orls967/100QB/go/day014e_realized_variance_noise/internal/grid"
)

func main() {
	cfg := grid.DefaultConfig()
	cfg.NSentinel = 4000
	cfg.NGrid = 400
	cfg.WriteOutputs = false

	var checksums []uint64
	for _, w := range []int{1, 4} {
		cfg.Workers = w
		res, err := grid.RunPipeline(cfg, "/tmp/day014e_selftest")
		if err != nil {
			fmt.Fprintf(os.Stderr, "selftest error: %v\n", err)
			os.Exit(1)
		}
		for _, c := range res.Criteria {
			switch c.ID {
			case "C01", "C02", "C03", "C04", "C05", "C06", "C07", "C11", "C12", "C13":
				if c.Status != "tercapai" {
					fmt.Fprintf(os.Stderr, "selftest criterion %s failed: %+v\n", c.ID, c)
					os.Exit(1)
				}
			}
		}
		checksums = append(checksums, res.GridChecksum)
	}
	if checksums[0] != checksums[1] {
		fmt.Fprintf(os.Stderr, "worker parity mismatch: %x vs %x\n", checksums[0], checksums[1])
		os.Exit(1)
	}
	fmt.Printf("SELFTEST OK (%s/%s, go=%s): checksum=0x%016x\n", runtime.GOOS, runtime.GOARCH, runtime.Version(), checksums[0])
}
