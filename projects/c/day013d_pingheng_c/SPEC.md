# SPEC: `day013d_pingheng_c` — Pingheng Synthetic Power Grid & Energy Exchange Federation

> **Status**: LOCKED (pre-run). All 60 criteria (`C01`–`C60`), hypotheses (`C27`–`C36`), falsifiers, SE-floor (`1e-9`), and model parameters are fixed prior to full simulation execution.
> **Disclaimer**: 100% synthetic domain model. Not real power grid data, not an operational dispatch or capacity planning tool; no real utilities, operators, or regions are modeled.

## 1. Upscale Table (`day013c` Actual -> `day013d` Locked)

| Metric | `day013c` (Actual) | Target (`>= x1.25`) | `day013d` Locked | Ratio |
|---|---:|---:|---:|---:|
| Entities | 2,160 | >= 2,700 | **2,700** (`ENT_0000`–`ENT_2699`) | 1.250x |
| Canonical Roles | 720 | >= 900 | **900** (75 × 12) | 1.250x |
| Ecosystems | 60 | >= 75 | **75** (36 entities each) | 1.250x |
| Scenarios | 225,000 | >= 281,250 | **281,250** | 1.250x |
| Directed Pairs / Scenario | 4,663,440 | >= 5,829,300 | **7,287,300** (`2700 × 2699`) | 1.563x |
| Time Steps | 1,290 | >= 1,613 | **1,620** | 1.256x |
| Stages | 343 | >= 429 | **429** (`S001`–`S429`) | 1.251x |
| A Priori Criteria | 48 | >= 60 | **60** (`C01`–`C60`) | 1.250x |
| Valid XML SVGs | 19,000 | >= 23,800 | **24,600** | 1.295x |
| Logical Manifest Entries | 244,439 | >= 305,600 | **>= 306,279** | >= 1.253x |
| Logical C11 Lines | 7,196 | >= 9,200 | **>= 9,400** | >= 1.306x |
| Explanation Theory Points | >= 76 | >= 96 | **>= 100** | >= 1.316x |
| Peak RSS | 40.92 MB | <= 1,024 MB | **<= 1,024 MB** | <= 1.000x |

## 2. Domain Architecture & Conservation Ledger

- **Flow Unit**: `1 unit` = 1 synthetic MWh (`int64_t` exact integer accounting).
- **Non-Degenerate Per-Pair Evaluation**: Every directed pair `(i, j)` (`i != j`) is evaluated directly from both entities' attributes (`capacity_mw`, `unit_cost`, `quality_tol`, `emission_intensity`, `supply_bias`, `demand_bias`, `grid_tier`, `role_local`) plus deterministic pair hash `mix64(i, j, scenario_seed)`. No ecosystem-level weight table shortcut is used.
- **Exact Audited Conservation Ledger** (each component computed independently from physical/market limits; zero tautological remainder):
  ```
  offered_mwh == delivered_mwh + stored_mwh + rejected_mwh + lost_mwh + queued_mwh
  ```
  - `delivered_mwh`: Energy matched and delivered within line capacity and recipient demand.
  - `stored_mwh`: Energy charged into storage/flexibility assets within independent storage headroom.
  - `rejected_mwh`: Energy blocked by grid-code/emission/cost mismatch (`R_rule`) plus congestion overflow (`R_cong`).
  - `lost_mwh`: Transmission line losses (`I^2R` tier proxy) and rule-based curtailment.
  - `queued_mwh`: Energy deferred into independent capacity/ramp queue headroom.

## 3. Factorial Grid (`281,250` Scenarios)

`10` Disruptions × `25` Mix/Stability Regimes × `5` Fuel Price Regimes × `5` Grid Capacities × `5` Contract Rules × `9` Policies = **`281,250`**.

