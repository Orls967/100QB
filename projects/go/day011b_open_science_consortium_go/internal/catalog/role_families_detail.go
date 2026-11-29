package catalog

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
)

type RoleFamilyCharter struct {
	FamilyID       int
	Code           string
	Name           string
	RoleCount      int
	PrimaryAction  string
	EscalationPath string
	MinUsageTarget int
}

var CanonicalFamilyCharters = [config.NumRoleFamilies]RoleFamilyCharter{
	{0, "F00", "Perencanaan Riset", 8, "PROPOSE_CLAIM", "F01->F06", 24},
	{1, "F01", "Desain Eksperimen", 8, "DESIGN_ARM", "F03->F06", 24},
	{2, "F02", "Pengumpulan Data & Instrumentasi", 8, "INGEST_SIGNAL", "F05->F07", 24},
	{3, "F03", "Statistik & Metode Kausal", 8, "AUDIT_INFERENCE", "F06->F07", 24},
	{4, "F04", "Perangkat Lunak & Komputasi", 8, "PIN_ENV", "F07->F05", 24},
	{5, "F05", "Kurasi Data & Metadata", 8, "CURATE_FAIR", "F10->F12", 24},
	{6, "F06", "Peer Review", 8, "SCORE_REVIEW", "F07->F10", 24},
	{7, "F07", "Replikasi & Verifikasi", 8, "RUN_REPLICATION", "F08->F12", 24},
	{8, "F08", "Etika & Integritas", 8, "FLAG_ANOMALY", "F09->F10", 24},
	{9, "F09", "Pendanaan & Tata Kelola", 8, "ALLOCATE_GRANT", "F11->F12", 24},
	{10, "F10", "Penerbitan & Komunikasi", 8, "PUBLISH_PREPRINT", "F12->F00", 24},
	{11, "F11", "Operasi Laboratorium/Lapangan", 8, "SCHEDULE_LAB", "F02->F07", 24},
	{12, "F12", "Liaison & Koordinasi Lintas Ekosistem", 8, "SYNC_CONSORTIUM", "ALL->F00", 24},
}

func FormatFamilyChartersCSV() string {
	var sb strings.Builder
	sb.WriteString("family_id,code,name,role_count,primary_action,escalation_path,min_usage_target\n")
	for _, fc := range CanonicalFamilyCharters {
		sb.WriteString(fmt.Sprintf("%d,%s,%q,%d,%s,%s,%d\n",
			fc.FamilyID, fc.Code, fc.Name, fc.RoleCount, fc.PrimaryAction, fc.EscalationPath, fc.MinUsageTarget))
	}
	return sb.String()
}
