package stages

import (
	"fmt"
	"strings"
)

// StageSpec describes one canonical stage in the 64-stage execution pipeline.
type StageSpec struct {
	Code      string
	Phase     string
	Title     string
	Artifact  string
	Invariant string
}

// CanonicalStages64 lists all 64 pipeline stages (S01..S64).
var CanonicalStages64 = [64]StageSpec{
	{"S01", "A", "Verify Constants & Scale", "s01_constants.csv", "432 entities, 136 roles, 12 ecosystems, 256 steps"},
	{"S02", "A", "PRNG SplitMix64 Validation", "s02_rng_check.csv", "Deterministic 64-bit stream"},
	{"S03", "A", "Fixed-Point Arithmetic Bounds", "s03_fp_bounds.csv", "FP_SCALE=10000 overflow-free"},
	{"S04", "A", "Orbit Propagation Fixtures", "s04_orbit_fixtures.csv", "5 hand-computed orbit fixtures"},
	{"S05", "A", "Covariance Realism Check", "s05_cov_realism.csv", "Positive-definite uncertainty bounds"},
	{"S06", "A", "Catalog 136 Canonical Roles", "s06_roles_136.csv", "17 families x 8 roles"},
	{"S07", "A", "Catalog 432 Orbital Entities", "s07_entities_432.csv", "36 entities per ecosystem"},
	{"S08", "A", "Role-Ecosystem Authority Matrix", "s08_role_eco_matrix.csv", "17x12 matrix valid"},
	{"S09", "A", "Ecosystem Transfer Coupling", "s09_eco_transfer_12x12.csv", "12x12 coupling symmetric/bounded"},
	{"S10", "A", "Registry Completeness Audit", "s10_registry_audit.csv", "Zero unused roles"},
	{"S11", "B", "Compatibility Matrix 136x136", "s11_compat_136x136.csv", "All 18496 pairs populated"},
	{"S12", "B", "Family Escalation Rules 17x17", "s12_family_rules_289.csv", "All 289 rules active"},
	{"S13", "B", "PairBitmap Zero-Init Audit", "s13_bitmap_init.csv", "2916 uint64 words clean"},
	{"S14", "B", "All-Pairs Screening Dry Run", "s14_all_pairs_dry.csv", "186192 pairs, 0 missing, 0 self"},
	{"S15", "B", "Reference All-Pairs Trace", "traces/ref_all_pairs_186192.csv", "186192 directed pair rows"},
	{"S16", "B", "Zero-Threat Control Baseline", "s16_zero_ctrl.csv", "ManeuversDone==0"},
	{"S17", "B", "Head-On Risk Ordering", "s17_headon_order.csv", "EP3 > EP1 risk"},
	{"S18", "B", "Storm Uncertainty Stress", "s18_storm_stress.csv", "W4 > W0 uncertainty"},
	{"S19", "B", "Federated Coordination Gain", "s19_coord_gain.csv", "CP3 > CP0 post-CAM drop"},
	{"S20", "B", "Fuel Budget Trade-off", "s20_fuel_tradeoff.csv", "FB0 denials >= FB3 denials"},
	{"S21", "C", "VLEO Drag-Sensitive Benchmark", "s21_eco0_vleo.csv", "Decay penalty bounded"},
	{"S22", "C", "LEO Equatorial Benchmark", "s22_eco1_leo_eq.csv", "Low-inc encounter load"},
	{"S23", "C", "LEO Polar Crossing Benchmark", "s23_eco2_leo_polar.csv", "High-lat crossing risk"},
	{"S24", "C", "LEO Sun-Synchronous Benchmark", "s24_eco3_leo_sso.csv", "SSO maneuver rate"},
	{"S25", "C", "LEO Mid-Inclination Benchmark", "s25_eco4_leo_mid.csv", "Plane crossing frequency"},
	{"S26", "C", "LEO Transfer Corridor Benchmark", "s26_eco5_leo_xfer.csv", "Injection phase risk"},
	{"S27", "C", "MEO Lower Band Benchmark", "s27_eco6_meo_low.csv", "MEO coordination cost"},
	{"S28", "C", "MEO Navigation Band Benchmark", "s28_eco7_meo_nav.csv", "Nav service availability"},
	{"S29", "C", "GEO Operational Arc Benchmark", "s29_eco8_geo_ops.csv", "GEO slot conflict"},
	{"S30", "C", "GEO Disposal/Graveyard Benchmark", "s30_eco9_geo_disp.csv", "Disposal compliance"},
	{"S31", "C", "HEO/Eccentric Benchmark", "s31_eco10_heo.csv", "Repeated eccentric encounters"},
	{"S32", "C", "Servicing Corridor Benchmark", "s32_eco11_serv.csv", "Servicing fuel efficiency"},
	{"S33", "D", "Factorial Design Generation", "s33_design_40960.csv", "8x5x4x4x4x16 = 40960"},
	{"S34", "D", "Parallel Worker Pool Execution", "s34_exec_summary.csv", "All 40960 scenarios complete"},
	{"S35", "D", "All-Pairs Bitmap Verification", "s35_all_pairs_audit.csv", "0 failures across 40960"},
	{"S36", "D", "Worker Parity Verification", "s36_worker_parity.csv", "1/2/4/8 workers identical"},
	{"S37", "D", "CRN 64-Replication Contrasts", "s37_crn_contrasts.csv", "Paired CI computed"},
	{"S38", "D", "Scenario Shard CSV Export", "scenarios/", "40960 scenario files"},
	{"S39", "E", "Global Summary Aggregation", "s39_global_summary.csv", "Mean/SD/Median/IQR"},
	{"S40", "E", "Encounter Profile Breakdown", "s40_enc_profiles.csv", "8 profiles summarized"},
	{"S41", "E", "Weather Regime Breakdown", "s41_weather_regimes.csv", "5 regimes summarized"},
	{"S42", "E", "Uncertainty Level Breakdown", "s42_uncert_levels.csv", "4 levels summarized"},
	{"S43", "E", "Fuel Budget Breakdown", "s43_fuel_budgets.csv", "4 budgets summarized"},
	{"S44", "E", "Coordination Policy Breakdown", "s44_coord_policies.csv", "4 policies summarized"},
	{"S45", "E", "Traffic Mix Breakdown", "s45_traffic_mixes.csv", "16 mixes summarized"},
	{"S46", "E", "Ecosystem & Domain Summaries", "s46_ecosystems_summary_12.csv", "12 ecosystems + domain CSVs"},
	{"S47", "E", "Role Family Activity Audit", "s47_role_activity.csv", "17 families active"},
	{"S48", "E", "Sentinel 32 Entity Traces", "s48_sentinels_32.csv", "32 sentinels tracked"},
	{"S49", "E", "Fuel vs Safety Pareto Frontier", "s49_pareto_frontier.csv", "Non-dominated policies"},
	{"S50", "E", "CDM Protocol Integrity Check", "s50_cdm_protocol.csv", "Checksum verified"},
	{"S51", "E", "Vacuousness Gate Evaluation", "s51_vacuous_gate.csv", "vacuous_flags == []"},
	{"S52", "E", "CRN Global Paired Contrasts", "s52_crn_global_contrasts.csv", "Positive CAM drop"},
	{"S53", "F", "Overview Atlas SVG Charts", "figures/overview_*.svg", "Valid XML <= 15 KB"},
	{"S54", "F", "Ecosystem Atlas SVG Panels", "figures/eco_*.svg", "12 ecosystem panels"},
	{"S55", "F", "Policy & Trade-off SVG Charts", "figures/policy_*.svg", "Pareto & weather charts"},
	{"S56", "F", "Scenario-Level SVG Atlas", "figures/sc_*.svg", ">= 2688 total SVGs"},
	{"S57", "F", "SVG XML & Size Validation", "s57_svg_audit.csv", "0 invalid or >15KB SVGs"},
	{"S58", "G", "Static HTML Gallery Build", "atlas_index.html", "0 broken local links"},
	{"S59", "G", "Artifact File Count Audit", "s59_file_audit.csv", ">= 43000 total files"},
	{"S60", "G", "Determinism Digest Calculation", "s60_digests.csv", "FNV1a CSV & SVG hashes"},
	{"S61", "G", "Timing & Throughput Report", "s61_timing.csv", "Scenarios/sec & pairs/sec"},
	{"S62", "G", "Cross-Ecosystem Transfer Summary", "s62_transfer_summary.csv", "12x12 risk coupling"},
	{"S63", "G", "Final Results JSON Export", "results.json", "Machine-readable proof"},
	{"S64", "G", "Stage Manifest & Closure", "s64_stage_manifest.csv", "64/64 stages PASS"},
}

// FormatStageManifestCSV exports all 64 canonical stage definitions as CSV.
func FormatStageManifestCSV() string {
	var sb strings.Builder
	sb.WriteString("stage_code,phase,title,artifact,invariant\n")
	for _, st := range CanonicalStages64 {
		sb.WriteString(fmt.Sprintf("%s,%s,%q,%s,%q\n", st.Code, st.Phase, st.Title, st.Artifact, st.Invariant))
	}
	return sb.String()
}