- **10 Disruptions (`D0`–`D9`)**: `D0_NormalOps`, `D1_PeakLoadSurge`, `D2_HydroDrought`, `D3_HeatWave`, `D4_StormOutage`, `D5_LineFailure`, `D6_FuelScarcity`, `D7_PriceSpike`, `D8_CyberAttack`, `D9_MassMaintenance`.
- **25 Mix/Stability Regimes (`M00`–`M24`)**: Varying VRE share (10%–85%), inertia floor (2000–9000 bps), emission cap (80–900 gCO2/kWh), and variability (150–3500 bps).
- **5 Fuel Price Regimes (`F0`–`F4`)**: `F0_VeryLow`, `F1_Low`, `F2_Moderate`, `F3_High`, `F4_Crisis`.
- **5 Grid Capacities (`K0`–`K4`)**: `K0_Constrained` (0.65x), `K1_Tight` (0.82x), `K2_Standard` (1.00x), `K3_Expanded` (1.22x), `K4_Resilient` (1.45x).
- **5 Contract Rules (`C0`–`C4`)**: `C0_SpotOnly`, `C1_BilateralPPA`, `C2_CfDTwoWay`, `C3_FirmCapacity`, `C4_AncillaryBundled`.
- **9 Policies (`P0`–`P8`)**: `P0_NoIntervention`, `P1_NodalPricing`, `P2_LongTermContracts`, `P3_StorageIncentive`, `P4_DemandResponse`, `P5_EmissionCap`, `P6_CapacityReserve`, `P7_CrossRegionCoord`, `P8_BalancedPackage`.

## 4. 75 Ecosystems (`E00`–`E74`, 36 Entities Each) & 900 Roles (`R000`–`R899`)

1. `CoalFleet`, 2. `GasCcgt`, 3. `GasPeaker`, 4. `NuclearSmr`, 5. `HydroRunOfRiver`, 6. `HydroReservoir`, 7. `PumpedHydro`, 8. `Geothermal`, 9. `BiomassPlants`, 10. `BiogasDigesters`, 11. `WasteToEnergy`, 12. `SolarUtility`, 13. `SolarRooftop`, 14. `SolarFloating`, 15. `WindOnshore`, 16. `WindOffshore`, 17. `TidalStream`, 18. `WaveEnergy`, 19. `HydrogenElectrolysis`, 20. `HydrogenStorage`, 21. `GridBatteries`, 22. `HomeBatteries`, 23. `EvFleetV2g`, 24. `FlywheelStorage`, 25. `ThermalStorage`, 26. `CompressedAir`, 27. `IndustrialDemandResponse`, 28. `ResidentialDemandResponse`, 29. `Microgrids`, 30. `TransmissionHv`, 31. `DistributionMv`, 32. `Interconnectors`, 33. `Substations`, 34. `SmartMeters`, 35. `Retailers`, 36. `TradingDesks`, 37. `CapacityMarket`, 38. `FrequencyControl`, 39. `BlackStartServices`, 40. `CurtailmentCoordination`, 41. `GridCodeCompliance`, 42. `CarbonOffsets`, 43. `GuaranteesOfOrigin`, 44. `GasSupply`, 45. `CoalSupply`, 46. `Biofuels`, 47. `LngTerminals`, 48. `GasPipelines`, 49. `DistrictHeating`, 50. `HeatPumps`, 51. `CombinedHeatPower`, 52. `DistrictCooling`, 53. `CommunityEnergy`, 54. `OffGridVillages`, 55. `EnergyCooperatives`, 56. `DataCenterLoad`, 57. `RailElectrification`, 58. `PortShoreSupply`, 59. `EvChargingPublic`, 60. `EvChargingDepots`, 61. `BuildingEms`, 62. `StreetLighting`, 63. `WaterPumpingLoad`, 64. `DesalinationLoad`, 65. `SteelArcFurnace`, 66. `AluminiumSmelter`, 67. `CementKilns`, 68. `FertilizerElectrolysis`, 69. `MarketRegulator`, 70. `SystemOperator`, 71. `ForecastProviders`, 72. `GridCybersecurity`, 73. `MaintenanceContractors`, 74. `FuelPriceIndices`, 75. `MeteringAudit`.

12 functional roles per ecosystem family: `DispatchOperator`, `CapacityPlanner`, `PowerTrader`, `SubstationEngineer`, `MeterAuditor`, `LoadBalancer`, `FrequencyController`, `ProtectionSpecialist`, `StorageScheduler`, `CongestionAnalyst`, `GridCodeInspector`, `OutageCoordinator`.

## 5. Statistical Rules, SE-Floor & Falsifiable Hypotheses (`C01`–`C60`)

