package stages

import (
	"fmt"
	"strings"
	"time"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/benchmark"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/catalog"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/interaction"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/ioctx"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/maneuver"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/orbit"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/registry"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/risk"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/rng"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/selftest"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

func RunStagesAD(ctx *ioctx.RunContext, m *ioctx.SharedMetrics11c, st selftest.Outcome) {
	reg := &registry.CanonicalRegistry
	var scratch sim.SimScratch

	// S01: Config & units
	t0 := time.Now()
	ctx.WriteCSV("s01_config_units.csv", fmt.Sprintf(
		"param,value\nentities,%d\nroles,%d\nrole_families,%d\necosystems,%d\nsteps,%d\ndirected_pairs,%d\nscenarios,%d\nfp_scale,%d\n",
		config.NumEntities, config.NumRoles, config.NumRoleFamilies, config.NumEcosystems,
		config.NumSteps, config.DirectedPairs, config.NumScenarios, config.FpScale), true)
	ctx.AddStage("S01", "config_and_units", time.Since(t0).Seconds(), 1)

	// S02: Seed vector
	t0 = time.Now()
	prng := rng.NewSplitMix64(0x11C02026)
	var sb strings.Builder
	sb.WriteString("step,u64_hex,fp_unit\n")
	for i := 0; i < 8; i++ {
		u := prng.NextU64()
		sb.WriteString(fmt.Sprintf("%d,%s,%s\n", i, rng.HexU64(u), rng.FmtFp4(int64(u%uint64(config.FpScale+1)))))
	}
	ctx.WriteCSV("s02_seed_vector.csv", sb.String(), true)
	ctx.AddStage("S02", "seed_vector", time.Since(t0).Seconds(), 1)

	// S03: 136-role catalog & 17 family charters
	t0 = time.Now()
	sb.Reset()
	sb.WriteString("role_id,code,family_id,family_name,role_name,usage_count,actions,jobdesk\n")
	for _, r := range reg.Roles {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%q,%s,%d,%q,%q\n",
			r.ID, r.Code, r.FamilyID, r.FamilyName, r.Name, reg.RoleUsage[r.ID], r.AllowedActions, r.Jobdesk))
	}
	ctx.WriteCSV("s03_role_catalog_136.csv", sb.String(), true)
	ctx.WriteCSV("s03_role_families_17.csv", catalog.FormatFamilyCharters17CSV(), true)
	ctx.AddStage("S03", "role_catalog_136", time.Since(t0).Seconds(), 2)

	// S04: 432 entities
	t0 = time.Now()
	sb.Reset()
	sb.WriteString("id,entity_id,ecosystem_id,ecosystem_code,role_id,role_code,alt_km,inc_deg,uncert,fuel_cap,priority\n")
	for _, e := range reg.Entities {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%s,%d,%s,%d,%s,%s,%s,%s\n",
			e.ID, e.EntityID, e.EcosystemID, config.Ecosystems[e.EcosystemID].Code, e.RoleID, reg.Roles[e.RoleID].Code,
			e.AltKm, rng.FmtFp4(e.IncDegFp), rng.FmtFp4(e.UncertFp), rng.FmtFp4(e.FuelCapFp), rng.FmtFp4(e.PriorityFp)))
	}
	ctx.WriteCSV("s04_entities_432.csv", sb.String(), true)
	ctx.AddStage("S04", "entities_432", time.Since(t0).Seconds(), 1)

	// S05: 12 orbital ecosystems map
	t0 = time.Now()
	sb.Reset()
	sb.WriteString("ecosystem_id,code,name,entity_count,primary_metric,nom_alt_km,goal\n")
	for _, ec := range config.Ecosystems {
		sb.WriteString(fmt.Sprintf("%d,%s,%q,%d,%s,%d,%q\n", ec.ID, ec.Code, ec.Name, ec.EntityCount, ec.PrimaryMetric, ec.NomAltKm, ec.Goal))
	}
	ctx.WriteCSV("s05_ecosystems_map_12.csv", sb.String(), true)
	ctx.AddStage("S05", "ecosystems_map_12", time.Since(t0).Seconds(), 1)

	// S06: Output schema
	t0 = time.Now()
	ctx.WriteCSV("s06_output_schema.csv", "column,type,unit,description\nscenario_id,string,id,sc_00000..sc_40959\nobserved_pairs,int,pairs,Must equal 186192\nmissing_pairs,int,pairs,Must equal 0\nself_pairs,int,pairs,Must equal 0\n", true)
	ctx.AddStage("S06", "output_schema", time.Since(t0).Seconds(), 1)

	// S07: Orbit hand-computed fixtures
	t0 = time.Now()
	ctx.WriteCSV("s07_orbit_fixtures.csv", orbit.FormatOrbitFixturesCSV(orbit.VerifyOrbitFixtures()), true)
	ctx.AddStage("S07", "orbit_fixtures", time.Since(t0).Seconds(), 1)

	// S08: Selftest summary
	t0 = time.Now()
	ctx.WriteCSV("s08_selftest_summary.csv", fmt.Sprintf("all_ok,rng_ref_hex,observed_pairs,missing_pairs,self_pairs,zero_ctrl_maneuvers\n%t,%s,%d,%d,%d,%d\n",
		st.AllOK, rng.HexU64(st.RngRefU64), st.ObservedPairs, st.MissingPairs, st.SelfPairs, st.ZeroCtrlManeuver), true)
	ctx.AddStage("S08", "selftest_summary", time.Since(t0).Seconds(), 1)

	// S09: 12 ecosystem fixtures & weather thresholds
	t0 = time.Now()
	ctx.WriteCSV("s09_ecosystem_fixtures_12.csv", benchmark.FormatEcoFixturesCSV(benchmark.RunEcosystemFixtures(reg)), true)
	ctx.WriteCSV("s09_weather_thresholds.csv", risk.FormatRiskThresholdsCSV(), true)
	ctx.AddStage("S09", "ecosystem_fixtures_12", time.Since(t0).Seconds(), 2)

	// S10..S18: Group B — Orbit propagation & space weather
	for s := 10; s <= 18; s++ {
		t0 = time.Now()
		id := fmt.Sprintf("S%02d", s)
		ep := (s - 10) % config.NumEncProfiles
		wr := (s - 10) % config.NumWeatherReg
		p := sim.ScenarioParams{ScNum: s, ScenarioID: id, EncProfile: ep, WeatherReg: wr, UncertLevel: s % 4, FuelBudget: 2, CoordPolicy: s % 4, TrafficMix: s % 16, Seed: 0xB000 + uint64(s)}
		r := sim.SimulateScenario(p, reg, &scratch, nil)
		ctx.WriteCSV(fmt.Sprintf("s%02d_orbit_weather.csv", s), fmt.Sprintf("stage,enc_profile,weather,encounters,mean_miss_km,e0_decay,observed_pairs\n%s,%s,%s,%d,%s,%s,%d\n",
			id, config.EncProfiles[ep].Code, config.WeatherNames[wr], r.EncountersAboveThresh, rng.FmtFp4(r.MeanMissDistKmFp), rng.FmtFp4(r.E0DecayPenaltyFp), r.ObservedPairs), true)
		ctx.AddStage(id, "orbit_weather_"+id, time.Since(t0).Seconds(), 1)
	}

	// S19..S28: Group C — Risk screening, CAM, & fuel
	ctx.WriteCSV("s19_coord_policies.csv", maneuver.FormatPolicyTableCSV(), true)
	for s := 19; s <= 28; s++ {
		t0 = time.Now()
		id := fmt.Sprintf("S%02d", s)
		p := sim.ScenarioParams{ScNum: s, ScenarioID: id, EncProfile: 1 + (s % 7), WeatherReg: s % 5, UncertLevel: s % 4, FuelBudget: (s - 19) % 4, CoordPolicy: s % 4, TrafficMix: s % 16, Seed: 0xC000 + uint64(s)}
		r := sim.SimulateScenario(p, reg, &scratch, nil)
		ctx.WriteCSV(fmt.Sprintf("s%02d_cam_fuel.csv", s), fmt.Sprintf("stage,fuel_budget,maneuvers_done,maneuvers_denied,fuel_used,post_cam_risk,observed_pairs\n%s,%s,%d,%d,%s,%s,%d\n",
			id, config.FuelBudgetNames[p.FuelBudget], r.ManeuversDone, r.ManeuversDenied, rng.FmtFp4(r.FuelUsedFp), rng.FmtFp4(r.PostCamRiskFp), r.ObservedPairs), true)
		ctx.AddStage(id, "cam_fuel_"+id, time.Since(t0).Seconds(), 1)
	}

	// S29..S37: Group D — All-pairs interaction audits
	for s := 29; s <= 37; s++ {
		t0 = time.Now()
		id := fmt.Sprintf("S%02d", s)
		p := sim.ScenarioParams{ScNum: s, ScenarioID: id, EncProfile: 1 + (s % 7), WeatherReg: 2, UncertLevel: 1, FuelBudget: 2, CoordPolicy: s % 4, TrafficMix: s % 16, Seed: 0xD000 + uint64(s)}
		r := sim.SimulateScenario(p, reg, &scratch, nil)
		if r.ObservedPairs != config.DirectedPairs || r.MissingPairs != 0 || r.SelfPairs != 0 {
			m.AllPairsFailures++
		}
		ctx.WriteCSV(fmt.Sprintf("s%02d_all_pairs.csv", s), fmt.Sprintf("stage,expected_pairs,observed_pairs,missing_pairs,self_pairs,digest_hex\n%s,%d,%d,%d,%d,%s\n",
			id, r.ExpectedPairs, r.ObservedPairs, r.MissingPairs, r.SelfPairs, rng.HexU64(r.InteractionDigest)), true)
		ctx.AddStage(id, "all_pairs_"+id, time.Since(t0).Seconds(), 1)
	}

	// S38: Reference all-pairs detailed trace (186,192 directed events)
	t0 = time.Now()
	refTrace := make([]interaction.InteractionEvent, 0, config.DirectedPairs)
	refP := sim.ScenarioParams{ScNum: 38, ScenarioID: "REF_ALL_PAIRS", EncProfile: 3, WeatherReg: 2, UncertLevel: 1, FuelBudget: 2, CoordPolicy: 2, TrafficMix: 5, Seed: 0x11C38}
	refR := sim.SimulateScenario(refP, reg, &scratch, &refTrace)
	if refR.ObservedPairs != config.DirectedPairs || refR.MissingPairs != 0 || refR.SelfPairs != 0 {
		m.AllPairsFailures++
	}
	sb.Reset()
	sb.WriteString("event_id,scenario_id,step,from_entity,to_entity,interaction_type,risk,effect\n")
	for _, ev := range refTrace {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%d,%d,%s,%s,%s\n",
			ev.EventID, ev.ScenarioID, ev.Step, ev.FromEntity, ev.ToEntity,
			interaction.InteractionTypeName(ev.Type), rng.FmtFp4(ev.RiskFp), rng.FmtFp4(ev.EffectFp)))
	}
	ctx.WriteCSV("traces/ref_all_pairs_186192.csv", sb.String(), true)
	ctx.AddStage("S38", "reference_all_pairs_trace", time.Since(t0).Seconds(), 1)
}
