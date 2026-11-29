package ecosystems

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
)

// TransferCoupling12x12 defines the synthetic cross-ecosystem encounter and
// transfer coupling intensity (in FP_SCALE = 10000) between primary ecosystem
// row i and secondary ecosystem column j.
var TransferCoupling12x12 = [config.NumEcosystems][config.NumEcosystems]int64{
	// E0    E1    E2    E3    E4    E5    E6    E7    E8    E9    E10   E11
	{9500, 4200, 3800, 3900, 3600, 7800, 1200, 600, 200, 200, 4100, 5200},    // E0 VLEO
	{4200, 9400, 5100, 5400, 6200, 7400, 1800, 800, 300, 250, 4500, 6100},    // E1 LEO Eq
	{3800, 5100, 9600, 8900, 7200, 7100, 2100, 900, 350, 300, 5200, 6400},    // E2 LEO Polar
	{3900, 5400, 8900, 9700, 7400, 7300, 2200, 950, 350, 300, 5100, 6600},    // E3 LEO SSO
	{3600, 6200, 7200, 7400, 9300, 7600, 2400, 1100, 400, 350, 4900, 6300},   // E4 LEO MidInc
	{7800, 7400, 7100, 7300, 7600, 9800, 5200, 3400, 2800, 2200, 6700, 7200}, // E5 Transfer
	{1200, 1800, 2100, 2200, 2400, 5200, 9100, 5600, 1900, 1500, 6100, 3200}, // E6 MEO Lower
	{600, 800, 900, 950, 1100, 3400, 5600, 9000, 2400, 1800, 5800, 2900},     // E7 MEO Nav
	{200, 300, 350, 350, 400, 2800, 1900, 2400, 9500, 7900, 4200, 5400},      // E8 GEO Ops
	{200, 250, 300, 300, 350, 2200, 1500, 1800, 7900, 9200, 3800, 6100},      // E9 GEO Graveyard
	{4100, 4500, 5200, 5100, 4900, 6700, 6100, 5800, 4200, 3800, 9400, 4100}, // E10 HEO
	{5200, 6100, 6400, 6600, 6300, 7200, 3200, 2900, 5400, 6100, 4100, 9600}, // E11 Servicing
}

// GetTransferCouplingFp returns the coupling between two orbital ecosystems.
func GetTransferCouplingFp(ecoA, ecoB int) int64 {
	if ecoA < 0 || ecoA >= config.NumEcosystems || ecoB < 0 || ecoB >= config.NumEcosystems {
		return 0
	}
	return TransferCoupling12x12[ecoA][ecoB]
}

// FormatTransferCouplingCSV exports the 12x12 transfer coupling matrix as CSV.
func FormatTransferCouplingCSV() string {
	var sb strings.Builder
	sb.WriteString("src_eco")
	for j := 0; j < config.NumEcosystems; j++ {
		sb.WriteString(fmt.Sprintf(",%s", config.Ecosystems[j].Code))
	}
	sb.WriteByte('\n')
	for i := 0; i < config.NumEcosystems; i++ {
		sb.WriteString(config.Ecosystems[i].Code)
		for j := 0; j < config.NumEcosystems; j++ {
			sb.WriteString(fmt.Sprintf(",%d", TransferCoupling12x12[i][j]))
		}
		sb.WriteByte('\n')
	}
	return sb.String()
}
