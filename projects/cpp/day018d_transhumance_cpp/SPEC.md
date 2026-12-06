# SPEC: Transhumance (day018d_transhumance_cpp, Concept S22)

## 1. Domain & Scope
- **Project**: `day018d_transhumance_cpp` (Transhumance: Federasi Koridor Satwa dan Perlintasan Jalan Sintetis)
- **Concept**: S22 — Wildlife corridors and road crossings; migration routes, habitat fragmentation, and wildlife bridges.
- **Language / Standard**: C++20 (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude`, `-lpthread -lm`), zero external libraries.
- **Initial Four Ecosystems**: `ForestCorridors`, `RiverBanks`, `RoadCrossings`, `FarmEdges`, expanded to 30 ecosystems across 10 corridor clusters.

## 2. Scale `11e15` Parameters
- Entities: `1,020` (`ENT_0000`–`ENT_1019`, 34 per ecosystem)
- Roles: `330` (`22` specializations × `15` guilds/tiers; all 330 assigned)
- Ecosystems: `30` (`10` corridor clusters)
- Directed Pairs per Scenario: `1,020 × 1,019 = 1,039,380` (zero self-pairs, zero missing pairs)
- Time Steps: `630` ticks per scenario
- Stages: `165` (`S001`–`S165`), `310` sub-entries/stage (`51,150` sub-entries)
- Scenarios: `97,200` (`10` disruptions × `9` migration regimes × `5` traffic regimes × `4` capacity levels × `6` operation rules × `9` policies)
- SVG Reports: `9,840` unique valid SVGs across 6 chart types (`bar`, `line`, `scatter`, `heatmap`, `box`, `histogram`), each `<= 15,360` bytes
- Manifest Entries: `159,935` (`>= 158,205` required)

## 3. Core Mechanisms (`SIM-14`) & Conservation Ledgers (`SIM-15`)
1. `MoveAlongMigrationRoutes`: seasonal migration movement across the 30-ecosystem `eco_graph`, modulated by `MigrationRegime`, `OperationRule`, `DisruptionProfile`, `PolicyId`, and `connectivity_ratio`.
2. `ResolveRoadCrossings`: road-crossing throughput, collision mortality, turned-back animals, traffic delays, traffic diversions, and crossing-structure utilization.
3. `FragmentAndRestoreHabitat`: discrete habitat area tracking (`init_area + restored_area - lost_area - current_area == 0`) updating `connectivity_ratio` and `fragmentation_index`.
4. `EvaluateAllPairs`: zero-heap-allocation (`loop_allocs == 0`) evaluation of all `1,039,380` directed entity pairs with `uint64_t` bitmap completeness verification.

All three ledgers (Population, Crossing, Habitat) enforce exact zero residual (`conservation_residual == 0`).

## 4. Hypotheses & Placebo Control
- `H1_POL2_FenceBarrier`: On `D1`, `POL_2` lowers `collision_death_unit` by `>= 5%` and raises `turned_back_crossing_unit` by `>= 3%` vs `POL_0`.
- `H2_POL3_SpeedDelay`: Across scenarios, `POL_3` lowers `collision_death_unit` by `>= 5%` and raises `traffic_delay_tick_unit` by `>= 3%` vs `POL_0`.
- `H3_POL5_ClosureDiversion`: On `D1`, `POL_5` raises `safe_crossing_unit` by `>= 5%` and raises `traffic_diversion_unit` vs `POL_0`.
- `Interaction_POL1_POL2`: Evaluates non-additive interaction between `POL_1` and `POL_2` in `POL_8`.
- `Placebo_ZeroLabel`: `placebo_label` has zero causal effect (bitwise-identical scenario output).
