package rolematrix

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/catalog"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
)

// FamilyEcosystemAuthority17x12 defines the synthetic coordination authority
// weight (in FP_SCALE = 10000) for each of the 17 role families across each
// of the 12 orbital ecosystems.
var FamilyEcosystemAuthority17x12 = [config.NumRoleFamilies][config.NumEcosystems]int64{
	// E0    E1    E2    E3    E4    E5    E6    E7    E8    E9    E10   E11
	{8400, 8200, 8300, 8500, 8100, 8600, 7900, 8800, 9100, 7400, 8000, 8900}, // F00 Operator Misi
	{7600, 7400, 7800, 7900, 7500, 8200, 8400, 9600, 8500, 6800, 8100, 8300}, // F01 Navigasi
	{8900, 8100, 8400, 8600, 8200, 9100, 7800, 8200, 8600, 7900, 9200, 8500}, // F02 Penentuan Orbit
	{8500, 8800, 9300, 9400, 9000, 9200, 8100, 8300, 8700, 8200, 9100, 8800}, // F03 Analisis Konjungsi
	{8700, 8400, 8900, 9100, 8600, 9000, 7700, 8100, 8400, 7600, 8500, 9200}, // F04 Perencana Manuver
	{9200, 7900, 8100, 8200, 7800, 8800, 7200, 7400, 8100, 7900, 8300, 9100}, // F05 Sistem Propulsi
	{8100, 8300, 8800, 8700, 8400, 8600, 7900, 7700, 8300, 8600, 8900, 8400}, // F06 Sensor & Pelacakan
	{9000, 7800, 8000, 8200, 7700, 8500, 7400, 7600, 8800, 8900, 8200, 9300}, // F07 Pengelolaan Bahan Bakar
	{8200, 8600, 9100, 9200, 8800, 9400, 8300, 8500, 9300, 8700, 8400, 9500}, // F08 Koordinasi Trafik
	{7400, 7900, 8000, 8100, 7800, 8200, 8000, 8700, 9200, 7100, 7600, 8600}, // F09 Komunikasi
	{6800, 7100, 7300, 7500, 7200, 7900, 6900, 6800, 8400, 9600, 6700, 9800}, // F10 Servicing & Removal
	{7900, 8200, 8300, 8400, 8100, 9700, 7200, 7000, 7500, 6900, 7800, 7700}, // F11 Peluncuran
	{8600, 8500, 8900, 9000, 8700, 9300, 8200, 8900, 9100, 9400, 8600, 9200}, // F12 Keselamatan
	{7800, 8000, 8200, 8300, 8000, 8400, 8100, 8600, 8500, 8300, 8400, 8200}, // F13 Assurance Data
	{7700, 8100, 8000, 8200, 7900, 7800, 8300, 9500, 9400, 7000, 7500, 8400}, // F14 Pengelolaan Layanan
	{7300, 7600, 7800, 7900, 7700, 8100, 7800, 8200, 9000, 9500, 7600, 8500}, // F15 Kebijakan
	{8000, 8000, 8000, 8000, 8000, 8000, 8000, 8000, 8000, 8800, 8000, 8700}, // F16 Audit
}

// AuthorityWeightFp returns the authority weight for (familyID, ecoID).
func AuthorityWeightFp(familyID, ecoID int) int64 {
	if familyID < 0 || familyID >= config.NumRoleFamilies || ecoID < 0 || ecoID >= config.NumEcosystems {
		return 0
	}
	return FamilyEcosystemAuthority17x12[familyID][ecoID]
}

// ValidateMatrix verifies every cell is within [5000, 10000].
func ValidateMatrix() error {
	for f := 0; f < config.NumRoleFamilies; f++ {
		for e := 0; e < config.NumEcosystems; e++ {
			v := FamilyEcosystemAuthority17x12[f][e]
			if v < 5000 || v > config.FpScale {
				return fmt.Errorf("invalid authority weight at F%02d/E%d: %d", f, e, v)
			}
		}
	}
	return nil
}

// FormatMatrixCSV formats the 17x12 authority matrix as CSV.
func FormatMatrixCSV() string {
	var sb strings.Builder
	sb.WriteString("family_code,family_name")
	for e := 0; e < config.NumEcosystems; e++ {
		sb.WriteString(fmt.Sprintf(",%s", config.Ecosystems[e].Code))
	}
	sb.WriteByte('\n')
	for f := 0; f < config.NumRoleFamilies; f++ {
		fc := catalog.CanonicalFamilyCharters17[f]
		sb.WriteString(fmt.Sprintf("%s,%q", fc.Code, fc.Name))
		for e := 0; e < config.NumEcosystems; e++ {
			sb.WriteString(fmt.Sprintf(",%d", FamilyEcosystemAuthority17x12[f][e]))
		}
		sb.WriteByte('\n')
	}
	return sb.String()
}
