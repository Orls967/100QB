package main

import (
	"fmt"
	"time"
)

// WritePerEcoDetailedAudits writes per-ecosystem role breakdown and 5-strategy response CSVs.
func WritePerEcoDetailedAudits(ctx *RunContext) int {
	t0 := time.Now()
	filesWritten := 0
	base := RunEcosystemSim(DefaultSimParams(0, 0, 0, 2, 0, 0))
	stress := RunEcosystemSim(DefaultSimParams(7, 1, 0, 2, 2, 0))

	for e := 0; e < NEcos; e++ {
		eco := Ecosystems[e]
		// 1. Per-ecosystem role inventory & contribution
		var roleRows [][]string
		for id := e * EntitiesPerEco; id < (e+1)*EntitiesPerEco; id++ {
			ent := Entities[id]
			r := Roles[ent.RoleID]
			roleRows = append(roleRows, []string{
				ent.Code,
				r.Code,
				FmtFp4(ent.InitBiomassFp),
				FmtFp4(base.RoleContribFp[ent.RoleID]),
				FmtFp4(stress.RoleContribFp[ent.RoleID]),
				fmt.Sprintf("%v", r.CanMigrate),
			})
		}
		relRole := fmt.Sprintf("ecosystems/%s/roles_%s.csv", eco.Slug, eco.Slug)
		ctx.WriteCSV("S30", relRole, []string{
			"entity_id", "role_code", "init_biomass", "base_role_flux", "stress_role_flux", "can_migrate",
		}, roleRows, "eco_csv")
		filesWritten++

		// 2. Per-ecosystem 5-strategy response under ecosystem-targeted disturbance
		distIdx := e + 2 // D2=Mangrove, D3=Coral, D4=Seagrass, D5=Forest
		if e == EcoSeagrass {
			distIdx = 4
		} else if e == EcoCoral {
			distIdx = 3
		}
		var stratRows [][]string
		for mi := 0; mi < 5; mi++ {
			r := RunEcosystemSim(DefaultSimParams(distIdx, 1, mi, 2, 1, 0))
			stratRows = append(stratRows, []string{
				Strategies[mi].Code,
				FmtFp4(Strategies[mi].CostUnitsFp),
				FmtFp4(r.Eco[e].FinalBiomassFp),
				FmtFp4(r.Eco[e].MinBiomassFp),
				FmtFp4(r.Eco[e].HabitatCoverFp),
				fmt.Sprintf("%d", r.Eco[e].RecoverySteps),
				FmtFp4(r.Eco[e].PrimaryMetricFp),
				FmtFp4(r.Eco[e].SecondMetricFp),
				FmtFp4(r.Eco[e].ThirdMetricFp),
			})
		}
		relStrat := fmt.Sprintf("ecosystems/%s/strategies_%s.csv", eco.Slug, eco.Slug)
		ctx.WriteCSV("S30", relStrat, []string{
			"strat_id", "cost_units", "final_bio", "min_bio", "hab_cover", "recov_steps",
			"primary_metric", "second_metric", "third_metric",
		}, stratRows, "eco_csv")
		filesWritten++
	}
	_ = t0
	return filesWritten
}
