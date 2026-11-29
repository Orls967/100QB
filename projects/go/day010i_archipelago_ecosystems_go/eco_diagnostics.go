package main

import "fmt"

// WritePerEcoTrophicAndDisturbanceDiagnostics writes trophic pyramid and 8-disturbance matrix per ecosystem.
func WritePerEcoTrophicAndDisturbanceDiagnostics(ctx *RunContext) int {
	filesWritten := 0
	base := RunEcosystemSim(DefaultSimParams(0, 0, 0, 2, 0, 0))
	m4 := RunEcosystemSim(DefaultSimParams(7, 1, 4, 2, 1, 0))

	for e := 0; e < NEcos; e++ {
		eco := Ecosystems[e]
		// 1. Trophic tier aggregation for this ecosystem
		var prodSum, herbSum, preySum, predSum, decompSum int64
		for id := e * EntitiesPerEco; id < (e+1)*EntitiesPerEco; id++ {
			r := Entities[id].RoleID
			switch r {
			case RoleProducer, RoleHabitatBuilder:
				prodSum += Entities[id].InitBiomassFp
			case RoleGrazer, RoleFilterFeeder, RolePlanktivore, RolePollinator, RoleSeedDisperser:
				herbSum += Entities[id].InitBiomassFp
			case RolePrey, RoleOmnivore:
				preySum += Entities[id].InitBiomassFp
			case RoleMesopredator, RolePredator, RoleApexPredator:
				predSum += Entities[id].InitBiomassFp
			default:
				decompSum += Entities[id].InitBiomassFp
			}
		}
		pyrRows := [][]string{
			{"T1_Producers_Builders", FmtFp4(prodSum), FmtFp4(base.Eco[e].FinalBiomassFp), FmtFp4(m4.Eco[e].FinalBiomassFp)},
			{"T2_Herbivores_Mutualists", FmtFp4(herbSum), FmtFp4(base.Eco[e].SecondMetricFp), FmtFp4(m4.Eco[e].SecondMetricFp)},
			{"T3_Prey_Omnivores", FmtFp4(preySum), FmtFp4(base.Eco[e].PrimaryMetricFp), FmtFp4(m4.Eco[e].PrimaryMetricFp)},
			{"T4_Predators_Apex", FmtFp4(predSum), FmtFp4(base.Eco[e].ThirdMetricFp), FmtFp4(m4.Eco[e].ThirdMetricFp)},
			{"T5_Decomposers_Engineers", FmtFp4(decompSum), FmtFp4(base.Eco[e].HabitatCoverFp), FmtFp4(m4.Eco[e].HabitatCoverFp)},
		}
		relPyr := fmt.Sprintf("ecosystems/%s/trophic_pyramid_%s.csv", eco.Slug, eco.Slug)
		ctx.WriteCSV("S38", relPyr, []string{"trophic_tier", "init_bio", "base_ref", "m4_cyclone_ref"}, pyrRows, "eco_csv")
		filesWritten++

		// 2. 8-disturbance response matrix for this ecosystem (M0 vs M4)
		var distRows [][]string
		for di := 0; di < 8; di++ {
			r0 := RunEcosystemSim(DefaultSimParams(di, 1, 0, 2, 1, 0))
			r4 := RunEcosystemSim(DefaultSimParams(di, 1, 4, 2, 1, 0))
			distRows = append(distRows, []string{
				Disturbances[di].Code,
				FmtFp4(r0.Eco[e].FinalBiomassFp),
				FmtFp4(r4.Eco[e].FinalBiomassFp),
				FmtFp4(r4.Eco[e].FinalBiomassFp - r0.Eco[e].FinalBiomassFp),
				fmt.Sprintf("%d", r0.Eco[e].RecoverySteps),
				fmt.Sprintf("%d", r4.Eco[e].RecoverySteps),
			})
		}
		relDist := fmt.Sprintf("ecosystems/%s/disturbance_matrix_%s.csv", eco.Slug, eco.Slug)
		ctx.WriteCSV("S38", relDist, []string{
			"dist_id", "m0_final_bio", "m4_final_bio", "m4_gain", "m0_recov_steps", "m4_recov_steps",
		}, distRows, "eco_csv")
		filesWritten++

		// 3. 4 env x 4 connectivity matrix for this ecosystem
		var ecRows [][]string
		for vi := 0; vi < 4; vi++ {
			for ci := 0; ci < 4; ci++ {
				r := RunEcosystemSim(DefaultSimParams(2, vi, 4, ci, 1, 0))
				ecRows = append(ecRows, []string{
					EnvRegimes[vi].Code,
					Connectivities[ci].Code,
					FmtFp4(r.Eco[e].FinalBiomassFp),
					FmtFp4(r.Eco[e].HabitatCoverFp),
					FmtFp4(r.Eco[e].PrimaryMetricFp),
				})
			}
		}
		relEC := fmt.Sprintf("ecosystems/%s/env_conn_matrix_%s.csv", eco.Slug, eco.Slug)
		ctx.WriteCSV("S38", relEC, []string{
			"env_id", "conn_id", "final_bio", "hab_cover", "primary_metric",
		}, ecRows, "eco_csv")
		filesWritten++

		// 4. 3 harvest x 4 init regime matrix for this ecosystem
		var hiRows [][]string
		for hi := 0; hi < 3; hi++ {
			for _, ii := range []int{0, 1, 4, 7} {
				r := RunEcosystemSim(DefaultSimParams(1, 0, 0, 2, hi, ii))
				hiRows = append(hiRows, []string{
					Harvests[hi].Code,
					InitRegimes[ii].Code,
					FmtFp4(r.Eco[e].FinalBiomassFp),
					FmtFp4(r.Eco[e].MinBiomassFp),
					FmtFp4(r.Eco[e].PrimaryMetricFp),
				})
			}
		}
		relHI := fmt.Sprintf("ecosystems/%s/harvest_init_matrix_%s.csv", eco.Slug, eco.Slug)
		ctx.WriteCSV("S38", relHI, []string{
			"harv_id", "init_id", "final_bio", "min_bio", "primary_metric",
		}, hiRows, "eco_csv")
		filesWritten++

		// 5. Ecosystem metadata manifest
		relMan := fmt.Sprintf("ecosystems/%s/manifest_%s.csv", eco.Slug, eco.Slug)
		ctx.WriteCSV("S38", relMan, []string{"eco_code", "target_metric", "benchmark_target", "entities"}, [][]string{
			{eco.Code, eco.TargetName, FmtFp4(eco.BenchmarkTarget), fmt.Sprintf("%d", EntitiesPerEco)},
		}, "eco_csv")
		filesWritten++
	}
	return filesWritten
}
