package ecosystems

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
)

type EcoTransferMatrix [config.NumEcosystems][config.NumEcosystems]float64

func ComputeEcoTransferMatrix(results []sim.ScenarioResult) EcoTransferMatrix {
	var mat EcoTransferMatrix
	var ecoVals [config.NumEcosystems]float64
	n := float64(len(results))
	if n == 0 {
		n = 1
	}
	for i := range results {
		r := &results[i]
		ecoVals[0] += EvaluateClimateSystems(r)
		ecoVals[1] += EvaluateOceanCryosphere(r)
		ecoVals[2] += EvaluateBiodiversityMethods(r)
		ecoVals[3] += EvaluateAgricultureTrials(r)
		ecoVals[4] += EvaluatePublicHealthModels(r)
		ecoVals[5] += EvaluateEnergySystems(r)
		ecoVals[6] += EvaluateMaterialsScience(r)
		ecoVals[7] += EvaluateAIComputing(r)
		ecoVals[8] += EvaluateDisasterResilience(r)
	}
	for e := 0; e < config.NumEcosystems; e++ {
		ecoVals[e] /= n
	}
	for i := 0; i < config.NumEcosystems; i++ {
		for j := 0; j < config.NumEcosystems; j++ {
			if i == j {
				mat[i][j] = ecoVals[i]
			} else {
				mat[i][j] = (ecoVals[i] + ecoVals[j]) * 0.5
			}
		}
	}
	return mat
}

func FormatEcoTransferMatrixCSV(mat EcoTransferMatrix) string {
	var sb strings.Builder
	sb.WriteString("from_eco")
	for j := 0; j < config.NumEcosystems; j++ {
		sb.WriteString("," + config.Ecosystems[j].Code)
	}
	sb.WriteByte('\n')
	for i := 0; i < config.NumEcosystems; i++ {
		sb.WriteString(config.Ecosystems[i].Code)
		for j := 0; j < config.NumEcosystems; j++ {
			sb.WriteString(fmt.Sprintf(",%.4f", mat[i][j]))
		}
		sb.WriteByte('\n')
	}
	return sb.String()
}
