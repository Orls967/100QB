package output

import (
	"bufio"
	"bytes"
	"compress/gzip"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"hash/fnv"
	"math"
	"os"
	"path/filepath"
	"regexp"
	"strconv"
	"strings"

	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/mc"
)

// FormatFloatDeterministic formats a float64 canonically without platform-specific -0.0 differences.
func FormatFloatDeterministic(v float64) string {
	if v == 0 {
		v = 0 // normalize -0.0 to +0.0
	}
	return strconv.FormatFloat(v, 'g', 12, 64)
}

// ComputeGridChecksum computes a 64-bit FNV-1a checksum over the canonical sorted grid results.
func ComputeGridChecksum(results []mc.CellResult) string {
	h := fnv.New64a()
	for _, r := range results {
		line := fmt.Sprintf("%d|%s|%d|%s|%s|%s|%d|%d|%s|%s|%s|%s|%s\n",
			r.Spec.ID,
			r.Spec.Integrand,
			r.Spec.Dim,
			r.Spec.Construction,
			FormatFloatDeterministic(r.Spec.Gamma),
			r.Spec.Method,
			r.Spec.N,
			r.Spec.R,
			FormatFloatDeterministic(r.Mean),
			FormatFloatDeterministic(r.SD),
			FormatFloatDeterministic(r.Variance),
			FormatFloatDeterministic(r.SE),
			FormatFloatDeterministic(r.RMSE),
		)
		_, _ = h.Write([]byte(line))
	}
	return fmt.Sprintf("0x%016x", h.Sum64())
}

// FileSHA256 computes the hex-encoded SHA-256 hash of a file.
func FileSHA256(path string) (string, error) {
	data, err := os.ReadFile(path)
	if err != nil {
		return "", err
	}
	sum := sha256.Sum256(data)
	return hex.EncodeToString(sum[:]), nil
}

// WriteJSON writes v as indented JSON to path.
func WriteJSON(path string, v any) error {
	if err := os.MkdirAll(filepath.Dir(path), 0o755); err != nil {
		return err
	}
	data, err := json.MarshalIndent(v, "", "  ")
	if err != nil {
		return err
	}
	data = append(data, '\n')
	return os.WriteFile(path, data, 0o644)
}

// WriteGridCSVGz writes all grid cell results to a deterministic gzip-compressed CSV (mtime=0, level=9).
func WriteGridCSVGz(path string, results []mc.CellResult) error {
	if err := os.MkdirAll(filepath.Dir(path), 0o755); err != nil {
		return err
	}
	var buf bytes.Buffer
	gw, err := gzip.NewWriterLevel(&buf, gzip.BestCompression)
	if err != nil {
		return err
	}
	// Deterministic header (equivalent to gzip -n -9)
	gw.Header.Name = ""
	gw.Header.ModTime = gw.Header.ModTime.UTC()

	w := bufio.NewWriter(gw)
	_, _ = w.WriteString("id,integrand,d,construction,gamma,method,N,R,is_rate,mean,sd,variance,se,rmse,anchor,z_score,cohen_d\n")
	for _, r := range results {
		line := fmt.Sprintf("%d,%s,%d,%s,%s,%s,%d,%d,%t,%s,%s,%s,%s,%s,%s,%s,%s\n",
			r.Spec.ID,
			r.Spec.Integrand,
			r.Spec.Dim,
			r.Spec.Construction,
			FormatFloatDeterministic(r.Spec.Gamma),
			r.Spec.Method,
			r.Spec.N,
			r.Spec.R,
			r.Spec.IsRatePoint,
			FormatFloatDeterministic(r.Mean),
			FormatFloatDeterministic(r.SD),
			FormatFloatDeterministic(r.Variance),
			FormatFloatDeterministic(r.SE),
			FormatFloatDeterministic(r.RMSE),
			FormatFloatDeterministic(r.Anchor),
			FormatFloatDeterministic(r.ZScore),
			FormatFloatDeterministic(r.CohenD),
		)
		_, _ = w.WriteString(line)
	}
	if err := w.Flush(); err != nil {
		return err
	}
	if err := gw.Close(); err != nil {
		return err
	}
	return os.WriteFile(path, buf.Bytes(), 0o644)
}

// CountLogicLines counts non-empty, non-comment lines across .go files in projectDir,
// separating static catalog/constant declarations from executable logic lines (QNT-15).
func CountLogicLines(projectDir string) (total, catalog, nonCatalog int) {
	_ = filepath.WalkDir(projectDir, func(path string, d os.DirEntry, err error) error {
		if err != nil || d.IsDir() {
			return nil
		}
		if !strings.HasSuffix(d.Name(), ".go") {
			return nil
		}
		data, err := os.ReadFile(path)
		if err != nil {
			return nil
		}
		inBlockComment := false
		inConstBlock := false
		lines := strings.Split(string(data), "\n")
		for _, raw := range lines {
			line := strings.TrimSpace(raw)
			if line == "" {
				continue
			}
			if inBlockComment {
				if strings.Contains(line, "*/") {
					inBlockComment = false
				}
				continue
			}
			if strings.HasPrefix(line, "/*") {
				if !strings.Contains(line, "*/") {
					inBlockComment = true
				}
				continue
			}
			if strings.HasPrefix(line, "//") {
				continue
			}
			total++
			if strings.HasPrefix(line, "const (") {
				inConstBlock = true
				catalog++
				continue
			}
			if inConstBlock {
				catalog++
				if line == ")" {
					inConstBlock = false
				}
				continue
			}
			if strings.HasPrefix(line, "const ") {
				catalog++
				continue
			}
			nonCatalog++
		}
		return nil
	})
	return total, catalog, nonCatalog
}

// CountTheoryItems parses Section 9 ("## 9.") of the explanation markdown file
// and counts total and unique numbered theory bullets (QNT-15).
func CountTheoryItems(docPath string) (total, unique int) {
	data, err := os.ReadFile(docPath)
	if err != nil {
		return 0, 0
	}
	lines := strings.Split(string(data), "\n")
	inSec9 := false
	seen := make(map[string]bool)
	reItem := regexp.MustCompile(`^\d+\.\s+(?:\*\*([^*]+)\*\*|(.+))`)
	for _, raw := range lines {
		line := strings.TrimSpace(raw)
		if strings.HasPrefix(line, "## 9.") {
			inSec9 = true
			continue
		}
		if inSec9 && strings.HasPrefix(line, "## 10.") {
			break
		}
		if !inSec9 {
			continue
		}
		if m := reItem.FindStringSubmatch(line); m != nil {
			total++
			key := strings.TrimSpace(m[1])
			if key == "" {
				key = strings.TrimSpace(m[2])
			}
			key = strings.ToLower(key)
			if !seen[key] {
				seen[key] = true
				unique++
			}
		}
	}
	return total, unique
}

// IsFinitePositive returns true if v is finite and > 0.
func IsFinitePositive(v float64) bool {
	return !math.IsNaN(v) && !math.IsInf(v, 0) && v > 0
}
