package main

type SimParams struct {
	DistIdx      int
	EnvIdx       int
	StratIdx     int
	ConnIdx      int
	HarvIdx      int
	InitIdx      int
	DistMultFp   int64
	EnvShiftFp   int64
	InflowMultFp int64
	RecordTrace  bool
}

func DefaultSimParams(di, vi, mi, ci, hi, ii int) SimParams {
	return SimParams{
		DistIdx:      di,
		EnvIdx:       vi,
		StratIdx:     mi,
		ConnIdx:      ci,
		HarvIdx:      hi,
		InitIdx:      ii,
		DistMultFp:   FpScale,
		EnvShiftFp:   0,
		InflowMultFp: FpScale,
		RecordTrace:  false,
	}
}

type Trace10i struct {
	EcoBiomassFp  [NEcos][]int64
	EcoNutrientFp [NEcos][]int64
	EcoDetritusFp [NEcos][]int64
	TotalBioFp    []int64
}

type EcoMetrics struct {
	FinalBiomassFp  int64
	MinBiomassFp    int64
	HabitatCoverFp  int64
	RecoverySteps   int64
	PrimaryMetricFp int64 // Mangrove: recruit_rate; Seagrass: cover_stab; Coral: live_coral_cover; Forest: canopy_bio
	SecondMetricFp  int64 // Mangrove: habitat_persist; Seagrass: grazing_press; Coral: herbivore_ratio; Forest: seedling_recruit
	ThirdMetricFp   int64 // Mangrove: nursery_bio; Seagrass: net_prod; Coral: regime_margin; Forest: drought_resp
}

type SimResult struct {
	TotalInitMassFp  int64
	TotalFinalMassFp int64
	TotalInflowFp    int64
	TotalOutflowFp   int64
	TotalHarvestedFp int64
	MassBalanceErrFp int64
	TotalBiomassFp   int64
	BiodivIndexFp    int64
	EcoEquityJainFp  int64
	EcoGiniFp        int64
	MeanRecoveryStep int64
	RoleViolations   int
	NegativeStates   int
	Eco              [NEcos]EcoMetrics
	RoleContribFp    [NRoles]int64
	Trace            *Trace10i
}

// AllowedInteraction checks if srcRole can trophically or functionally interact with dstRole.
func AllowedInteraction(srcRole, dstRole int) bool {
	if srcRole < 0 || srcRole >= NRoles || dstRole < 0 || dstRole >= NRoles {
		return false
	}
	return (Roles[srcRole].InteractMask & (uint16(1) << uint(dstRole))) != 0
}

