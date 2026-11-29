package catalog

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
)

type FamilyCharter struct {
	FamilyID   int
	Code       string
	Name       string
	RoleCount  int
	Escalation string
}

var CanonicalFamilyCharters17 = [config.NumRoleFamilies]FamilyCharter{
	{0, "F00", "Operator Misi", 8, "F03->F04"},
	{1, "F01", "Navigasi", 8, "F02->F03"},
	{2, "F02", "Penentuan Orbit", 8, "F03->F13"},
	{3, "F03", "Analisis Konjungsi", 8, "F04->F08"},
	{4, "F04", "Perencana Manuver", 8, "F05->F07"},
	{5, "F05", "Sistem Propulsi", 8, "F07->F12"},
	{6, "F06", "Sensor & Pelacakan", 8, "F02->F13"},
	{7, "F07", "Pengelolaan Bahan Bakar", 8, "F00->F14"},
	{8, "F08", "Koordinasi Trafik", 8, "F04->F15"},
	{9, "F09", "Komunikasi", 8, "F08->F14"},
	{10, "F10", "Servicing & Removal", 8, "F08->F12"},
	{11, "F11", "Peluncuran", 8, "F03->F08"},
	{12, "F12", "Keselamatan", 8, "F08->F15"},
	{13, "F13", "Assurance Data", 8, "F03->F16"},
	{14, "F14", "Pengelolaan Layanan", 8, "F00->F16"},
	{15, "F15", "Kebijakan", 8, "F08->F16"},
	{16, "F16", "Audit", 8, "ALL->F00"},
}

func FormatFamilyCharters17CSV() string {
	var sb strings.Builder
	sb.WriteString("family_id,code,name,role_count,escalation\n")
	for _, fc := range CanonicalFamilyCharters17 {
		sb.WriteString(fmt.Sprintf("%d,%s,%q,%d,%s\n", fc.FamilyID, fc.Code, fc.Name, fc.RoleCount, fc.Escalation))
	}
	return sb.String()
}
