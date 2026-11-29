package stages

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/ioctx"
)

type StageSpec struct {
	ID    string
	Group string
	Title string
}

var CanonicalStages64 = [64]StageSpec{
	{"S01", "A", "config_and_units"},
	{"S02", "A", "seed_vector"},
	{"S03", "A", "role_catalog_104"},
	{"S04", "A", "entities_336"},
	{"S05", "A", "ecosystems_map_9"},
	{"S06", "A", "output_schema"},
	{"S07", "A", "role_fixture"},
	{"S08", "A", "selftest_summary"},
	{"S09", "B", "ecosystem_fixtures_9"},
	{"S10", "B", "truth_bench_S10"},
	{"S11", "B", "truth_bench_S11"},
	{"S12", "B", "truth_bench_S12"},
	{"S13", "B", "truth_bench_S13"},
	{"S14", "B", "truth_bench_S14"},
	{"S15", "B", "truth_bench_S15"},
	{"S16", "B", "truth_bench_S16"},
	{"S17", "B", "truth_bench_S17"},
	{"S18", "B", "truth_bench_S18"},
	{"S19", "C", "evidence_repro_S19"},
	{"S20", "C", "evidence_repro_S20"},
	{"S21", "C", "evidence_repro_S21"},
	{"S22", "C", "evidence_repro_S22"},
	{"S23", "C", "evidence_repro_S23"},
	{"S24", "C", "evidence_repro_S24"},
	{"S25", "C", "evidence_repro_S25"},
	{"S26", "C", "evidence_repro_S26"},
	{"S27", "C", "evidence_repro_S27"},
	{"S28", "C", "evidence_repro_S28"},
	{"S29", "D", "all_pairs_S29"},
	{"S30", "D", "all_pairs_S30"},
	{"S31", "D", "all_pairs_S31"},
	{"S32", "D", "all_pairs_S32"},
	{"S33", "D", "all_pairs_S33"},
	{"S34", "D", "all_pairs_S34"},
	{"S35", "D", "all_pairs_S35"},
	{"S36", "D", "all_pairs_S36"},
	{"S37", "D", "all_pairs_S37"},
	{"S38", "D", "reference_all_pairs_trace"},
	{"S39", "E", "policies_strategies"},
	{"S40", "E", "cost_audit"},
	{"S41", "E", "job_generator"},
	{"S42", "E", "job_count_check"},
	{"S43", "E", "parallel_exec"},
	{"S44", "E", "write_scenario_csvs"},
	{"S45", "E", "policy_aggregates"},
	{"S46", "E", "ecosystem_benchmarks_9"},
	{"S47", "E", "noise_sensitivity"},
	{"S48", "E", "factorial_manifest"},
	{"S49", "F", "sentinels_and_traces"},
	{"S50", "F", "crn_ensemble"},
	{"S51", "F", "crn_ci95"},
	{"S52", "F", "crn_paired_contrasts"},
	{"S53", "F", "sensitivity_S53"},
	{"S54", "F", "sensitivity_S54"},
	{"S55", "F", "sensitivity_S55"},
	{"S56", "F", "sensitivity_S56"},
	{"S57", "G", "svg_ecosystems_9"},
	{"S58", "G", "svg_role_network"},
	{"S59", "G", "svg_evidence_exchange"},
	{"S60", "G", "svg_challenge_bench"},
	{"S61", "G", "svg_policy_cmp"},
	{"S62", "G", "gallery_and_audit"},
	{"S63", "G", "workers_parity"},
	{"S64", "G", "criteria_and_vacuous"},
}

func FormatStageManifestCSV(stages []ioctx.StageMeta) string {
	var sb strings.Builder
	sb.WriteString("stage_id,group,name,elapsed_sec,files\n")
	for i, st := range stages {
		grp := "?"
		if i < len(CanonicalStages64) {
			grp = CanonicalStages64[i].Group
		}
		sb.WriteString(fmt.Sprintf("%s,%s,%s,%.6f,%d\n", st.ID, grp, st.Name, st.ElapsedSec, st.Files))
	}
	return sb.String()
}
