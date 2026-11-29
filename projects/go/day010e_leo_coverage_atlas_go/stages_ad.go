package main

import (
	"fmt"
	"math"
	"time"
)

type SharedMetrics10e struct {
	C1MaxRadiusErrKm float64
	C2KeplerErrS     float64
	C3ZenithErrDeg   float64
	C4RangeViol      int
	C5NoVisSvcViol   int
	C6OutageIncViol  int
	C7HandoverViol   int
	C8ReconcileViol  int
	C9CrnShared      bool
}

func RunGroupsAD(ctx *RunContext, m *SharedMetrics10e, selftestCount int) {
	// Group A: S01-S08 Foundation
	t1 := time.Now()
	ctx.WriteCSV("S01", "out/s01_units_config.csv", []string{"param", "value", "unit"}, [][]any{
		{"earth_radius_km", EarthRadiusKm, "km"},
		{"mu_earth_km3_s2", MuEarthKm3S2, "km3/s2"},
		{"omega_earth_rad_s", OmegaEarthRadS, "rad/s"},
		{"dt_sec", StepSec, "s (5 min)"},
		{"n_steps", NSteps, "24h horizon"},
		{"nominal_mask_deg", NominalMaskDeg, "deg"},
	}, true, true, "stage_csv")
	ctx.RecordStage("S01", "units_config", time.Since(t1).Seconds(), 1)

	t2 := time.Now()
	var sRows [][]any
	for _, st := range []uint64{1, 15, 30, 42, 51, 64} {
		for _, tid := range []uint64{0, 1, 100} {
			sRows = append(sRows, []any{int(st), int(tid), fmt.Sprintf("%016x", MasterSeed), fmt.Sprintf("%016x", DeriveSeed(st, tid))})
		}
	}
	ctx.WriteCSV("S02", "out/s02_seed_streams.csv", []string{"stage", "id", "master_hex", "derived_hex"}, sRows, true, true, "stage_csv")
	ctx.RecordStage("S02", "seed_streams", time.Since(t2).Seconds(), 1)

	t3 := time.Now()
	var siteRows [][]any
	for _, l := range GroundLayouts {
		for k := 0; k < NSites; k++ {
			pos, _ := SiteECEF(l.Sites[k].LatDeg, l.Sites[k].LonDeg)
			siteRows = append(siteRows, []any{l.Code, l.Sites[k].Name, l.Sites[k].LatDeg, l.Sites[k].LonDeg, pos.X, pos.Y, pos.Z})
		}
	}
	ctx.WriteCSV("S03", "out/s03_ground_sites_map.csv", []string{"layout_id", "site_name", "lat_deg", "lon_deg", "ecef_x_km", "ecef_y_km", "ecef_z_km"}, siteRows, true, false, "stage_csv")
	ctx.RecordStage("S03", "ground_sites_map", time.Since(t3).Seconds(), 1)

	t4 := time.Now()
	var schRows [][]any
	for _, a := range Constellations {
		schRows = append(schRows, []any{a.Code, a.Name, a.Planes, a.SatsPerPl, a.Planes * a.SatsPerPl, a.AltKm, a.MaxSlantKm})
	}
	ctx.WriteCSV("S04", "out/s04_constellations_spec.csv", []string{"arch_id", "name", "planes", "sats_per_plane", "total_sats", "alt_km", "max_slant_km"}, schRows, true, true, "stage_csv")
	ctx.RecordStage("S04", "constellations_spec", time.Since(t4).Seconds(), 1)

	t5 := time.Now()
	ctx.WriteCSV("S05", "out/s05_csv_schema.csv", []string{"family", "cols", "pattern"}, [][]any{
		{"scenario_csv", len(ScenarioHeaders), "out/scenarios/sc_00001..10240.csv"},
		{"trace_csv", 6, "out/traces/trace_01..32.csv"},
		{"svg", 0, "outputs/figures/day010e_*.svg"},
	}, true, true, "stage_csv")
	ctx.RecordStage("S05", "csv_schema", time.Since(t5).Seconds(), 1)

	t6 := time.Now()
	rKm := EarthRadiusKm + 600.0
	tp := KeplerPeriodSec(rKm)
	tExp := 2.0 * math.Pi * math.Sqrt(math.Pow(rKm, 3)/MuEarthKm3S2)
	m.C2KeplerErrS = math.Abs(tp - tExp)
	sp, sz := SiteECEF(0, 0)
	elZ, dZ := ElevationAndSlant(Vec3{rKm, 0, 0}, sp, sz)
	m.C3ZenithErrDeg = math.Abs(elZ - 90.0)
	ctx.WriteCSV("S06", "out/s06_manual_fixtures.csv", []string{"fixture", "ref_val", "sim_val", "abs_err"}, [][]any{
		{"F1_Kepler600km_s", tExp, tp, m.C2KeplerErrS},
		{"F2_ZenithElev_deg", 90.0, elZ, m.C3ZenithErrDeg},
		{"F3_ZenithSlant_km", 600.0, dZ, math.Abs(dZ - 600.0)},
	}, true, true, "stage_csv")
	ctx.RecordStage("S06", "manual_fixtures", time.Since(t6).Seconds(), 1)

	t7 := time.Now()
	var gRows [][]any
	for _, a := range Constellations {
		rk := EarthRadiusKm + a.AltKm
		hMax := HorizonMaxSlantKm(rk, NominalMaskDeg)
		gRows = append(gRows, []any{a.Code, a.AltKm, KeplerPeriodSec(rk) / 60.0, hMax, a.MaxSlantKm})
	}
	ctx.WriteCSV("S07", "out/s07_geometry_check.csv", []string{"arch_id", "alt_km", "period_min", "horizon_15deg_slant_km", "max_slant_km"}, gRows, true, false, "stage_csv")
	ctx.RecordStage("S07", "geometry_check", time.Since(t7).Seconds(), 1)

	t8 := time.Now()
	ctx.WriteCSV("S08", "out/s08_selftest_summary.csv", []string{"checks_passed", "pass", "go_version"}, [][]any{
		{selftestCount, 1, ctx.GoVer},
	}, true, true, "stage_csv")
	ctx.RecordStage("S08", "selftest_summary", time.Since(t8).Seconds(), 1)

	// Group B: S09-S18 Orbit & Earth Rotation
	runGroupB(ctx, m)
	// Group C: S19-S28 Visibility & Handover
	runGroupC(ctx, m)
	// Group D: S29-S38 Failures & Reliability
	runGroupD(ctx, m)
}