func RunEcosystemSim(p SimParams) SimResult {
	dist := Disturbances[p.DistIdx]
	env := EnvRegimes[p.EnvIdx]
	strat := Strategies[p.StratIdx]
	conn := Connectivities[p.ConnIdx]
	harv := Harvests[p.HarvIdx]
	initR := InitRegimes[p.InitIdx]

	var bio [NEntities]int64
	var curEco [NEntities]int
	var nutr [NEcos]int64
	var det [NEcos]int64
	var roleContrib [NRoles]int64

	var totalInitMass int64
	for e := 0; e < NEcos; e++ {
		nutr[e] = FpMul(Ecosystems[e].InitNutrientFp, env.NutrientMul)
		det[e] = Ecosystems[e].InitDetritusFp
		totalInitMass += nutr[e] + det[e]
	}

	for id := 0; id < NEntities; id++ {
		ent := Entities[id]
		curEco[id] = ent.HomeEco
		r := ent.RoleID
		mul := initR.ConsMul
		if r == RoleProducer || r == RoleHabitatBuilder {
			mul = initR.ProdMul
		} else if r == RoleMesopredator || r == RolePredator || r == RoleApexPredator {
			mul = initR.PredMul
		}
		b := FpMul(ent.InitBiomassFp, mul)
		if b < 1000 {
			b = 1000
		}
		bio[id] = b
		totalInitMass += b
	}

	var trace *Trace10i
	if p.RecordTrace {
		trace = &Trace10i{
			TotalBioFp: make([]int64, 0, NSteps),
		}
		for e := 0; e < NEcos; e++ {
			trace.EcoBiomassFp[e] = make([]int64, 0, NSteps)
			trace.EcoNutrientFp[e] = make([]int64, 0, NSteps)
			trace.EcoDetritusFp[e] = make([]int64, 0, NSteps)
		}
	}

	var totalInflow, totalOutflow, totalHarvested int64
	var ecoMinBio [NEcos]int64
	var ecoPreDistBio [NEcos]int64
	var ecoRecovStep [NEcos]int64
	var ecoRecovered [NEcos]bool
	var ecoBioSum [NEcos]int64
	var ecoGrazingFlux [NEcos]int64
	var ecoProdBioSum [NEcos]int64
	var ecoHabBioEnd [NEcos]int64
	var ecoRecruitFlux [NEcos]int64

	for e := 0; e < NEcos; e++ {
		ecoMinBio[e] = 1 << 60
		ecoRecovStep[e] = int64(NSteps)
	}

	migPeriod := 0
	if conn.MigRateFp > 0 {
		migPeriod = 1
	}
	effMigRate := FpMul(conn.MigRateFp, FpScale+strat.CorridorBoostFp)

	for step := 0; step < NSteps; step++ {
		var ecoBio [NEcos]int64
		var ecoRoleBio [NEcos][NRoles]int64
		var ecoIDs [NEcos][NEntities]int
		var ecoCnt [NEcos]int
		for id := 0; id < NEntities; id++ {
			e := curEco[id]
			r := Entities[id].RoleID
			ecoBio[e] += bio[id]
			ecoRoleBio[e][r] += bio[id]
			ecoIDs[e][ecoCnt[e]] = id
			ecoCnt[e]++
		}
		if step == dist.StartStep-1 || (dist.Duration == 0 && step == 20) {
			for e := 0; e < NEcos; e++ {
				ecoPreDistBio[e] = ecoBio[e]
			}
		}

		// 1. Nutrient inflow and outflow
		for e := 0; e < NEcos; e++ {
			inflow := FpMul(FpMul(Ecosystems[e].InflowRateFp, env.NutrientMul), p.InflowMultFp)
			if inflow > 0 {
				nutr[e] += inflow
				totalInflow += inflow
			}
			outflow := FpMul(nutr[e], Ecosystems[e].OutflowRateFp)
			if outflow > nutr[e] {
				outflow = nutr[e]
			}
			nutr[e] -= outflow
			totalOutflow += outflow
		}

		// 2. Decomposer mineralization (detritus -> nutrient) & detritivore intake
		for e := 0; e < NEcos; e++ {
			decompBio := ecoRoleBio[e][RoleDecomposer]
			if decompBio > 0 && det[e] > 0 {
				minRate := Clamp64(250+FpDiv(decompBio, 1200000)*200, 100, 1800)
				mineral := FpMul(det[e], minRate)
				if mineral > det[e] {
					mineral = det[e]
				}
				det[e] -= mineral
				nutr[e] += mineral
				roleContrib[RoleDecomposer] += mineral
			}
		}

		// 3. Producer & HabitatBuilder growth from available nutrients
		for id := 0; id < NEntities; id++ {
			r := Entities[id].RoleID
			if r != RoleProducer && r != RoleHabitatBuilder && r != RoleEcosystemEngineer {
				continue
			}
			e := curEco[id]
			capBoost := FpScale + strat.HabitatBoostFp + FpDiv(ecoRoleBio[e][RoleHabitatBuilder], Ecosystems[e].BaseCapFp)*1500
			effCap := FpMul(Ecosystems[e].BaseCapFp, capBoost)
			headroom := Max64(0, effCap-ecoBio[e])
			if headroom <= 0 || nutr[e] <= 0 {
				continue
			}
			rate := Roles[r].GrowthFp
			if r == RoleProducer {
				pollBoost := FpScale + Clamp64(FpDiv(ecoRoleBio[e][RolePollinator]+ecoRoleBio[e][RoleSeedDisperser], 150000)*400, 0, 2500)
				rate = FpMul(rate, pollBoost)
				if ecoRoleBio[e][RolePollinator]+ecoRoleBio[e][RoleSeedDisperser] > 0 {
					ecoRecruitFlux[e] += FpMul(bio[id], 120)
				}
			} else if r == RoleHabitatBuilder {
				engBoost := FpScale + Clamp64(FpDiv(ecoRoleBio[e][RoleEcosystemEngineer], 100000)*300, 0, 1500)
				rate = FpMul(rate, FpMul(engBoost, FpScale+strat.HabitatBoostFp/2))
			}
			// Env temperature stress
			tempStress := Abs64(env.TempShiftFp+p.EnvShiftFp) / 2
			rate = Max64(100, rate-FpMul(tempStress, Ecosystems[e].TempSensFp/100))

			want := FpMul(bio[id], rate)
			capShare := headroom / 16
			gain := Min64(want, Min64(nutr[e]/4, capShare))
			if gain > 0 {
				nutr[e] -= gain
				bio[id] += gain
				ecoBio[e] += gain
				ecoRoleBio[e][r] += gain
				roleContrib[r] += gain
				if r == RoleProducer {
					roleContrib[RolePollinator] += FpMul(gain, 150)
					roleContrib[RoleSeedDisperser] += FpMul(gain, 150)
				}
			}
		}

		// 4. Detritivore & FilterFeeder intake from detritus
		for id := 0; id < NEntities; id++ {
			r := Entities[id].RoleID
			if r != RoleDetritivore && r != RoleFilterFeeder {
				continue
			}
			e := curEco[id]
			if det[e] <= 0 {
				continue
			}
			want := FpMul(bio[id], Roles[r].GrowthFp)
			intake := Min64(want, det[e]/8)
			if intake > 0 {
				gain := FpMul(intake, Roles[r].FeedEffFp)
				det[e] -= gain // unassimilated (intake - gain) stays in detritus[e]
				bio[id] += gain
				roleContrib[r] += intake
			}
		}

		// 5. Trophic interactions (including Wa-Tor PREY & PREDATOR baseline)
		for id := 0; id < NEntities; id++ {
			r := Entities[id].RoleID
			if Roles[r].InteractMask == 0 {
				continue
			}
			e := curEco[id]
			demand := FpMul(bio[id], Roles[r].GrowthFp)
			if demand <= 0 {
				continue
			}
			// Find valid prey entities in the same ecosystem e
			nInEco := ecoCnt[e]
			var totalAvail int64
			for idx := 0; idx < nInEco; idx++ {
				tid := ecoIDs[e][idx]
				if AllowedInteraction(r, Entities[tid].RoleID) && bio[tid] > 2000 {
					totalAvail += bio[tid] - 2000
				}
			}
			if totalAvail <= 0 {
				// Wa-Tor PREDATOR starvation penalty when prey absent
				if r == RolePredator && bio[id] > 1000 {
					starve := FpMul(bio[id], 350)
					if starve > bio[id]-500 {
						starve = bio[id] - 500
					}
					if starve > 0 {
						bio[id] -= starve
						det[e] += starve
					}
				}
				continue
			}
			takeTotal := Min64(demand, totalAvail/6)
			if takeTotal <= 0 {
				continue
			}
			var takenSum int64
			for idx := 0; idx < nInEco; idx++ {
				tid := ecoIDs[e][idx]
				if AllowedInteraction(r, Entities[tid].RoleID) && bio[tid] > 2000 {
					avail := bio[tid] - 2000
					share := FpMulDiv(takeTotal, avail, totalAvail)
					if share > avail {
						share = avail
					}
					if share > 0 {
						bio[tid] -= share
						takenSum += share
					}
				}
			}
			if takenSum > 0 {
				gain := FpMul(takenSum, Roles[r].FeedEffFp)
				rem := takenSum - gain
				bio[id] += gain
				det[e] += rem
				roleContrib[r] += takenSum
				if r == RoleGrazer {
					ecoGrazingFlux[e] += takenSum
				}
			}
		}

		// 6. Natural + disturbance mortality (biomass -> detritus) & harvest (biomass -> harvested)
		inDist := dist.Duration > 0 && step >= dist.StartStep && step < dist.StartStep+dist.Duration
		for id := 0; id < NEntities; id++ {
			e := curEco[id]
			r := Entities[id].RoleID
			mortRate := Roles[r].MortFp
			if inDist && (dist.TargetEco == -1 || dist.TargetEco == e) {
				sev := FpMul(dist.SeverityFp, p.DistMultFp)
				// Keystone protection & habitat restoration mitigate disturbance mortality
				mitig := strat.KeystoneProtFp/4 + strat.HabitatBoostFp/5
				effSev := Max64(200, sev-mitig)
				mortRate += effSev / 12
			}
			if r == RolePredator || r == RoleApexPredator || r == RoleMesopredator {
				mortRate = Max64(80, mortRate-strat.KeystoneProtFp/20)
			}
			mort := FpMul(bio[id], mortRate)
			if mort > bio[id]-500 {
				mort = Max64(0, bio[id]-500)
			}
			if mort > 0 {
				bio[id] -= mort
				det[e] += mort
			}

			// Harvest on harvestable marine/coastal roles
			if harv.RateFp > 0 && (r == RolePrey || r == RoleGrazer || r == RoleOmnivore || r == RoleMesopredator || r == RolePredator) {
				hAmt := FpMul(bio[id], harv.RateFp)
				if hAmt > bio[id]-500 {
					hAmt = Max64(0, bio[id]-500)
				}
				if hAmt > 0 {
					bio[id] -= hAmt
					totalHarvested += hAmt
				}
			}
		}

		// 7. Migration & Nutrient Transport across connected ecosystems (role & homeEco never change)
		if migPeriod > 0 && step%4 == 0 {
			for id := 0; id < NEntities; id++ {
				r := Entities[id].RoleID
				if !Roles[r].CanMigrate {
					continue
				}
				fromEco := curEco[id]
				// Deterministic ring/archipelago migration target
				toEco := (fromEco + 1 + (id % 2)) % NEcos
				if (step/4)%2 == 1 {
					toEco = Entities[id].HomeEco
				}
				if toEco != fromEco {
					curEco[id] = toEco
					if r == RoleNutrientTransport && nutr[fromEco] > 5000 {
						tNutr := Min64(FpMul(nutr[fromEco], effMigRate/4), nutr[fromEco]/10)
						if tNutr > 0 {
							nutr[fromEco] -= tNutr
							nutr[toEco] += tNutr
							roleContrib[RoleNutrientTransport] += tNutr
						}
					}
				}
			}
		}

		// 8. Step summaries & recovery tracking
		var stepEcoBio [NEcos]int64
		var stepTotalBio int64
		for id := 0; id < NEntities; id++ {
			e := curEco[id]
			stepEcoBio[e] += bio[id]
			stepTotalBio += bio[id]
			if Entities[id].RoleID == RoleProducer {
				ecoProdBioSum[e] += bio[id]
			}
		}
		for e := 0; e < NEcos; e++ {
			ecoBioSum[e] += stepEcoBio[e]
			if stepEcoBio[e] < ecoMinBio[e] {
				ecoMinBio[e] = stepEcoBio[e]
			}
			if dist.Duration > 0 && step >= dist.StartStep+dist.Duration && !ecoRecovered[e] {
				if stepEcoBio[e] >= FpMul(ecoPreDistBio[e], 9000) {
					ecoRecovStep[e] = int64(step - (dist.StartStep + dist.Duration) + 1)
					ecoRecovered[e] = true
				}
			}
		}
		if trace != nil {
			trace.TotalBioFp = append(trace.TotalBioFp, stepTotalBio)
			for e := 0; e < NEcos; e++ {
				trace.EcoBiomassFp[e] = append(trace.EcoBiomassFp[e], stepEcoBio[e])
				trace.EcoNutrientFp[e] = append(trace.EcoNutrientFp[e], nutr[e])
				trace.EcoDetritusFp[e] = append(trace.EcoDetritusFp[e], det[e])
			}
		}
	}

	// Finalize mass balance & ecosystem-specific metrics
	var res SimResult
	res.TotalInitMassFp = totalInitMass
	res.TotalInflowFp = totalInflow
	res.TotalOutflowFp = totalOutflow
	res.TotalHarvestedFp = totalHarvested
	res.RoleContribFp = roleContrib
	res.Trace = trace

	var ecoFinalBio [NEcos]int64
	var ecoFinalProd [NEcos]int64
	var ecoFinalGrazer [NEcos]int64
	var ecoFinalPrey [NEcos]int64
	var ecoActiveRoles [NEcos]uint16
	var allActiveRoles uint16

	for id := 0; id < NEntities; id++ {
		if bio[id] < 0 {
			res.NegativeStates++
		}
		e := curEco[id]
		r := Entities[id].RoleID
		ecoFinalBio[e] += bio[id]
		res.TotalBiomassFp += bio[id]
		if bio[id] > 0 {
			ecoActiveRoles[e] |= uint16(1) << uint(r)
			allActiveRoles |= uint16(1) << uint(r)
		}
		if r == RoleProducer {
			ecoFinalProd[e] += bio[id]
		} else if r == RoleHabitatBuilder {
			ecoHabBioEnd[e] += bio[id]
		} else if r == RoleGrazer {
			ecoFinalGrazer[e] += bio[id]
		} else if r == RolePrey {
			ecoFinalPrey[e] += bio[id]
		}
	}

	var totalMassFinal int64
	for e := 0; e < NEcos; e++ {
		if nutr[e] < 0 || det[e] < 0 {
			res.NegativeStates++
		}
		totalMassFinal += nutr[e] + det[e] + ecoFinalBio[e]
	}
	res.TotalFinalMassFp = totalMassFinal
	res.MassBalanceErrFp = Abs64((totalInitMass + totalInflow) - (totalMassFinal + totalHarvested + totalOutflow))

	activeRoleCount := 0
	for r := 0; r < NRoles; r++ {
		if (allActiveRoles & (uint16(1) << uint(r))) != 0 {
			activeRoleCount++
		}
	}
	res.BiodivIndexFp = FpDiv(int64(activeRoleCount)*FpScale, int64(NRoles)*FpScale) * FpScale
	res.BiodivIndexFp = int64(activeRoleCount) * FpScale / int64(NRoles)

	ecoNorm := make([]int64, NEcos)
	var recovSum int64
	for e := 0; e < NEcos; e++ {
		habCover := Clamp64(FpDiv(ecoHabBioEnd[e], Ecosystems[e].BaseCapFp/4), 0, FpScale)
		ecoNorm[e] = FpDiv(ecoFinalBio[e], Ecosystems[e].BaseCapFp)
		recStep := ecoRecovStep[e]
		if dist.Duration == 0 {
			recStep = 0
		}
		recovSum += recStep
		res.Eco[e] = EcoMetrics{
			FinalBiomassFp: ecoFinalBio[e],
			MinBiomassFp:   ecoMinBio[e],
			HabitatCoverFp: habCover,
			RecoverySteps:  recStep,
		}
		switch e {
		case EcoMangrove:
			res.Eco[e].PrimaryMetricFp = FpDiv(ecoRecruitFlux[e], Max64(1, ecoBioSum[e]/int64(NSteps)))
			res.Eco[e].SecondMetricFp = habCover
			res.Eco[e].ThirdMetricFp = ecoFinalPrey[e] + ecoFinalProd[e]/2
		case EcoSeagrass:
			meanB := Max64(1, ecoBioSum[e]/int64(NSteps))
			swing := FpDiv(ecoFinalBio[e]-ecoMinBio[e], meanB)
			res.Eco[e].PrimaryMetricFp = Max64(0, FpScale-swing)
			res.Eco[e].SecondMetricFp = FpDiv(ecoGrazingFlux[e], Max64(1, ecoProdBioSum[e]/int64(NSteps)))
			res.Eco[e].ThirdMetricFp = ecoFinalProd[e] - ecoMinBio[e]/4
		case EcoCoral:
			res.Eco[e].PrimaryMetricFp = habCover
			denom := Max64(1, ecoFinalGrazer[e]+ecoFinalProd[e])
			res.Eco[e].SecondMetricFp = FpDiv(ecoFinalGrazer[e], denom)
			res.Eco[e].ThirdMetricFp = habCover - FpDiv(ecoFinalProd[e], Ecosystems[e].BaseCapFp/2)
		case EcoForest:
			res.Eco[e].PrimaryMetricFp = ecoHabBioEnd[e] + ecoFinalProd[e]
			res.Eco[e].SecondMetricFp = FpDiv(ecoRecruitFlux[e], Max64(1, ecoFinalBio[e]))
			res.Eco[e].ThirdMetricFp = FpDiv(ecoMinBio[e], Max64(1, ecoPreDistBio[e]))
		}
	}
	res.MeanRecoveryStep = recovSum * FpScale / int64(NEcos)
	res.EcoEquityJainFp = JainEquityFp(ecoNorm)
	res.EcoGiniFp = GiniCoeffFp(ecoNorm)
	return res
}
