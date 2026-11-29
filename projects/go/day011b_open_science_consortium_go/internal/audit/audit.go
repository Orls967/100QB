package audit

import (
	"os"
	"path/filepath"
	"strings"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/benchmark"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/svg"
)

type DirectoryAudit struct {
	TotalFilesOnDisk   int
	ScenarioCSVs       int
	SvgFiles           int
	BadSvgXML          int
	OversizedSVGs      int
	EmptyFiles         int
	BrokenGalleryLinks int
	Passed             bool
	Flags              []string
}

func AuditOutputDirectory(outDir string, ecoReports []benchmark.EcoBenchmarkReport) DirectoryAudit {
	var aud DirectoryAudit
	if _, err := os.Stat(outDir); err != nil {
		aud.Flags = append(aud.Flags, "MISSING_OUT_DIR")
		return aud
	}

	_ = filepath.Walk(outDir, func(path string, info os.FileInfo, err error) error {
		if err != nil || info.IsDir() {
			return nil
		}
		aud.TotalFilesOnDisk++
		if info.Size() == 0 {
			aud.EmptyFiles++
		}
		rel, _ := filepath.Rel(outDir, path)
		rel = filepath.ToSlash(rel)
		if strings.HasPrefix(rel, "figures/") && strings.HasSuffix(rel, ".svg") {
			aud.SvgFiles++
			data, rerr := os.ReadFile(path)
			if rerr != nil {
				aud.BadSvgXML++
				return nil
			}
			if len(data) > 15360 {
				aud.OversizedSVGs++
			}
			if !svg.ValidateSVGXML(string(data)) {
				aud.BadSvgXML++
			}
		} else if strings.HasPrefix(rel, "scenarios/") && strings.HasSuffix(rel, ".csv") {
			aud.ScenarioCSVs++
		}
		return nil
	})

	galPath := filepath.Join(outDir, "atlas_index.html")
	if data, err := os.ReadFile(galPath); err == nil {
		html := string(data)
		pos := 0
		for {
			idx := strings.Index(html[pos:], "src=\"")
			if idx < 0 {
				break
			}
			start := pos + idx + 5
			end := strings.IndexByte(html[start:], '"')
			if end < 0 {
				break
			}
			link := html[start : start+end]
			if _, serr := os.Stat(filepath.Join(outDir, link)); serr != nil {
				aud.BrokenGalleryLinks++
			}
			pos = start + end + 1
		}
	} else {
		aud.Flags = append(aud.Flags, "MISSING_GALLERY_HTML")
	}

	for _, er := range ecoReports {
		if !er.NonConstant {
			aud.Flags = append(aud.Flags, "CONSTANT_ECO_"+er.Code)
		}
	}
	if aud.EmptyFiles > 0 {
		aud.Flags = append(aud.Flags, "EMPTY_FILES_FOUND")
	}
	if aud.BadSvgXML > 0 {
		aud.Flags = append(aud.Flags, "BAD_SVG_XML")
	}
	if aud.OversizedSVGs > 0 {
		aud.Flags = append(aud.Flags, "OVERSIZED_SVG")
	}
	if aud.BrokenGalleryLinks > 0 {
		aud.Flags = append(aud.Flags, "BROKEN_GALLERY_LINK")
	}
	aud.Passed = len(aud.Flags) == 0
	return aud
}