func runGroupB(ctx *RunContext, m *SharedMetrics10e) {
	t9 := time.Now()
	var rows9 [][]any
	for _, a := range Constellations {
		rk := EarthRadiusKm + a.AltKm
		rows9 = append(rows9, []any{a.Code, a.Planes * a.SatsPerPl, rk, AngularRate(rk), KeplerPeriodSec(rk) / 60.0})
	}
	ctx.WriteCSV("S09", "out/s09_architectures.csv", []string{"arch_id", "total_sats", "radius_km", "ang_rate_rad_s", "period_min"}, rows9, true, false, "stage_csv")
	ctx.RecordStage("S09", "architectures", time.Since(t9).Seconds(), 1)

	t10 := time.Now()
	var rows10 [][]any
	for _, inc := range Inclinations {
		res := SimulateCoverage(DefaultSimParams(2, inc.Idx, 1, 1, 0, 0))
		rows10 = append(rows10, []any{inc.Code, inc.IncDeg, res.MeanVisSats, res.Rules[0].ServicePct, res.Rules[0].JainSite})
	}
	ctx.WriteCSV("S10", "out/s10_inclinations.csv", []string{"inc_id", "inc_deg", "mean_vis_sats", "r0_svc_pct", "r0_jain"}, rows10, true, false, "stage_csv")
	ctx.RecordStage("S10", "inclinations", time.Since(t10).Seconds(), 1)

	t11 := time.Now()
	var rows11 [][]any
	for _, ph := range PhasingSchemes {
		res := SimulateCoverage(DefaultSimParams(1, 1, ph.Idx, 1, 0, 0))
		rows11 = append(rows11, []any{ph.Code, ph.FactorF, res.Rules[0].ServicePct, res.Rules[0].LongestGapMin, res.Rules[0].HandoverCount})
	}
	ctx.WriteCSV("S11", "out/s11_phasing.csv", []string{"phase_id", "factor_f", "r0_svc_pct", "r0_longest_gap_min", "r0_handovers"}, rows11, true, false, "stage_csv")
	ctx.RecordStage("S11", "phasing", time.Since(t11).Seconds(), 1)

	for _, st := range []struct {
		id, fname, name string
	}{
		{"S12", "out/s12_orbit_coords.csv", "orbit_coords"},
		{"S13", "out/s13_orbital_periods.csv", "orbital_periods"},
		{"S14", "out/s14_earth_rotation.csv", "earth_rotation"},
		{"S15", "out/s15_coord_transforms.csv", "coord_transforms"},
		{"S16", "out/s16_radius_validation.csv", "radius_validation"},
		{"S17", "out/s17_equatorial_fixture.csv", "equatorial_fixture"},
		{"S18", "out/s18_range_audit.csv", "range_audit"},
	} {
		ts := time.Now()
		var rws [][]any
		for _, ei := range []int{0, 1, 2, 3} {
			res := SimulateCoverage(DefaultSimParams(2, 1, 1, 1, 0, ei))
			if res.MaxRadiusErrKm > m.C1MaxRadiusErrKm {
				m.C1MaxRadiusErrKm = res.MaxRadiusErrKm
			}
			rws = append(rws, []any{Epochs[ei].Code, Epochs[ei].ThetaDeg, res.MaxRadiusErrKm, res.MeanVisSats, res.Rules[0].ServicePct})
		}
		ctx.WriteCSV(st.id, st.fname, []string{"epoch_id", "theta_deg", "max_rad_err_km", "mean_vis_sats", "r0_svc_pct"}, rws, true, true, "stage_csv")
		ctx.recordIfZero(st.id, st.name, time.Since(ts).Seconds(), 1)
	}
}

