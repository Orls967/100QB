package main

import "testing"

func TestSelftestSuite(t *testing.T) {
	n, err := RunSelftest()
	if err != nil {
		t.Fatalf("selftest failed: %v", err)
	}
	if n != 5 {
		t.Fatalf("expected 5 checks, got %d", n)
	}
}