- **SE-Floor**: `SE_FLOOR_REL = 1e-9`. Any statistical test with `se <= SE_FLOOR_REL * max(1.0, |mean|)` is marked `hampa` (never `tercapai`).
- **Non-Degenerate Floor**: Relative difference between true per-pair total and ecosystem-aggregated proxy must exceed `0.005` (`0.5%`).
- **Hypotheses & Falsifiers (`C27`–`C35`)** (evaluated on `N=48` stochastic sentinel replications, `>= 3 SE` threshold):
  - `C27`: `P1_NodalPricing` lowers `congestion_idx` on `D1_PeakLoadSurge` (`diff < -0.02`, `|t| >= 3`). *Falsifier*: `diff >= -0.02` or `|t| < 3`.
  - `C28`: `P3_StorageIncentive` lowers `curtailment_ratio` on high-VRE `M20` (`diff < -0.015`, `|t| >= 3`). *Falsifier*: `diff >= -0.015` or `|t| < 3`.
  - `C29`: `P4_DemandResponse` lowers `peak_load_ratio` on `D1_PeakLoadSurge` (`diff < -0.02`, `|t| >= 3`). *Falsifier*: `diff >= -0.02` or `|t| < 3`.
  - `C30`: `P5_EmissionCap` lowers `emission_intensity` (`diff < -15.0`, `|t| >= 3`) while raising `unit_dispatch_cost` (`diff > 1.0`). *Falsifier*: fails either direction or `|t| < 3`.
  - `C31`: `P6_CapacityReserve` lowers `unserved_ratio` on `D2_HydroDrought` (`diff < -0.015`, `|t| >= 3`). *Falsifier*: `diff >= -0.015` or `|t| < 3`.
  - `C32`: `P7_CrossRegionCoord` raises `delivered_ratio` on `D5_LineFailure` (`diff > 0.02`, `|t| >= 3`). *Falsifier*: `diff <= 0.02` or `|t| < 3`.
  - `C33`: `P2_LongTermContracts` lowers `price_variance` on `D7_PriceSpike` (`diff < -0.02`, `|t| >= 3`). *Falsifier*: `diff >= -0.02` or `|t| < 3`.
  - `C34`: `P8_BalancedPackage` outperforms `P0_NoIntervention` on composite `stability_score` (`diff > 0.05`, `|t| >= 3`). *Falsifier*: `diff <= 0.05` or `|t| < 3`.
  - `C35` (Negative Control): On `D0_NormalOps + M00 + K4_Resilient`, `P3_StorageIncentive` does NOT significantly lower `curtailment_ratio` (`|diff| < 0.01` or `|t| < 3`). *Falsifier*: large significant drop (`diff <= -0.01` and `|t| >= 3`).
- **60 Criteria (`C01`–`C60`)**: Exact dimensions (`C01`), role coverage (`C02`), bitmap all-pairs (`C03`), holed negative control (`C04`), pair sensitivity (`C05`), non-degenerate loop (`C06`), reference trace (`C07`), independent ledger (`C08`), finite bounds (`C09`), hand fixtures (`C10`), 75 distinct benchmarks (`C11`), determinism & worker parity (`C12`), output volumes (`C13`), constant column audit (`C14`), vacuous flags (`C15`), negative controls (`C16`), archive verify (`C17`), logical C lines >= 9200 (`C18`), CRN 9-policy contrast (`C19`), clean tracked (`C20`), synthetic scope (`C21`), SE-floor (`C22`), mix sensitivity (`C23`), CSV schema (`C24`), CSV hash parity (`C25`), upscale >= 1.25x (`C26`), hypotheses & neg ctrl (`C27`–`C35`), VRE vs dispatchable gradient (`C36`), portability `-O0/-O2` (`C37`), zero loop allocs (`C38`), peak RSS <= 1 GB (`C39`), 429 stage manifest (`C40`), >= 96 doc theory points (`C41`), <= 150 tracked files (`C42`), <= 5 MB non-archive (`C43`), cross vs within rejection (`C44`), `ecosystems.csv` ledger sum (`C45`), small partial repro (`C46`), stochastic variance > floor (`C47`), test power/CI width (`C48`), N=24 vs N=48 convergence <= 2% (`C49`), pre-run SPEC hash lock (`C50`), standard `results.json` schema (`C51`), valid status enum (`C52`), zero dead modules (`C53`), `run_completed_without_errors` (`C54`), CSV random 1000-row reconciliation (`C55`), generator emission rank correlation (`C56`), master-seed robustness >= 80% (`C57`), -25% size robustness >= 80% (`C58`), doc deviations (`C59`), final report status count sync (`C60`).
