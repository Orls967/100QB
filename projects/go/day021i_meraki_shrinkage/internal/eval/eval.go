package eval

import (
	"fmt"
	"math"
)

const (
	StatusTercapai       = "tercapai"
	StatusSebagian       = "sebagian"
	StatusBelumTercapai  = "belum tercapai"
	StatusHampa          = "hampa"
	StatusBelumDiketahui = "belum diketahui"
)

type VacuousFlag struct {
	Criterion string `json:"criterion"`
	Trigger   string `json:"trigger"`
}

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

type CriteriaSummary struct {
	Total          int `json:"total"`
	Tercapai       int `json:"tercapai"`
	Sebagian       int `json:"sebagian"`
	BelumTercapai  int `json:"belum_tercapai"`
	Hampa          int `json:"hampa"`
	BelumDiketahui int `json:"belum_diketahui"`
}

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

// EvaluateCriterion is the single QNT-11 evaluation function mapping measured & threshold to 5 valid statuses.
func EvaluateCriterion(measured, threshold float64, cmp string, partialOK, isVacuous bool) string {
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
