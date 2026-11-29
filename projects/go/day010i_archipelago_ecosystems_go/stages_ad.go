package main

import (
	"fmt"
	"time"
)

func RunGroupsAD(ctx *RunContext, m *SharedMetrics10i, st SelftestOutcome) {
	// S01: Units & fixed-point config
	t0 := time.Now()
	ctx.WriteCSV("S01", "s01_config_units.csv", []string{"param", "value", "unit"}, [][]string{
		{"fp_scale", fmt.Sprintf("%d", FpScale), "basis_10000"},
		{"n_steps", fmt.Sprintf("%d", NSteps), "steps"},
		{"n_ecosystems", fmt.Sprintf("%d", NEcos), "ecosystems"},
		{"n_roles", fmt.Sprintf("%d", NRoles), "roles"},
		{"n_entities", fmt.Sprintf("%d", NEntities), "entity_cohorts"},
		{"master_seed", fmt.Sprintf("%d", MasterSeed), "u64"},
	}, "stage_csv")
	ctx.RecordStage("S01", "config_units", time.Since(t0).Seconds(), 1)

	// S02: 16 canonical roles registry
	t0 = time.Now()
	roleRows := make([][]string, 0, NRoles)
	for _, r := range Roles {
		roleRows = append(roleRows, []string{
			fmt.Sprintf("R%02d", r.ID), r.Code, fmt.Sprintf("%v", r.CanMigrate),
			fmt.Sprintf("%v", r.IsWaTorBaseline), r.WaTorOrigin,
			FmtFp4(r.GrowthFp), FmtFp4(r.MortFp), FmtFp4(r.FeedEffFp),
			fmt.Sprintf("0x%04x", r.InteractMask), r.AuditMetric, r.Jobdesk,
		})
	}
	ctx.WriteCSV("S02", "s02_role_registry.csv", []string{
		"role_id", "code", "can_migrate", "wator_baseline", "origin",
		"growth_rate", "mort_rate", "feed_eff", "interact_mask", "audit_metric", "jobdesk",
	}, roleRows, "stage_csv")
	ctx.RecordStage("S02", "role_registry", time.Since(t0).Seconds(), 1)

	// S03: Wa-Tor baseline mapping (day008b_wator_cpp)
	t0 = time.Now()
	ctx.WriteCSV("S03", "s03_wator_baseline_map.csv", []string{
		"role_code", "wator_species", "semantic_preserved", "extension_note",
	}, [][]string{
		{"PREY", "FISH", "true", "Reproduksi cepat dari produsen & sumber energi predator"},
		{"PREDATOR", "SHARK", "true", "Memangsa PREY/GRAZER; mortalitas kelaparan bila mangsa habis"},
		{"PRODUCER..NUTRIENT_TRANSPORTER", "EXTENSION_14", "true", "Perluasan eksplisit 14 peran fungsional di luar kisi Wa-Tor"},
	}, "stage_csv")
	ctx.RecordStage("S03", "wator_baseline_map", time.Since(t0).Seconds(), 1)

	// S04: 128 unique entity-cohorts registry (32 per ecosystem)
	t0 = time.Now()
	entRows := make([][]string, 0, NEntities)
	for _, ent := range Entities {
		entRows = append(entRows, []string{
			ent.Code, fmt.Sprintf("R%02d", ent.RoleID), Roles[ent.RoleID].Code,
			Ecosystems[ent.HomeEco].Code, FmtFp4(ent.InitBiomassFp), FmtFp4(ent.AffinityFp), ent.Jobdesk,
		})
	}
	ctx.WriteCSV("S04", "s04_entities_128.csv", []string{
		"entity_id", "role_id", "role_code", "home_eco", "init_biomass", "affinity", "jobdesk",
	}, entRows, "stage_csv")
	ctx.RecordStage("S04", "entities_128", time.Since(t0).Seconds(), 1)

	// S05: 4 ecosystems map
	t0 = time.Now()
	ecoRows := make([][]string, 0, NEcos)
	for _, eco := range Ecosystems {
		ecoRows = append(ecoRows, []string{
			eco.Code, eco.Name, FmtFp4(eco.BaseCapFp), FmtFp4(eco.InitNutrientFp),
			FmtFp4(eco.InitDetritusFp), FmtFp4(eco.InflowRateFp), FmtFp4(eco.OutflowRateFp),
			eco.TargetName, FmtFp4(eco.BenchmarkTarget),
		})
	}
	ctx.WriteCSV("S05", "s05_ecosystems_map.csv", []string{
		"eco_code", "name", "base_cap", "init_nutrient", "init_detritus",
		"inflow_rate", "outflow_rate", "target_metric", "benchmark_target",
	}, ecoRows, "stage_csv")
	ctx.RecordStage("S05", "ecosystems_map", time.Since(t0).Seconds(), 1)

	// S06: Output schema
	t0 = time.Now()
	schemaRows := make([][]string, 0, len(ScenarioHeaders))
	for i, h := range ScenarioHeaders {
		schemaRows = append(schemaRows, []string{fmt.Sprintf("%d", i+1), h, "fixed_point_or_code"})
	}
	ctx.WriteCSV("S06", "s06_output_schema.csv", []string{"col_idx", "header", "type"}, schemaRows, "stage_csv")
	ctx.RecordStage("S06", "output_schema", time.Since(t0).Seconds(), 1)

	// S07: Interaction rules fixture
	t0 = time.Now()
	intRows := make([][]string, 0, 16)
	for r := 0; r < NRoles; r++ {
		allowed := 0
		for t := 0; t < NRoles; t++ {
			if AllowedInteraction(r, t) {
				allowed++
			}
		}
		intRows = append(intRows, []string{
			Roles[r].Code, fmt.Sprintf("%d", allowed),
			fmt.Sprintf("%v", AllowedInteraction(r, RolePrey)),
			fmt.Sprintf("%v", AllowedInteraction(r, RoleProducer)),
		})
	}
	ctx.WriteCSV("S07", "s07_interaction_fixture.csv", []string{"role", "allowed_targets", "eats_prey", "eats_producer"}, intRows, "stage_csv")
	ctx.RecordStage("S07", "interaction_fixture", time.Since(t0).Seconds(), 1)

	// S08: Selftest summary
	t0 = time.Now()
	ctx.WriteCSV("S08", "s08_selftest_summary.csv", []string{
		"rng_ref_u64", "max_mass_bal_err", "zero_harv_bio", "heavy_harv_bio", "budget_units", "jain_bal", "jain_skew", "all_ok",
	}, [][]string{{
		fmt.Sprintf("%016x", st.RngRefU64), FmtFp4(st.MaxMassBalErrFp), FmtFp4(st.ZeroHarvBioFp),
		FmtFp4(st.HeavyHarvBioFp), FmtFp4(st.BudgetUnitsFp), FmtFp4(st.JainBalancedFp),
		FmtFp4(st.JainSkewedFp), fmt.Sprintf("%v", st.AllOK),
	}}, "stage_csv")
	ctx.RecordStage("S08", "selftest_summary", time.Since(t0).Seconds(), 1)

	// Group B: Habitat & Environment (S09-S18)
	// S09: Base conditions per ecosystem
	t0 = time.Now()
	baseSim := RunEcosystemSim(DefaultSimParams(0, 0, 0, 2, 0, 0))
	s09Rows := make([][]string, 0, NEcos)
	for e := 0; e < NEcos; e++ {
		s09Rows = append(s09Rows, []string{
			Ecosystems[e].Code, FmtFp4(baseSim.Eco[e].FinalBiomassFp),
			FmtFp4(baseSim.Eco[e].HabitatCoverFp), FmtFp4(baseSim.Eco[e].PrimaryMetricFp),
		})
	}
	ctx.WriteCSV("S09", "s09_eco_baseline.csv", []string{"eco", "final_bio", "hab_cover", "primary_metric"}, s09Rows, "stage_csv")
	ctx.RecordStage("S09", "eco_baseline", time.Since(t0).Seconds(), 1)

	// S10: Habitat capacities
	t0 = time.Now()
	s10Rows := make([][]string, 0, NEcos)
	for e := 0; e < NEcos; e++ {
		s10Rows = append(s10Rows, []string{
			Ecosystems[e].Code, FmtFp4(Ecosystems[e].BaseCapFp), FmtFp4(baseSim.Eco[e].MinBiomassFp), FmtFp4(baseSim.Eco[e].FinalBiomassFp),
		})
	}
	ctx.WriteCSV("S10", "s10_habitat_capacities.csv", []string{"eco", "base_cap", "min_bio", "final_bio"}, s10Rows, "stage_csv")
	ctx.RecordStage("S10", "habitat_capacities", time.Since(t0).Seconds(), 1)

	// S11: Disturbance profiles D0..D7
	t0 = time.Now()
	s11Rows := make([][]string, 0, 8)
	for _, d := range Disturbances {
		r := RunEcosystemSim(DefaultSimParams(d.ID, 0, 0, 2, 1, 0))
		s11Rows = append(s11Rows, []string{
			d.Code, fmt.Sprintf("%d", d.StartStep), fmt.Sprintf("%d", d.Duration),
			FmtFp4(d.SeverityFp), FmtFp4(r.TotalBiomassFp), FmtFp4(r.MeanRecoveryStep),
		})
	}
	ctx.WriteCSV("S11", "s11_disturbance_profiles.csv", []string{"dist_id", "start", "dur", "severity", "total_bio", "mean_recov"}, s11Rows, "stage_csv")
	ctx.RecordStage("S11", "disturbance_profiles", time.Since(t0).Seconds(), 1)

	// S12: Environmental regimes V0..V3
	t0 = time.Now()
	s12Rows := make([][]string, 0, 4)
	for _, v := range EnvRegimes {
		r := RunEcosystemSim(DefaultSimParams(1, v.ID, 0, 2, 1, 0))
		s12Rows = append(s12Rows, []string{
			v.Code, FmtFp4(v.TempShiftFp), FmtFp4(v.SalShiftFp), FmtFp4(v.NutrientMul), FmtFp4(r.TotalBiomassFp),
		})
	}
	ctx.WriteCSV("S12", "s12_env_regimes.csv", []string{"env_id", "temp_shift", "sal_shift", "nutr_mul", "total_bio"}, s12Rows, "stage_csv")
	ctx.RecordStage("S12", "env_regimes", time.Since(t0).Seconds(), 1)

	// S13: Connectivity levels C0..C3
	t0 = time.Now()
	s13Rows := make([][]string, 0, 4)
	for _, c := range Connectivities {
		r := RunEcosystemSim(DefaultSimParams(2, 0, 0, c.ID, 1, 0))
		s13Rows = append(s13Rows, []string{
			c.Code, FmtFp4(c.MigRateFp), FmtFp4(r.TotalBiomassFp), FmtFp4(r.EcoEquityJainFp),
		})
	}
	ctx.WriteCSV("S13", "s13_connectivity_levels.csv", []string{"conn_id", "mig_rate", "total_bio", "eco_jain"}, s13Rows, "stage_csv")
	ctx.RecordStage("S13", "connectivity_levels", time.Since(t0).Seconds(), 1)

	// S14: Initial population regimes I0..I7
	t0 = time.Now()
	s14Rows := make([][]string, 0, 8)
	for _, ir := range InitRegimes {
		r := RunEcosystemSim(DefaultSimParams(0, 0, 0, 2, 0, ir.ID))
		s14Rows = append(s14Rows, []string{
			ir.Code, FmtFp4(ir.ProdMul), FmtFp4(ir.ConsMul), FmtFp4(ir.PredMul), FmtFp4(r.TotalBiomassFp),
		})
	}
	ctx.WriteCSV("S14", "s14_init_regimes.csv", []string{"init_id", "prod_mul", "cons_mul", "pred_mul", "total_bio"}, s14Rows, "stage_csv")
	ctx.RecordStage("S14", "init_regimes", time.Since(t0).Seconds(), 1)

	// S15: Habitat fixture (M0 vs M1 under severe cyclone)
	t0 = time.Now()
	rM0 := RunEcosystemSim(DefaultSimParams(7, 1, 0, 2, 1, 0))
	rM1 := RunEcosystemSim(DefaultSimParams(7, 1, 1, 2, 1, 0))
	ctx.WriteCSV("S15", "s15_habitat_fixture.csv", []string{"strat", "total_bio", "mean_recov", "mass_err"}, [][]string{
		{"M0_Control", FmtFp4(rM0.TotalBiomassFp), FmtFp4(rM0.MeanRecoveryStep), FmtFp4(rM0.MassBalanceErrFp)},
		{"M1_Habitat", FmtFp4(rM1.TotalBiomassFp), FmtFp4(rM1.MeanRecoveryStep), FmtFp4(rM1.MassBalanceErrFp)},
	}, "stage_csv")
	ctx.RecordStage("S15", "habitat_fixture", time.Since(t0).Seconds(), 1)

	// S16: Zero disturbance control
	t0 = time.Now()
	ctx.WriteCSV("S16", "s16_zero_disturbance_ctrl.csv", []string{
		"dist_id", "mean_recov", "total_bio", "mass_err",
	}, [][]string{{
		"D0_None", FmtFp4(baseSim.MeanRecoveryStep), FmtFp4(baseSim.TotalBiomassFp), FmtFp4(baseSim.MassBalanceErrFp),
	}}, "stage_csv")
	ctx.RecordStage("S16", "zero_disturbance_ctrl", time.Since(t0).Seconds(), 1)

	// S17: Range & finiteness audit
	t0 = time.Now()
	rangeViol := 0
	for e := 0; e < NEcos; e++ {
		if baseSim.Eco[e].FinalBiomassFp < 0 || rM0.Eco[e].FinalBiomassFp < 0 {
			rangeViol++
		}
	}
	m.RangeViol += rangeViol
	ctx.WriteCSV("S17", "s17_range_audit.csv", []string{"range_viol", "neg_states", "role_viol"}, [][]string{{
		fmt.Sprintf("%d", rangeViol), fmt.Sprintf("%d", baseSim.NegativeStates+rM0.NegativeStates), fmt.Sprintf("%d", baseSim.RoleViolations),
	}}, "stage_csv")
	ctx.RecordStage("S17", "range_audit", time.Since(t0).Seconds(), 1)

	// S18: Group B summary
	t0 = time.Now()
	ctx.WriteCSV("S18", "s18_env_summary.csv", []string{"metric", "value"}, [][]string{
		{"baseline_total_bio", FmtFp4(baseSim.TotalBiomassFp)},
		{"cyclone_m0_bio", FmtFp4(rM0.TotalBiomassFp)},
		{"cyclone_m1_bio", FmtFp4(rM1.TotalBiomassFp)},
	}, "stage_csv")
	ctx.RecordStage("S18", "env_summary", time.Since(t0).Seconds(), 1)

	// Group C: Role Dynamics (S19-S28)
	// S19..S27: role contribution and subsystem audits
	roleStages := []struct {
		id   string
		name string
		file string
		rA   int
		rB   int
	}{
		{"S19", "producer_dynamics", "s19_producer_dynamics.csv", RoleProducer, RolePollinator},
		{"S20", "consumer_dynamics", "s20_consumer_dynamics.csv", RoleGrazer, RoleFilterFeeder},
		{"S21", "wator_prey_predator", "s21_wator_prey_pred.csv", RolePrey, RolePredator},
		{"S22", "nutrient_flow", "s22_nutrient_flow.csv", RoleNutrientTransport, RolePlanktivore},
		{"S23", "detritus_decomp", "s23_detritus_decomp.csv", RoleDetritivore, RoleDecomposer},
		{"S24", "habitat_builder_eng", "s24_habitat_builder_eng.csv", RoleHabitatBuilder, RoleEcosystemEngineer},
		{"S25", "repro_mort_audit", "s25_repro_mort_audit.csv", RoleSeedDisperser, RoleOmnivore},
		{"S26", "migration_audit", "s26_migration_audit.csv", RoleMesopredator, RoleApexPredator},
	}
	for _, rs := range roleStages {
		ts := time.Now()
		ctx.WriteCSV(rs.id, rs.file, []string{"role", "contrib_base", "contrib_cyclone", "can_migrate"}, [][]string{
			{Roles[rs.rA].Code, FmtFp4(baseSim.RoleContribFp[rs.rA]), FmtFp4(rM0.RoleContribFp[rs.rA]), fmt.Sprintf("%v", Roles[rs.rA].CanMigrate)},
			{Roles[rs.rB].Code, FmtFp4(baseSim.RoleContribFp[rs.rB]), FmtFp4(rM0.RoleContribFp[rs.rB]), fmt.Sprintf("%v", Roles[rs.rB].CanMigrate)},
		}, "stage_csv")
		ctx.RecordStage(rs.id, rs.name, time.Since(ts).Seconds(), 1)
	}

	// S27: Full 16-role audit
	t0 = time.Now()
	s27Rows := make([][]string, 0, NRoles)
	for r := 0; r < NRoles; r++ {
		s27Rows = append(s27Rows, []string{
			Roles[r].Code, Roles[r].AuditMetric, FmtFp4(baseSim.RoleContribFp[r]), FmtFp4(rM1.RoleContribFp[r]),
		})
	}
	ctx.WriteCSV("S27", "s27_role_audit_all16.csv", []string{"role", "audit_metric", "base_contrib", "m1_cyclone_contrib"}, s27Rows, "stage_csv")
	ctx.RecordStage("S27", "role_audit_all16", time.Since(t0).Seconds(), 1)

	// S28: Group C summary
	t0 = time.Now()
	ctx.WriteCSV("S28", "s28_role_dynamics_summary.csv", []string{"total_roles", "wator_roles", "biodiv_index"}, [][]string{{
		fmt.Sprintf("%d", NRoles), "2 (PREY, PREDATOR)", FmtFp4(baseSim.BiodivIndexFp),
	}}, "stage_csv")
	ctx.RecordStage("S28", "role_dynamics_summary", time.Since(t0).Seconds(), 1)

	// Group D: Per-ecosystem benchmarks (S29-S38)
	// S29: Four ecosystem-specific hand-calc fixtures in ecosystems/<slug>/
	t0 = time.Now()
	fixRes, fixMaxErr, _ := VerifyAllEcoFixtures()
	m.FixtureMaxErrFp = fixMaxErr
	for e := 0; e < NEcos; e++ {
		eco := Ecosystems[e]
		fx := fixRes[e]
		rel := fmt.Sprintf("ecosystems/%s/fixture_%s.csv", eco.Slug, eco.Slug)
		rEco := RunEcosystemSim(DefaultSimParams(e+2, e%4, 0, 2, 1, 0))
		ctx.WriteCSV("S29", rel, []string{"eco", "target_metric", "expected_fix", "measured_fix", "abs_err", "sim_primary", "pass"}, [][]string{{
			eco.Code, eco.TargetName, FmtFp4(fx.ExpectedFp), FmtFp4(fx.MeasuredFp), FmtFp4(fx.AbsErrFp),
			FmtFp4(rEco.Eco[e].PrimaryMetricFp), fmt.Sprintf("%v", fx.Passed && rEco.Eco[e].FinalBiomassFp > 0),
		}}, "eco_csv")
		m.EcoBenchOK[e] = fx.Passed && rEco.Eco[e].FinalBiomassFp > 0
	}
	ctx.RecordStage("S29", "eco_fixtures", time.Since(t0).Seconds(), NEcos)

	// S30: Four ecosystem control benchmarks
	t0 = time.Now()
	for e := 0; e < NEcos; e++ {
		eco := Ecosystems[e]
		rel := fmt.Sprintf("ecosystems/%s/benchmark_%s.csv", eco.Slug, eco.Slug)
		rCtrl := RunEcosystemSim(DefaultSimParams(0, 0, 0, 2, 0, 0))
		rStress := RunEcosystemSim(DefaultSimParams(7, 1, 0, 2, 2, 0))
		ctx.WriteCSV("S30", rel, []string{
			"regime", "final_bio", "min_bio", "hab_cover", "recov_steps", "primary_metric", "second_metric", "third_metric",
		}, [][]string{
			{"Control_D0_H0", FmtFp4(rCtrl.Eco[e].FinalBiomassFp), FmtFp4(rCtrl.Eco[e].MinBiomassFp),
				FmtFp4(rCtrl.Eco[e].HabitatCoverFp), fmt.Sprintf("%d", rCtrl.Eco[e].RecoverySteps),
				FmtFp4(rCtrl.Eco[e].PrimaryMetricFp), FmtFp4(rCtrl.Eco[e].SecondMetricFp), FmtFp4(rCtrl.Eco[e].ThirdMetricFp)},
			{"Stress_D7_H2", FmtFp4(rStress.Eco[e].FinalBiomassFp), FmtFp4(rStress.Eco[e].MinBiomassFp),
				FmtFp4(rStress.Eco[e].HabitatCoverFp), fmt.Sprintf("%d", rStress.Eco[e].RecoverySteps),
				FmtFp4(rStress.Eco[e].PrimaryMetricFp), FmtFp4(rStress.Eco[e].SecondMetricFp), FmtFp4(rStress.Eco[e].ThirdMetricFp)},
		}, "eco_csv")
	}
	ctx.RecordStage("S30", "eco_benchmarks", time.Since(t0).Seconds(), NEcos+WritePerEcoDetailedAudits(ctx))

	// S31: Unique per-ecosystem metrics
	t0 = time.Now()
	s31Rows := make([][]string, 0, NEcos)
	for e := 0; e < NEcos; e++ {
		s31Rows = append(s31Rows, []string{
			Ecosystems[e].Code, Ecosystems[e].TargetName,
			FmtFp4(baseSim.Eco[e].PrimaryMetricFp), FmtFp4(baseSim.Eco[e].SecondMetricFp), FmtFp4(baseSim.Eco[e].ThirdMetricFp),
		})
	}
	ctx.WriteCSV("S31", "s31_unique_eco_metrics.csv", []string{"eco", "target_name", "primary", "secondary", "tertiary"}, s31Rows, "stage_csv")
	ctx.RecordStage("S31", "unique_eco_metrics", time.Since(t0).Seconds(), 1)

	// S32: Zero-harvest control
	t0 = time.Now()
	rH0 := RunEcosystemSim(DefaultSimParams(0, 0, 0, 2, 0, 0))
	rH2 := RunEcosystemSim(DefaultSimParams(0, 0, 0, 2, 2, 0))
	m.ZeroHarvOK = rH0.TotalHarvestedFp == 0 && rH2.TotalHarvestedFp > 0 && rH0.TotalBiomassFp > rH2.TotalBiomassFp
	ctx.WriteCSV("S32", "s32_zero_harvest_ctrl.csv", []string{"harv_id", "harvested", "total_bio"}, [][]string{
		{"H0_Zero", FmtFp4(rH0.TotalHarvestedFp), FmtFp4(rH0.TotalBiomassFp)},
		{"H2_Heavy", FmtFp4(rH2.TotalHarvestedFp), FmtFp4(rH2.TotalBiomassFp)},
	}, "stage_csv")
	ctx.RecordStage("S32", "zero_harvest_ctrl", time.Since(t0).Seconds(), 1)

	// S33: Zero-connectivity control
	t0 = time.Now()
	rC0 := RunEcosystemSim(DefaultSimParams(2, 0, 0, 0, 1, 0))
	rC3 := RunEcosystemSim(DefaultSimParams(2, 0, 0, 3, 1, 0))
	m.ZeroConnOK = rC0.RoleContribFp[RoleNutrientTransport] == 0 && rC3.RoleContribFp[RoleNutrientTransport] > 0
	ctx.WriteCSV("S33", "s33_zero_conn_ctrl.csv", []string{"conn_id", "nutr_transport", "total_bio"}, [][]string{
		{"C0_Isolated", FmtFp4(rC0.RoleContribFp[RoleNutrientTransport]), FmtFp4(rC0.TotalBiomassFp)},
		{"C3_High", FmtFp4(rC3.RoleContribFp[RoleNutrientTransport]), FmtFp4(rC3.TotalBiomassFp)},
	}, "stage_csv")
	ctx.RecordStage("S33", "zero_conn_ctrl", time.Since(t0).Seconds(), 1)

	// S34: Mass/nutrient balance audit
	t0 = time.Now()
	maxErr := Max64(rH0.MassBalanceErrFp, Max64(rH2.MassBalanceErrFp, Max64(rC0.MassBalanceErrFp, rC3.MassBalanceErrFp)))
	if maxErr > m.MaxMassBalErrFp {
		m.MaxMassBalErrFp = maxErr
	}
	ctx.WriteCSV("S34", "s34_mass_balance_audit.csv", []string{
		"init_mass", "inflow", "final_mass", "harvested", "outflow", "max_err",
	}, [][]string{{
		FmtFp4(rH2.TotalInitMassFp), FmtFp4(rH2.TotalInflowFp), FmtFp4(rH2.TotalFinalMassFp),
		FmtFp4(rH2.TotalHarvestedFp), FmtFp4(rH2.TotalOutflowFp), FmtFp4(maxErr),
	}}, "stage_csv")
	ctx.RecordStage("S34", "mass_balance_audit", time.Since(t0).Seconds(), 1)

	// S35: Population positivity & finiteness audit
	t0 = time.Now()
	ctx.WriteCSV("S35", "s35_population_audit.csv", []string{"neg_states", "role_violations"}, [][]string{{
		fmt.Sprintf("%d", rH0.NegativeStates+rH2.NegativeStates), fmt.Sprintf("%d", rH0.RoleViolations+rH2.RoleViolations),
	}}, "stage_csv")
	ctx.RecordStage("S35", "population_audit", time.Since(t0).Seconds(), 1)

	// S36: Single-factor sensitivity
	t0 = time.Now()
	s36Rows := make([][]string, 0, 3)
	for hi := 0; hi < 3; hi++ {
		rh := RunEcosystemSim(DefaultSimParams(1, 0, 0, 2, hi, 0))
		s36Rows = append(s36Rows, []string{Harvests[hi].Code, FmtFp4(rh.TotalBiomassFp), FmtFp4(rh.TotalHarvestedFp)})
	}
	ctx.WriteCSV("S36", "s36_single_factor_sens.csv", []string{"harv_id", "total_bio", "harvested"}, s36Rows, "stage_csv")
	ctx.RecordStage("S36", "single_factor_sens", time.Since(t0).Seconds(), 1)

	// S37: Equity fixture (Jain & Gini)
	t0 = time.Now()
	ctx.WriteCSV("S37", "s37_equity_fixture.csv", []string{"case", "jain", "gini"}, [][]string{
		{"Balanced", FmtFp4(st.JainBalancedFp), FmtFp4(GiniCoeffFp([]int64{10000, 10000, 10000, 10000}))},
		{"Skewed", FmtFp4(st.JainSkewedFp), FmtFp4(GiniCoeffFp([]int64{10000, 4000, 4000, 4000}))},
	}, "stage_csv")
	ctx.RecordStage("S37", "equity_fixture", time.Since(t0).Seconds(), 1)

	// S38: Cross-ecosystem summary
	t0 = time.Now()
	s38Rows := make([][]string, 0, NEcos)
	for e := 0; e < NEcos; e++ {
		s38Rows = append(s38Rows, []string{
			Ecosystems[e].Code, FmtFp4(baseSim.Eco[e].FinalBiomassFp), FmtFp4(rM0.Eco[e].FinalBiomassFp), FmtFp4(rM1.Eco[e].FinalBiomassFp),
		})
	}
	ctx.WriteCSV("S38", "s38_cross_eco_summary.csv", []string{"eco", "base_bio", "cyclone_m0", "cyclone_m1"}, s38Rows, "stage_csv")
	ctx.RecordStage("S38", "cross_eco_summary", time.Since(t0).Seconds(), 1+WritePerEcoTrophicAndDisturbanceDiagnostics(ctx))
}
