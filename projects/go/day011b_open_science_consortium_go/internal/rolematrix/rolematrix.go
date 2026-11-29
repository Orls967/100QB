package rolematrix

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/registry"
)

type FamilyEcoMatrix struct {
	Counts      [config.NumRoleFamilies][config.NumEcosystems]int
	CapSumFp    [config.NumRoleFamilies][config.NumEcosystems]int64
	FamilyTotal [config.NumRoleFamilies]int
	ActiveCells int
}

func BuildFamilyEcoMatrix(reg *registry.Registry) FamilyEcoMatrix {
	var mat FamilyEcoMatrix
	for i := 0; i < config.NumEntities; i++ {
		e := &reg.Entities[i]
		f := reg.Roles[e.RoleID].FamilyID
		ec := e.EcosystemID
		if mat.Counts[f][ec] == 0 {
			mat.ActiveCells++
		}
		mat.Counts[f][ec]++
		mat.CapSumFp[f][ec] += e.CapacityFp
		mat.FamilyTotal[f]++
	}
	return mat
}

func FormatFamilyEcoMatrixCSV(mat FamilyEcoMatrix) string {
	var sb strings.Builder
	sb.WriteString("family_id,total_entities")
	for e := 0; e < config.NumEcosystems; e++ {
		sb.WriteString("," + config.Ecosystems[e].Code)
	}
	sb.WriteString(",active_ecosystems\n")
	for f := 0; f < config.NumRoleFamilies; f++ {
		active := 0
		sb.WriteString(fmt.Sprintf("%d,%d", f, mat.FamilyTotal[f]))
		for e := 0; e < config.NumEcosystems; e++ {
			sb.WriteString(fmt.Sprintf(",%d", mat.Counts[f][e]))
			if mat.Counts[f][e] > 0 {
				active++
			}
		}
		sb.WriteString(fmt.Sprintf(",%d\n", active))
	}
	return sb.String()
}
