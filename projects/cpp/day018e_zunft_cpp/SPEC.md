# SPEC: Zunft (day018e_zunft_cpp, Concept S23)

## 1. Domain & Scope (Synthetic)
- **Project**: `day018e_zunft_cpp` — *Zunft: Federasi Restorasi Warisan Budaya dan Guild Pengrajin Sintetis*
- **Concept**: `S23` — Heritage restoration and craft guilds; material scarcity, master-to-apprentice skill transfer, and dependency-constrained restoration sequencing.
- **Language**: C++20 (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude`, `-lpthread -lm`), zero external dependencies.
- **Synthetic Disclaimer**: All entities, parameters, distributions, benchmarks, policies, and outcomes are synthetic model assumptions, not empirical conservation data or restoration advice.
- **Initial Four Locked Ecosystems**: `StoneWorks`, `TimberWorks`, `TextileRooms`, `ArchiveLabs`, expanded to 30 ecosystems (`34` entities each) across `10` guild clusters (`GC_0`–`GC_9`) connected via explicit `eco_graph`.

## 2. Scale `11e15` (5× Output/Manifest/Lines/Theory)
- Entities: `1,020` (`ENT_0000`–`ENT_1019`)
- Canonical Roles: `330` (`22` craft families × `15` tiers)
- Ecosystems: `30` (`34` entities each)
- Directed Pairs/Scenario: `1,039,380` (`1,020 × 1,019`, zero self-pairs, zero missing pairs)
- Time Steps: `630` abstract ticks (3 synthetic work seasons)
- Stages: `165` (`S001`–`S165`), `3,900` sub-entries/stage (`643,500` sub-entries)
- Scenarios: `97,200` (`10` disruptions × `9` scarcity regimes × `5` skill regimes × `4` capacity levels × `6` rules × `9` policies)
- SVG Suite: `49,200` unique valid SVGs across `6` chart types (`bar`, `line`, `scatter`, `heatmap`, `box`, `histogram`), each `<= 15,360` bytes
- Manifest Entries: `791,645` (`>= 791,025`)
- Logical C++ Lines: `>= 20,850`

## 3. Core Mechanisms (`SIM-14`) & Conservation Ledgers (`SIM-15`)
1. `ProcureAndConsumeMaterials` (`src/materials.cpp`): models scarce procurement with `Weibull(1.6, lead_scale)` delivery delay, `9` scarcity regimes (`SCARC_0`–`SCARC_8`), internal federation transfers (`internal_mat_in/out`), material aging/spoilage (`wasted_material_unit`), and salvage authenticity loss (`authenticity_loss_unit`).
2. `TransferMasterSkill` (`src/apprenticeship.cpp`): models master-to-apprentice training via `Beta(alpha, beta)` transfer efficiency, `5` skill regimes (`SKILL_0`–`SKILL_4`), master retirement (`lost_skill_hour_unit`), and cross-guild rotation (`travel_hour_unit`).
3. `SequenceRestorationQueue` (`src/sequencing.cpp`): sorts 30 ecosystems per tick using `6` distinct `OperationRule` priority formulas (`MostEndangeredFirst`, `MaterialAvailableFirst`, `CostFirst`, `SkillTransferFirst`, `VisitorValueFirst`, `AdaptiveTriage`), shoring/scaffolding prerequisite, permit/funding gates, and `Gamma(2.2, 0.5)` work duration.
4. `EvaluateAllPairs` (`src/pairs.cpp`): evaluates all `1,039,380` directed entity pairs with zero heap allocations (`loop_allocs == 0`) using `uint64_t` bitmap audit (`missing_pairs == 0`, `self_pairs == 0`).

Three independent ledgers enforce exact zero residual (`conservation_residual == 0`):
- **Material Ledger**: `initial_material_unit + procured_material_unit + internal_mat_in == consumed_material_unit + wasted_material_unit + internal_mat_out + material_stock`
- **Skill Hour Ledger**: `initial_skill_hour_unit + trained_skill_hour_unit == applied_skill_hour_unit + lost_skill_hour_unit + skill_hours`
- **Workload Ledger**: `initial_backlog_work_unit + newly_damaged_work_unit == completed_work_unit + deferred_loss_work_unit + backlog_work`

## 4. Scenario Grid, Disruptions, & Policies
- **Scarcity (`SCARC_0`–`SCARC_8`)**: Abundant (`1.25x, scale=0.70`), StableLimited (`0.92x, 1.00`), Seasonal (`0.85+0.35*sin, 1.15`), RightTailLead (`0.90x, 1.85`), SingleMaterialShort (`0.78x, 1.30`), DualMaterialShort (`0.68x, 1.45`), Intermittent (`0.35/1.15, 1.35`), PriceSurge (`1.05-0.0007*t, 1.25`), ClusterCorrelated (`0.84x, 1.40`, clusters 0..2).
- **Skill (`SKILL_0`–`SKILL_4`)**: `Beta(6.0,1.6)` (`1.25x`), `Beta(4.2,2.2)` (`1.00x`), `Beta(2.5,3.5)` (`0.72x`), `Beta(3.0,2.8)` (`0.80x`), `Beta(3.4,2.5)` (`0.88x`).
- **Capacity (`CAP_0`–`CAP_3`)**: `0.72x`, `1.00x`, `1.32x`, `1.65x` synthetic workshop/storage/budget multiplier.
- **Disruptions (`D0`–`D9`)**: `D0_Nominal`, `D1_MaterialShortage` (ticks 160–199, 0.18x supply on cluster%3==0), `D2_MasterRetirementWave` (ticks 180–224, +14% loss on cluster%2==0), `D3_DamageSurge` (ticks 140–179, 2.1x Poisson arrival), `D4_PermitFreeze` (ticks 120–159, cluster%3==1 stalled), `D5_FundingGap` (ticks 210–419, 0.62x/0.86x), `D6_ClimateDecayWave` (ticks 210–419, 0.048 decay), `D7_EmergencyShoring` (ticks 260–289), `D8_MaterialSubstitution` (ticks 210–289), `D9_CompoundShortageRetirement` (`D1+D2`).
- **Policies (`POL_0`–`POL_8`)**: Control, StrategicReserve, ApprenticeExpansion, SalvageReuse, VulnerabilityTriage, GuildMasterRotation, ClimateVault, DonorSmoothing, ComboReserveApprentice.

## 5. Hypotheses, Falsifiers, Interaction, & Placebo
- **`H1_POL1_ReserveWaste`**: On `D1`, `POL_1` raises `completed_work_unit >= +5%` AND raises `wasted_material_unit >= +3%` vs `POL_0`. Falsifier: either direction or threshold fails.
- **`H2_POL2_ApprenticeLag`**: Across all scenarios, `POL_2` raises `final_skill_hour_unit >= +5%` AND lowers `applied_skill_hour_unit >= 3%` (`rel_pct <= -3%`) vs `POL_0`. Falsifier: either condition fails.
- **`H3_POL3_SalvageAuthenticity`**: On `D1`, `POL_3` lowers `procured_material_unit >= 5%` (`rel_pct <= -5%`) AND raises `authenticity_loss_unit >= +3%` vs `POL_0`. Falsifier: either direction or threshold fails.
- **Interaction `POL_1 × POL_2` (`POL_8`)**: Evaluates `POL_8` vs additive `(POL_1 - POL_0) + (POL_2 - POL_0)` on `completed_work_unit` and `final_skill_hour_unit`.
- **Placebo (`Placebo_ZeroLabel`)**: `placebo_label` has zero causal effect (bitwise-identical CSV row).
