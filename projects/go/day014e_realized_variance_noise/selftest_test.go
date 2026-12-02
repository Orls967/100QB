package day014e_test

import (
	"testing"

	"github.com/Orls967/100QB/go/day014e_realized_variance_noise/internal/grid"
)

func TestSelftest(t *testing.T) {
	cfg := grid.DefaultConfig()
	cfg.NSentinel = 4000
	cfg.NGrid = 400
	cfg.WriteOutputs = false

	cfg.Workers = 1
	r1, err := grid.RunPipeline(cfg, t.TempDir())
	if err != nil {
		t.Fatalf("run w=1 failed: %v", err)
	}
	cfg.Workers = 4
	r4, err := grid.RunPipeline(cfg, t.TempDir())
	if err != nil {
		t.Fatalf("run w=4 failed: %v", err)
	}
	if r1.GridChecksum != r4.GridChecksum {
		t.Fatalf("worker parity mismatch: 0x%016x vs 0x%016x", r1.GridChecksum, r4.GridChecksum)
	}
	for _, c := range r1.Criteria {
		switch c.ID {
		case "C01", "C02", "C03", "C04", "C05", "C06", "C07", "C11", "C12", "C13":
			if c.Status != "tercapai" {
				t.Fatalf("criterion %s failed: %+v", c.ID, c)
			}
		}
	}
}
