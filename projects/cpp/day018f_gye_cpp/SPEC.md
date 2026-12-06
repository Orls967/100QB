# SPEC: Gye (day018f_gye_cpp, Concept S24)

## 1. Domain & Scope (Synthetic)
- **Project**: `day018f_gye_cpp` — *Gye: Federasi Pool Asuransi Mutual Petani Sintetis*
- **Concept**: `S24` — Mutual farmer crop insurance pool; correlated crop failures, premiums, and reserves.
- **Language**: C++20 (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude`, `-lpthread -lm`), zero external dependencies.
- **Synthetic Disclaimer**: All entities, parameters, distributions, benchmarks, policies, and outcomes are synthetic model assumptions, not empirical actuarial data, insurance advice, or real-world financial product guidance.
- **Initial Four Locked Ecosystems**: `RiceFarms`, `OrchardFarms`, `DairyFarms`, `VegetableFarms`, expanded to 30 ecosystems (`34` entities each) across `10` zone clusters (`ZC_0`–`ZC_9`) connected via an explicit pool-hazard-reinsurance graph (`pool_graph`), never hash-paired topology.
- **26 Additional Synthetic Ecosystems**: `IrrigationDistricts`, `WeatherStations`, `FloodZones`, `DroughtIndexes`, `PestWatches`, `SeedBanks`, `FertilizerCoops`, `GrainSilos`, `ColdStorages`, `MarketCooperatives`, `LoanUnions`, `Reinsurers`, `ClaimAdjusters`, `FieldInspectors`, `VillageCommittees`, `ExtensionOffices`, `SatelliteIndexes`, `FarmerRegistries`, `PremiumCollectors`, `ReserveFunds`, `GovernmentSubsidies`, `SolidarityFunds`, `DisasterRelief`, `ProcessingMills`, `TransportCoops`, `CropRotationPlans`.
- **Differentiation**: Distinct from Cramér–Lundberg ruin theory (`day003f_ruin_theory`: single insurer, independent claims), copula tail dependence (`day005e_copula_tail_dependence`: static bivariate tail), and Zunft (`day018e_zunft_cpp`: heritage material scarcity and craft skill transfer). Gye models correlated multi-farm crop failures, adverse selection, index payout basis risk, coinsurance, reinsurance, and federation solidarity transfers.

## 2. Scale `11e15` (5× Output/Manifest/Lines/Theory)
- Entities: `1,020` (`ENT_0000`–`ENT_1019`), `34` per ecosystem
- Canonical Roles: `330` (`22` families × `15` roles), each used by `>= 3` entities
- Ecosystems: `30` (`RiceFarms`, `OrchardFarms`, `DairyFarms`, `VegetableFarms`, + 26 synthetic components)
- Directed Pairs/Scenario: `1,039,380` (`1,020 × 1,019`, `missing_pairs == 0`, `self_pairs == 0`)
- Time Steps: `630` abstract ticks (3 synthetic growing seasons: `[0..209]`, `[210..419]`, `[420..629]`)
- Stages: `165` (`S001`–`S165`), `23,975` sub-entries/stage (`>= 3,955,125` manifest entries)
- Scenarios: `97,200` (`10` disruptions × `9` hazard correlation regimes × `5` membership regimes × `4` capacity levels × `6` payout rules × `9` policies)
- SVG Suite: `>= 246,000` unique valid SVGs across `6` chart types (`bar`, `line`, `scatter`, `heatmap`, `box`, `histogram`), each `<= 15,360` bytes, partitioned into `p1_`–`p6_` (`018f1`–`018f6`, `<= 11` MB per `.tar.gz`)
- Logical C++ Lines: `>= 104,250` (separate from `counts.total_lines`)

## 3. Core Mechanisms (`SIM-14`) & Conservation Ledgers (`SIM-15`)
1. `CollectPremiumsAndPoolReserve` (`src/premium.cpp`): collects premiums proportional to insured value and tariff rate, applies subsidies (`POL_7`) or reserve buffer surcharges (`POL_5`), pays admin costs and stop-loss reinsurance premiums (`POL_2`/`POL_8`), and processes adverse-selection withdrawals (`withdrawn_value_unit`), seasonal enrollments (`enrolled_value_unit`), and policy expirations (`expired_value_unit`).
2. `SimulateCorrelatedCropLoss` (`src/hazard.cpp`): generates correlated crop losses across farmers and commodities via shared zone factors (`Gamma`, `Lognormal`, `Poisson`, `Beta`, `Categorical`), `9` hazard regimes (`HAZ_0`–`HAZ_8`), and `10` disruptions (`D0`–`D9`), converting losses into `filed_claim_unit` and computing `loss_correlation_index`.
3. `AdjudicateAndPayClaims` (`src/claims.cpp`, `src/reserve.cpp`): verifies claims via field inspection or weather/satellite index (`POL_3`/`POL_8`, reducing `median_payout_delay_tick` and admin cost while inducing `basis_risk_gap_unit`), applies coinsurance/deductible (`POL_4`) and `6` distinct `PayoutRule` functions (`RULE_0`–`RULE_5`), settles reinsurance recoveries (`reinsurance_received_fund_unit`) and internal solidarity transfers (`POL_6`, zero-sum across federation), and tracks `paid_claim_unit`, `denied_claim_unit`, and `final_open_claim_unit`.
4. `EvaluateAllPairs` (`src/pairs.cpp`): evaluates all `1,039,380` directed entity pairs `(i, j)` (`i != j`) using pre-allocated SoA buffers and `uint64_t` bitmap (`loop_allocs == 0`, `missing_pairs == 0`, `self_pairs == 0`), deterministic `(i, j, scenario_id)` hash noise, and explicit route classification (`shared_hazard_zone`, `risk_pool_link`, `claim_dependency`, `reinsurance_link`, `subsidy_route`, `no_process_route`).

Three independent integer ledgers enforce exact zero residual (`max_conservation_residual == 0`):
- **Reserve Fund Ledger** (`fund-unit`): `initial_reserve_fund_unit + premium_collected_fund_unit + reinsurance_received_fund_unit == claims_paid_fund_unit + admin_cost_fund_unit + reinsurance_premium_paid_fund_unit + final_reserve_fund_unit` (internal solidarity transfers net to zero).
- **Claims Ledger** (`claim-unit`): `initial_open_claim_unit + filed_claim_unit == paid_claim_unit + denied_claim_unit + final_open_claim_unit`.
- **Insured Value Ledger** (`insured-value-unit`): `initial_insured_value_unit + enrolled_value_unit == withdrawn_value_unit + expired_value_unit + final_insured_value_unit`.

## 4. Scenario Grid, Disruptions, & Policies
- **Hazard Correlation (`HAZ_0`–`HAZ_8`)**:
  - `HAZ_0_Independent` (`rho=0.00`, `Gamma(3.0, 0.33)`), `HAZ_1_LowCorr` (`rho=0.20`, `Gamma(2.5, 0.40)`), `HAZ_2_ModerateCorr` (`rho=0.45`, `Gamma(2.0, 0.50)`), `HAZ_3_HighCorr` (`rho=0.75`, `Gamma(1.5, 0.67)`), `HAZ_4_DominantZone` (`1.85x` on `cluster < 3`), `HAZ_5_SeasonalRecurring` (`1.0 + 0.45*sin(2*pi*t/210)`), `HAZ_6_HeavyTailLognormal` (`sigma_ln=0.85`), `HAZ_7_ContagiousNeighbor` (`ZC_k -> ZC_{(k+1)%10}` spillover `0.38`), `HAZ_8_SystemicAllCommodity` (`rho_sys=0.85` macro shock across all 30 ecosystems).
- **Membership (`MEMB_0`–`MEMB_4`)**:
  - `MEMB_0_Stable` (`Beta(2.0, 18.0)`), `MEMB_1_GradualRateExit` (`Beta(3.2, 12.0)`), `MEMB_2_StrongAdverseSelection` (`Beta(4.5, 8.0)`), `MEMB_3_SeasonalEntry` (`Beta(2.8, 10.0)` + ticks `0,210,420` entry), `MEMB_4_ClusterCorrelatedExit` (`Beta(3.8, 9.0)` on `cluster % 3 == 0`).
- **Capacity (`CAP_0`–`CAP_3`)**: `0.72x`, `1.00x`, `1.32x`, `1.65x` synthetic reserve/adjudication/admin multiplier.
- **Payout Rules (`RULE_0`–`RULE_5`)**: `EqualPayout`, `LossProportional`, `NeedFirst`, `ReserveProtect`, `MutualSolidarity`, `AdaptiveCoinsurance`.
- **Disruptions (`D0`–`D9`)**:
  - `D0_Nominal`, `D1_RegionalDrought` (ticks `120–329`, `cluster % 3 == 0`, `2.4x`), `D2_FloodEvent` (ticks `240–279`, `cluster % 2 == 0`, `2.8x`), `D3_PestOutbreak` (ticks `300–509`, neighbor contagion `2.1x`), `D4_PriceCrash` (ticks `210–419`, `-28%` insured value), `D5_MemberExit` (ticks `150–359`, `+18%` low-risk exit), `D6_ReinsurerFailure` (ticks `210–419`, `55%` recovery default), `D7_ClaimFraudWave` (ticks `360–399`, `+40%` invalid claims), `D8_SubsidyCut` (ticks `210–419`, `-70%` subsidy), `D9_CompoundDroughtExit` (`D1 + D5`).
- **Policies (`POL_0`–`POL_8`)**:
  - `POL_0` Control, `POL_1` RiskBasedPremium, `POL_2` StopLossReinsurance, `POL_3` IndexBasedPayout, `POL_4` CoinsuranceDeductible, `POL_5` ReserveBufferTarget, `POL_6` SolidarityTransfer, `POL_7` SubsidizedPremium, `POL_8` ComboReinsIndex (`POL_2 + POL_3`).

## 5. Metrics, Hypotheses, Falsifiers, Interaction, & Placebo
- **Key Metrics** (all finite, `constant_columns == 0`, `SE >= 1e-6`): `claims_paid_fund_unit`, `final_reserve_fund_unit`, `reserve_depletion_unit`, `reinsurance_premium_paid_fund_unit`, `denied_claim_unit`, `member_exit_unit`, `basis_risk_gap_unit`, `median_payout_delay_tick`, `solvency_ratio`, `loss_correlation_index`, `insured_value_retention_ratio`, `median_recovery_tick`.
- **`H1_POL2_ReinsuranceCost`**: On `D1_RegionalDrought`, `POL_2` lowers `reserve_depletion_unit >= 5%` (`rel_pct <= -5%`) AND raises `reinsurance_premium_paid_fund_unit >= 3%` (`rel_pct >= +3%`) vs `POL_0`. Falsifier: either direction or threshold fails.
- **`H2_POL3_IndexBasisRisk`**: Across all scenarios, `POL_3` lowers `median_payout_delay_tick >= 5%` (`rel_pct <= -5%`) AND raises `basis_risk_gap_unit >= 3%` (`rel_pct >= +3%`) vs `POL_0`. Falsifier: either condition fails.
- **`H3_POL4_DeductibleExit`**: On `D5_MemberExit`, `POL_4` lowers `claims_paid_fund_unit >= 5%` (`rel_pct <= -5%`) AND raises `member_exit_unit >= 3%` (`rel_pct >= +3%`) vs `POL_0`. Falsifier: either direction or threshold fails.
- **Interaction `POL_2 × POL_6`**: Evaluates substitutability between stop-loss reinsurance (`POL_2`) and solidarity transfer (`POL_6`) across regional vs systemic (`HAZ_8`) shocks.
- **Placebo (`Placebo_ZeroLabel`)**: Identical PRNG stream and consumption order as `POL_0`, only `placebo_label` shuffled; `selftest` verifies bitwise-identical CSV row on zero-label path.
