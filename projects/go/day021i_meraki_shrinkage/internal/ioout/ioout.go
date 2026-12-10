package ioout

import (
	"bufio"
	"bytes"
	"compress/gzip"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"hash/fnv"
	"os"
	"path/filepath"
	"regexp"
	"strconv"
	"strings"
)

type GridRow struct {
	ID                int     `json:"id"`
	Structure         string  `json:"structure"`
	P                 int     `json:"p"`
	T                 int     `json:"T"`
	C                 float64 `json:"c"`
	DeltaOraclePop    float64 `json:"delta_oracle_pop"`
	DeltaLWMean       float64 `json:"delta_lw_mean"`
	DeltaLWSE         float64 `json:"delta_lw_se"`
	DeltaSampleMean   float64 `json:"delta_oracle_sample_mean"`
	AbsDeltaErrMean   float64 `json:"abs_delta_err_mean"`
	FrobSMean         float64 `json:"frob_s_mean"`
	FrobLWMean        float64 `json:"frob_lw_mean"`
	FrobOracleMean    float64 `json:"frob_oracle_mean"`
	PRIAL             float64 `json:"prial"`
	LambdaMinLW       float64 `json:"lambda_min_lw"`
	CondLWMean        float64 `json:"cond_lw_mean"`
	CondSMean         float64 `json:"cond_s_mean"`
	GMVOosTrue        float64 `json:"gmv_oos_true"`
	GMVOosLWMean      float64 `json:"gmv_oos_lw_mean"`
	GMVOosSMean       float64 `json:"gmv_oos_s_mean"`
}

func FormatFloatDet(v float64) string {
	if v == 0 {
		v = 0
	}
	return strconv.FormatFloat(v, 'g', 12, 64)
}

func ComputeGridChecksum(rows []GridRow) string {
	h := fnv.New64a()
	for _, r := range rows {
		line := fmt.Sprintf("%d|%s|%d|%d|%s|%s|%s|%s|%s|%s|%s|%s\n",
			r.ID, r.Structure, r.P, r.T,
			FormatFloatDet(r.C),
			FormatFloatDet(r.DeltaLWMean),
			FormatFloatDet(r.DeltaLWSE),
			FormatFloatDet(r.FrobSMean),
			FormatFloatDet(r.FrobLWMean),
			FormatFloatDet(r.PRIAL),
			FormatFloatDet(r.CondLWMean),
			FormatFloatDet(r.GMVOosLWMean),
		)
		_, _ = h.Write([]byte(line))
	}
	return fmt.Sprintf("0x%016x", h.Sum64())
}

func FileSHA256(path string) string {
	data, err := os.ReadFile(path)
	if err != nil {
		return ""
	}
	sum := sha256.Sum256(data)
	return hex.EncodeToString(sum[:])
}

func CountLogicLines(projectDir string) (total, catalog, nonCatalog int) {
	_ = filepath.WalkDir(projectDir, func(path string, d os.DirEntry, err error) error {
		if err != nil || d.IsDir() || !strings.HasSuffix(d.Name(), ".go") {
			return nil
		}
		data, err := os.ReadFile(path)
		if err != nil {
			return nil
		}
		inBlock := false
		inConst := false
		for _, raw := range strings.Split(string(data), "\n") {
			s := strings.TrimSpace(raw)
			if s == "" {
				continue
			}
			if inBlock {
				if strings.Contains(s, "*/") {
					inBlock = false
				}
				continue
			}
			if strings.HasPrefix(s, "/*") {
				if !strings.Contains(s, "*/") {
					inBlock = true
				}
				continue
			}
			if strings.HasPrefix(s, "//") {
				continue
			}
			total++
			if strings.HasPrefix(s, "const (") {
				inConst = true
				catalog++
				continue
			}
			if inConst {
				catalog++
				if s == ")" {
					inConst = false
				}
				continue
			}
			if strings.HasPrefix(s, "const ") {
				catalog++
				continue
			}
			nonCatalog++
		}
		return nil
	})
	return total, catalog, nonCatalog
}

func CountTheoryItems(docPath string) (total, unique int) {
	data, err := os.ReadFile(docPath)
	if err != nil {
		return 0, 0
	}
	inSec9 := false
	seen := make(map[string]bool)
	re := regexp.MustCompile(`^\d+\.\s+\*\*([^*]+)\*\*`)
	for _, raw := range strings.Split(string(data), "\n") {
		s := strings.TrimSpace(raw)
		if strings.HasPrefix(s, "## 9.") {
			inSec9 = true
			continue
		}
		if inSec9 && strings.HasPrefix(s, "## 10.") {
			break
		}
		if !inSec9 {
			continue
		}
		if m := re.FindStringSubmatch(s); m != nil {
			total++
			seen[strings.ToLower(strings.TrimSpace(m[1]))] = true
		}
	}
	return total, len(seen)
}

func WriteOutputs(outDir string, report any, rows []GridRow) error {
	if err := os.MkdirAll(outDir, 0o755); err != nil {
		return err
	}
	jBytes, err := json.MarshalIndent(report, "", "  ")
	if err != nil {
		return err
	}
	jBytes = append(jBytes, '\n')
	if err := os.WriteFile(filepath.Join(outDir, "results.json"), jBytes, 0o644); err != nil {
		return err
	}

	var buf bytes.Buffer
	gw, err := gzip.NewWriterLevel(&buf, gzip.BestCompression)
	if err != nil {
		return err
	}
	gw.Header.Name = ""
	w := bufio.NewWriter(gw)
	_, _ = w.WriteString("id,structure,p,T,c,delta_oracle_pop,delta_lw_mean,delta_lw_se,delta_oracle_sample_mean,abs_delta_err_mean,frob_s_mean,frob_lw_mean,frob_oracle_mean,prial,lambda_min_lw,cond_lw_mean,cond_s_mean,gmv_oos_true,gmv_oos_lw_mean,gmv_oos_s_mean\n")
	for _, r := range rows {
		line := fmt.Sprintf("%d,%s,%d,%d,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n",
			r.ID, r.Structure, r.P, r.T,
			FormatFloatDet(r.C), FormatFloatDet(r.DeltaOraclePop),
			FormatFloatDet(r.DeltaLWMean), FormatFloatDet(r.DeltaLWSE),
			FormatFloatDet(r.DeltaSampleMean), FormatFloatDet(r.AbsDeltaErrMean),
			FormatFloatDet(r.FrobSMean), FormatFloatDet(r.FrobLWMean),
			FormatFloatDet(r.FrobOracleMean), FormatFloatDet(r.PRIAL),
			FormatFloatDet(r.LambdaMinLW), FormatFloatDet(r.CondLWMean),
			FormatFloatDet(r.CondSMean), FormatFloatDet(r.GMVOosTrue),
			FormatFloatDet(r.GMVOosLWMean), FormatFloatDet(r.GMVOosSMean),
		)
		_, _ = w.WriteString(line)
	}
	if err := w.Flush(); err != nil {
		return err
	}
	if err := gw.Close(); err != nil {
		return err
	}
	return os.WriteFile(filepath.Join(outDir, "grid.csv.gz"), buf.Bytes(), 0o644)
}
