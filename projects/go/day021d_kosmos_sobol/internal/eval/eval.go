package eval

import (
	"fmt"
	"math"
)

// Valid status values (UMM-02).
const (
	StatusTercapai       = "tercapai"
	StatusSebagian       = "sebagian"
	StatusBelumTercapai  = "belum tercapai"
	StatusHampa          = "hampa"
	StatusBelumDiketahui = "belum diketahui"
)

// VacuousFlag records a QNT-14 vacuousness trigger.
type VacuousFlag struct {
	Criterion string `json:"criterion"`
	Trigger   string `json:"trigger"`
}

// CriterionResult represents one evaluated criterion entry in results.json.
type CriterionResult struct {
	ID          string   `json:"id"`
	Name        string   `json:"name"`
	Status      string   `json:"status"`
	Measured    float64  `json:"measured"`
	Threshold   float64  `json:"threshold"`
	Kind        string   `json:"kind,omitempty"`
	AnchorValue *float64 `json:"anchor_value,omitempty"`
	Estimate    *float64 `json:"estimate,omitempty"`
	AbsError    *float64 `json:"abs_error,omitempty"`
	Tolerance   *float64 `json:"tolerance,omitempty"`
	Method      string   `json:"method,omitempty"`
	SE          *float64 `json:"se,omitempty"`
	SEFloor     *float64 `json:"se_floor,omitempty"`
	TStat       *float64 `json:"t_stat,omitempty"`
	CohenD      *float64 `json:"cohen_d,omitempty"`
	Detail      string   `json:"detail,omitempty"`
}

// CriteriaSummary counts statuses across all criteria (QNT-12).
type CriteriaSummary struct {
	Total          int `json:"total"`
	Tercapai       int `json:"tercapai"`
	Sebagian       int `json:"sebagian"`
	BelumTercapai  int `json:"belum_tercapai"`
	Hampa          int `json:"hampa"`
	BelumDiketahui int `json:"belum_diketahui"`
}

// CheckVacuous tests QNT-14 triggers: se < seFloor, |tStat| > 1e3, |cohenD| > 50.
func CheckVacuous(se, seFloor, tStat, cohenD float64) (bool, string) {
	if se < seFloor {
		return true, fmt.Sprintf("se=%.3e < se_floor=%.3e", se, seFloor)
	}
	if math.Abs(tStat) > 1e3 {
		return true, fmt.Sprintf("|t_stat|=%.3e > 1e3", math.Abs(tStat))
	}
	if math.Abs(cohenD) > 50.0 {
		return true, fmt.Sprintf("|cohen_d|=%.3e > 50", math.Abs(cohenD))
	}
	return false, ""
}

// EvaluateThreshold maps a measured value, threshold, and comparison mode ("le", "ge", "eq")
// plus optional partial condition and vacuousness flag into one of the 5 UMM-02 statuses (QNT-11).
func EvaluateThreshold(measured, threshold float64, cmp string, partialOK bool, isVacuous bool) string {
	if math.IsNaN(measured) || math.IsNaN(threshold) {
		return StatusBelumDiketahui
	}
	if isVacuous {
		return StatusHampa
	}
	var pass bool
	switch cmp {
	case "le":
		pass = measured <= threshold
	case "ge":
		pass = measured >= threshold
	case "eq":
		pass = measured == threshold
	default:
		return StatusBelumDiketahui
	}
	if pass {
		return StatusTercapai
	}
	if partialOK {
		return StatusSebagian
	}
	return StatusBelumTercapai
}

// SummarizeCriteria computes CriteriaSummary directly from the evaluated criteria slice (QNT-12).
func SummarizeCriteria(criteria []CriterionResult) CriteriaSummary {
	s := CriteriaSummary{Total: len(criteria)}
	for _, c := range criteria {
		switch c.Status {
		case StatusTercapai:
			s.Tercapai++
		case StatusSebagian:
			s.Sebagian++
		case StatusBelumTercapai:
			s.BelumTercapai++
		case StatusHampa:
			s.Hampa++
		default:
			s.BelumDiketahui++
		}
	}
	return s
}

func FloatPtr(v float64) *float64 {
	return &v
}
