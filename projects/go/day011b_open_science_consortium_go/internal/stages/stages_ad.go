package stages

import (
	"fmt"
	"strings"
	"time"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/benchmark"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/catalog"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/interaction"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/ioctx"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/registry"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/rng"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/selftest"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
)

func RunStagesAD(ctx *ioctx.RunContext, m *ioctx.SharedMetrics11b, st selftest.Outcome) {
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
	prng := rng.NewSplitMix64(0x11B02026)
	var sb strings.Builder
	sb.WriteString("step,u64_hex,fp_unit\n")
	for i := 0; i < 8; i++ {
		u := prng.NextU64()
		sb.WriteString(fmt.Sprintf("%d,%s,%s\n", i, rng.HexU64(u), rng.FmtFp4(int64(u%uint64(config.FpScale+1)))))
	}
	ctx.WriteCSV("s02_seed_vector.csv", sb.String(), true)
	ctx.AddStage("S02", "seed_vector", time.Since(t0).Seconds(), 1)

	// S03: 104-role canonical catalog
	t0 = time.Now()
	sb.Reset()
	sb.WriteString("role_id,code,family_id,family_name,role_name,usage_count,authority,actions,jobdesk\n")
	for _, r := range reg.Roles {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%q,%s,%d,%q,%q,%q\n",
			r.ID, r.Code, r.FamilyID, r.FamilyName, r.Name, reg.RoleUsage[r.ID], r.AuthorityBound, r.AllowedActions, r.Jobdesk))
	}
	ctx.WriteCSV("s03_role_catalog_104.csv", sb.String(), true)
	ctx.WriteCSV("s03_role_family_charters_13.csv", catalog.FormatFamilyChartersCSV(), true)
	ctx.AddStage("S03", "role_catalog_104", time.Since(t0).Seconds(), 2)

	// S04: 336 entities
	t0 = time.Now()
	sb.Reset()
	sb.WriteString("id,entity_id,role_id,role_code,ecosystem_id,ecosystem_code,capacity,evidence_q,expertise,resources,credibility\n")
	for _, e := range reg.Entities {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%s,%d,%s,%s,%s,%s,%s,%s\n",
			e.ID, e.EntityID, e.RoleID, reg.Roles[e.RoleID].Code, e.EcosystemID, config.Ecosystems[e.EcosystemID].Code,
			rng.FmtFp4(e.CapacityFp), rng.FmtFp4(e.EvidenceQfp), rng.FmtFp4(e.ExpertiseFp),
			rng.FmtFp4(e.ResourcesFp), rng.FmtFp4(e.CredibilityFp)))
	}
	ctx.WriteCSV("s04_entities_336.csv", sb.String(), true)
	ctx.AddStage("S04", "entities_336", time.Since(t0).Seconds(), 1)

	// S05: 9 ecosystems map
	t0 = time.Now()
	sb.Reset()
	sb.WriteString("ecosystem_id,code,name,entity_count,primary_metric,goal\n")
	for _, ec := range config.Ecosystems {
		sb.WriteString(fmt.Sprintf("%d,%s,%q,%d,%s,%q\n", ec.ID, ec.Code, ec.Name, ec.EntityCount, ec.PrimaryMetric, ec.Goal))
	}
	ctx.WriteCSV("s05_ecosystems_map_9.csv", sb.String(), true)
	ctx.AddStage("S05", "ecosystems_map_9", time.Since(t0).Seconds(), 1)

	// S06: Output schema
	t0 = time.Now()
	ctx.WriteCSV("s06_output_schema.csv", "column,type,unit,description\nscenario_id,string,id,sc_00000..sc_30719\nobserved_pairs,int,pairs,Must equal 112560\nmissing_pairs,int,pairs,Must equal 0\nself_pairs,int,pairs,Must equal 0\n", true)
	ctx.AddStage("S06", "output_schema", time.Since(t0).Seconds(), 1)

	// S07: Role usage fixture
	t0 = time.Now()
	minU, maxU := config.NumEntities, 0
	for _, u := range reg.RoleUsage {
		if u < minU {
			minU = u
		}
		if u > maxU {
			maxU = u
		}
	}
	ctx.WriteCSV("s07_role_fixture.csv", fmt.Sprintf("roles_total,min_usage,max_usage,entities_total\n%d,%d,%d,%d\n", config.NumRoles, minU, maxU, config.NumEntities), true)
	ctx.AddStage("S07", "role_fixture", time.Since(t0).Seconds(), 1)

	// S08: Selftest summary
	t0 = time.Now()
	ctx.WriteCSV("s08_selftest_summary.csv", fmt.Sprintf("all_ok,rng_ref_hex,observed_pairs,missing_pairs,self_pairs,zero_ctrl_fp\n%t,%s,%d,%d,%d,%s\n",
		st.AllOK, rng.HexU64(st.RngRefU64), st.ObservedPairs, st.MissingPairs, st.SelfPairs, rng.FmtFp4(st.ZeroCtrlFpRate)), true)
	ctx.AddStage("S08", "selftest_summary", time.Since(t0).Seconds(), 1)

	// S09: 9 ecosystem fixtures
	t0 = time.Now()
	fixRes := benchmark.RunEcosystemFixtures(reg)
	ctx.WriteCSV("s09_ecosystem_fixtures_9.csv", benchmark.FormatEcoFixturesCSV(fixRes), true)
	ctx.AddStage("S09", "ecosystem_fixtures_9", time.Since(t0).Seconds(), 1)

	// S10..S18: Group B — Benchmarks & synthetic truth
	for s := 10; s <= 18; s++ {
		t0 = time.Now()
		id := fmt.Sprintf("S%02d", s)
		ch := (s - 10) % config.NumChallenges
		nr := (s - 10) % config.NumNoiseRegimes
		if s == 15 {
			ch = 0
			nr = 0
		}
		p := sim.ScenarioParams{ScNum: s, ScenarioID: id, Challenge: ch, NoiseRegime: nr, FundingDist: s % 4, ReviewerLoad: s % 4, DataPolicy: s % 4, ReplBudget: s % 3, CoordIncent: s % 4, Seed: 0xB000 + uint64(s)}
		r := sim.SimulateScenario(p, reg, &scratch, nil)
		ctx.WriteCSV(fmt.Sprintf("s%02d_truth_bench.csv", s), fmt.Sprintf("stage,challenge,noise_regime,validated_claims,fp_rate,e0_calib_err,e4_param_err,observed_pairs\n%s,%s,%s,%d,%s,%s,%s,%d\n",
			id, config.Challenges[ch].Code, config.NoiseRegimeNames[nr], r.ValidatedClaims, rng.FmtFp4(r.FalsePositiveFp), rng.FmtFp4(r.E0CalibErrorFp), rng.FmtFp4(r.E4ParamEstErrorFp), r.ObservedPairs), true)
		ctx.AddStage(id, "truth_bench_"+id, time.Since(t0).Seconds(), 1)
	}

	// S19..S28: Group C — Evidence & reproduction
	for s := 19; s <= 28; s++ {
		t0 = time.Now()
		id := fmt.Sprintf("S%02d", s)
		p := sim.ScenarioParams{ScNum: s, ScenarioID: id, Challenge: 1 + (s % 7), NoiseRegime: s % 5, FundingDist: s % 4, ReviewerLoad: s % 4, DataPolicy: (s - 19) % 4, ReplBudget: s % 3, CoordIncent: s % 4, Seed: 0xC000 + uint64(s)}
		if s == 27 {
			p.Challenge = 0
			p.NoiseRegime = 0
			p.DataPolicy = 3
		}
		r := sim.SimulateScenario(p, reg, &scratch, nil)
		ctx.WriteCSV(fmt.Sprintf("s%02d_evidence_repro.csv", s), fmt.Sprintf("stage,data_policy,replications,repeatability,review_delay,cross_eco_transfer,observed_pairs\n%s,%s,%d,%s,%s,%s,%d\n",
			id, config.DataPolicyNames[p.DataPolicy], r.ReplicationsCount, rng.FmtFp4(r.RepeatabilityFp), rng.FmtFp4(r.ReviewDelayFp), rng.FmtFp4(r.CrossEcoTransferFp), r.ObservedPairs), true)
		ctx.AddStage(id, "evidence_repro_"+id, time.Since(t0).Seconds(), 1)
	}

	// S29..S37: Group D — All-pairs interaction audits
	for s := 29; s <= 37; s++ {
		t0 = time.Now()
		id := fmt.Sprintf("S%02d", s)
		p := sim.ScenarioParams{ScNum: s, ScenarioID: id, Challenge: 1 + (s % 7), NoiseRegime: 2, FundingDist: 2, ReviewerLoad: 1, DataPolicy: s % 4, ReplBudget: 1, CoordIncent: s % 4, Seed: 0xD000 + uint64(s)}
		r := sim.SimulateScenario(p, reg, &scratch, nil)
		if r.ObservedPairs != config.DirectedPairs || r.MissingPairs != 0 || r.SelfPairs != 0 {
			m.AllPairsFailures++
		}
		ctx.WriteCSV(fmt.Sprintf("s%02d_all_pairs.csv", s), fmt.Sprintf("stage,expected_pairs,observed_pairs,missing_pairs,self_pairs,digest_hex\n%s,%d,%d,%d,%d,%s\n",
			id, r.ExpectedPairs, r.ObservedPairs, r.MissingPairs, r.SelfPairs, rng.HexU64(r.InteractionDigest)), true)
		ctx.AddStage(id, "all_pairs_"+id, time.Since(t0).Seconds(), 1)
	}

	// S38: Reference all-pairs detailed trace (112,560 directed events)
	t0 = time.Now()
	refTrace := make([]interaction.InteractionEvent, 0, config.DirectedPairs)
	refP := sim.ScenarioParams{ScNum: 38, ScenarioID: "REF_ALL_PAIRS", Challenge: 3, NoiseRegime: 2, FundingDist: 2, ReviewerLoad: 1, DataPolicy: 2, ReplBudget: 1, CoordIncent: 2, Seed: 0x11B38}
	refR := sim.SimulateScenario(refP, reg, &scratch, &refTrace)
	if refR.ObservedPairs != config.DirectedPairs || refR.MissingPairs != 0 || refR.SelfPairs != 0 {
		m.AllPairsFailures++
	}
	sb.Reset()
	sb.WriteString("event_id,scenario_id,step,from_entity,to_entity,interaction_type,payload,effect\n")
	for _, ev := range refTrace {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%d,%d,%s,%s,%s\n",
			ev.EventID, ev.ScenarioID, ev.Step, ev.FromEntity, ev.ToEntity,
			interaction.InteractionTypeName(ev.Type), rng.FmtFp4(ev.PayloadFp), rng.FmtFp4(ev.EffectFp)))
	}
	ctx.WriteCSV("traces/ref_all_pairs_112560.csv", sb.String(), true)
	ctx.AddStage("S38", "reference_all_pairs_trace", time.Since(t0).Seconds(), 1)
}