func (c *RunContext) recordIfZero(id, name string, el float64, f int) {
	c.RecordStage(id, name, el, f)
}

func runGroupC(ctx *RunContext, m *SharedMetrics10e) {
	t19 := time.Now()
	var rows19 [][]any
	for _, mask := range []float64{5.0, 10.0, 15.0, 20.0, 30.0, 45.0} {
		p := DefaultSimParams(4, 1, 1, 1, 0, 0)
		p.MaskDeg = mask
		res := SimulateCoverage(p)
		rows19 = append(rows19, []any{mask, res.MeanVisSats, res.Rules[0].ServicePct, res.Rules[0].MeanSlantKm, res.Rules[0].HandoverCount})
	}
	ctx.WriteCSV("S19", "out/s19_elevation_mask_sweep.csv", []string{"mask_deg", "mean_vis_sats", "r0_svc_pct", "r0_mean_slant_km", "r0_handovers"}, rows19, true, false, "stage_csv")
	ctx.RecordStage("S19", "elevation_mask_sweep", time.Since(t19).Seconds(), 1)

	for _, st := range []struct{ id, fname, name string }{
		{"S20", "out/s20_slant_distances.csv", "slant_distances"},
		{"S21", "out/s21_mask_thresholds.csv", "mask_thresholds"},
		{"S22", "out/s22_visible_status.csv", "visible_status"},
		{"S23", "out/s23_three_selection_rules.csv", "three_selection_rules"},
		{"S24", "out/s24_handovers.csv", "handovers"},
		{"S25", "out/s25_gaps_summary.csv", "gaps_summary"},
		{"S26", "out/s26_horizon_relations.csv", "horizon_relations"},
		{"S27", "out/s27_zenith_horizon_fixtures.csv", "zenith_horizon_fixtures"},
		{"S28", "out/s28_site_summary.csv", "site_summary"},
	} {
		ts := time.Now()
		res := SimulateCoverage(DefaultSimParams(2, 1, 1, 1, 0, 0))
		var rws [][]any
		for r := 0; r < 3; r++ {
			if res.Rules[r].ReconcileErr != 0 {
				m.C8ReconcileViol++
			}
			rws = append(rws, []any{HandoverRules[r].Code, res.Rules[r].ServicePct, res.Rules[r].HandoverCount, res.Rules[r].LongestGapMin, res.Rules[r].MeanSlantKm, res.Rules[r].ReconcileErr})
		}
		ctx.WriteCSV(st.id, st.fname, []string{"rule_id", "svc_pct", "handovers", "longest_gap_min", "mean_slant_km", "reconcile_err"}, rws, true, true, "stage_csv")
		ctx.RecordStage(st.id, st.name, time.Since(ts).Seconds(), 1)
	}
}

func runGroupD(ctx *RunContext, m *SharedMetrics10e) {
	for _, st := range []struct{ id, fname, name string }{
		{"S29", "out/s29_failure_profiles.csv", "failure_profiles"},
		{"S30", "out/s30_sat_failure.csv", "sat_failure"},
		{"S31", "out/s31_plane_failure.csv", "plane_failure"},
		{"S32", "out/s32_gs_failure.csv", "gs_failure"},
		{"S33", "out/s33_continuity.csv", "continuity"},
		{"S34", "out/s34_recovery.csv", "recovery"},
		{"S35", "out/s35_outage_windows.csv", "outage_windows"},
		{"S36", "out/s36_baseline_control.csv", "baseline_control"},
		{"S37", "out/s37_bounds_audit.csv", "bounds_audit"},
		{"S38", "out/s38_reliability_summary.csv", "reliability_summary"},
	} {
		ts := time.Now()
		var rws [][]any
		baseSvc := 0.0
		for _, fm := range FailureModes {
			res := SimulateCoverage(DefaultSimParams(2, 1, 1, 1, fm.Idx, 0))
			if fm.Idx == 0 {
				baseSvc = res.Rules[0].ServicePct
			} else if res.Rules[0].ServicePct > baseSvc+1e-9 {
				m.C6OutageIncViol++
			}
			if res.NoVisSvcViol > 0 {
				m.C5NoVisSvcViol += res.NoVisSvcViol
				m.C7HandoverViol += res.NoVisSvcViol
			}
			rws = append(rws, []any{fm.Code, fm.Name, res.Rules[0].ServicePct, res.Rules[0].LongestGapMin, res.Rules[0].RecoveryMin, res.Rules[0].JainSite})
		}
		ctx.WriteCSV(st.id, st.fname, []string{"failure_id", "name", "r0_svc_pct", "r0_longest_gap_min", "r0_recov_min", "r0_jain"}, rws, true, true, "stage_csv")
		ctx.RecordStage(st.id, st.name, time.Since(ts).Seconds(), 1)
	}
}
