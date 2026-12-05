/**
 * Entity, Role, Ecosystem, and Parent-Child Cascade Topology Registry for Alpage (S12).
 * Locks 1,020 synthetic entities (ENT_0000..ENT_1019), 30 ecosystems (4 locked + 26 synthetic),
 * 330 roles (22 categories x 15 tiers), and 10 upstream-downstream cascade clusters.
 */

import { Rng } from "./rng.js";

export const NUM_ENTITIES = 1020;
export const NUM_ECOSYSTEMS = 30;
export const ENTITIES_PER_ECO = 34; // 30 * 34 = 1,020
export const NUM_ROLE_CATS = 22;
export const NUM_ROLE_TIERS = 15;
export const NUM_ROLES = NUM_ROLE_CATS * NUM_ROLE_TIERS; // 330
export const NUM_CLUSTERS = 10;

export const LOCKED_ECOSYSTEMS: readonly string[] = [
  "AlpineBasins",
  "ReservoirChains",
  "ValleyFarms",
  "TownIntakes",
];

export const SYNTHETIC_ECOSYSTEMS: readonly string[] = [
  "GlacierCirques",
  "MoraineLakes",
  "SluiceChannels",
  "WeirStations",
  "CanalOfftakes",
  "HydropowerPenstocks",
  "IrrigatedTerraces",
  "MunicipalCisterns",
  "SnowfieldGauges",
  "SubalpineMeadows",
  "AlluvialFans",
  "AquiferRecharges",
  "HeadwaterTributaries",
  "DiversionDams",
  "SpillwayBasins",
  "SedimentTraps",
  "ForebayPonds",
  "TailraceChannels",
  "ConfluenceNodes",
  "DrySeasonReserves",
  "OrchardDitches",
  "PastureSprings",
  "MillRaces",
  "FilterGalleries",
  "FrostStoragePonds",
  "OutflowEstuaries",
];

export const ALL_ECOSYSTEMS: readonly string[] = [
  ...LOCKED_ECOSYSTEMS,
  ...SYNTHETIC_ECOSYSTEMS,
];

export const ROLE_CATEGORY_NAMES: readonly string[] = [
  "GlacierAblationNode",
  "SnowpackCollector",
  "MoraineDetention",
  "UpperWeirGate",
  "PrimaryReservoir",
  "SecondaryBuffer",
  "SluiceRegulator",
  "DiversionIntake",
  "PenstockConduit",
  "SedimentSettler",
  "ValleyMainCanal",
  "LateralFeeder",
  "TerraceDistributor",
  "OrchardTurnout",
  "MunicipalTreatment",
  "TownStandpipe",
  "EmergencyReserve",
  "EcologicalBypass",
  "AquiferInfiltration",
  "SpillwayChute",
  "ReturnFlowDrain",
  "GaugingControl",
];

export interface EntityRegistry {
  readonly count: number;
  readonly entityCodes: readonly string[];
  readonly ecoId: Uint8Array;
  readonly roleId: Uint16Array;
  readonly clusterId: Uint8Array;
  readonly tier: Uint8Array;        // 0=headwater, 1=upper_storage, 2=lower_storage, 3=downstream_intake
  readonly parentIdx: Int16Array;   // -1 for tier 0
  readonly childCount: Uint16Array; // exact number of direct children
  readonly priorityClass: Uint8Array; // 1=municipal, 2=ecological, 3=irrigation, 4=surplus
  readonly elevationM: Float64Array;
  readonly storageCapM3: Float64Array;
  readonly snowpackCapM3: Float64Array;
  readonly baseDemandM3: Float64Array;
  readonly evapCoeff: Float64Array;
  readonly seepageCoeff: Float64Array;
  readonly sedimentSensitivity: Float64Array;
  readonly transitLagTicks: Uint8Array;
  readonly ecoStart: Int16Array;
  readonly ecoCount: Int16Array;
  readonly clusterRoots: Int16Array;
  readonly tierLists: readonly Int16Array[];
  readonly roleNames: readonly string[];
}

let cachedRegistry: EntityRegistry | null = null;

export function getRegistry(): EntityRegistry {
  if (cachedRegistry !== null) {
    return cachedRegistry;
  }

  const rng = new Rng(0x12a19a6e);
  const entityCodes: string[] = new Array(NUM_ENTITIES);
  const ecoId = new Uint8Array(NUM_ENTITIES);
  const roleId = new Uint16Array(NUM_ENTITIES);
  const clusterId = new Uint8Array(NUM_ENTITIES);
  const tier = new Uint8Array(NUM_ENTITIES);
  const parentIdx = new Int16Array(NUM_ENTITIES);
  const childCount = new Uint16Array(NUM_ENTITIES);
  const priorityClass = new Uint8Array(NUM_ENTITIES);
  const elevationM = new Float64Array(NUM_ENTITIES);
  const storageCapM3 = new Float64Array(NUM_ENTITIES);
  const snowpackCapM3 = new Float64Array(NUM_ENTITIES);
  const baseDemandM3 = new Float64Array(NUM_ENTITIES);
  const evapCoeff = new Float64Array(NUM_ENTITIES);
  const seepageCoeff = new Float64Array(NUM_ENTITIES);
  const sedimentSensitivity = new Float64Array(NUM_ENTITIES);
  const transitLagTicks = new Uint8Array(NUM_ENTITIES);

  const ecoStart = new Int16Array(NUM_ECOSYSTEMS);
  const ecoCount = new Int16Array(NUM_ECOSYSTEMS);
  for (let e = 0; e < NUM_ECOSYSTEMS; e++) {
    ecoStart[e] = e * ENTITIES_PER_ECO;
    ecoCount[e] = ENTITIES_PER_ECO;
  }

  const roleNames: string[] = new Array(NUM_ROLES);
  for (let c = 0; c < NUM_ROLE_CATS; c++) {
    for (let t = 0; t < NUM_ROLE_TIERS; t++) {
      roleNames[c * NUM_ROLE_TIERS + t] = `${ROLE_CATEGORY_NAMES[c]}_T${String(t + 1).padStart(2, "0")}`;
    }
  }

  // 10 clusters: 102 entities per cluster (10 * 102 = 1020).
  // Assign cluster and tier systematically, while keeping ecoId contiguous (34 per eco)
  // so ecosystem benchmarks can slice or filter cleanly.
  const clusterRoots = new Int16Array(NUM_CLUSTERS);
  const clusterTier1 = new Int16Array(NUM_CLUSTERS * 4);
  const clusterTier2 = new Int16Array(NUM_CLUSTERS * 10);

  // First pass: assign ecoId, entityCodes, clusterId, tier
  for (let i = 0; i < NUM_ENTITIES; i++) {
    entityCodes[i] = `ENT_${String(i).padStart(4, "0")}`;
    const e = Math.floor(i / ENTITIES_PER_ECO);
    ecoId[i] = e;

    const c = i % NUM_CLUSTERS;
    clusterId[i] = c;
    const posInCluster = Math.floor(i / NUM_CLUSTERS); // 0..101

    let t = 3;
    if (posInCluster === 0) {
      t = 0;
      clusterRoots[c] = i;
    } else if (posInCluster <= 4) {
      t = 1;
      clusterTier1[c * 4 + (posInCluster - 1)] = i;
    } else if (posInCluster <= 14) {
      t = 2;
      clusterTier2[c * 10 + (posInCluster - 5)] = i;
    } else {
      t = 3;
    }
    tier[i] = t;

    // Role mapping aligned with tier & ecosystem
    const catBase = t === 0 ? 0 : t === 1 ? 2 : t === 2 ? 6 : 10;
    const catSpan = t === 0 ? 2 : t === 1 ? 4 : t === 2 ? 4 : 12;
    const cat = catBase + ((i + e) % catSpan);
    const rTier = (i * 7 + e * 3) % NUM_ROLE_TIERS;
    roleId[i] = cat * NUM_ROLE_TIERS + rTier;
  }

  // Second pass: parent pointers & physical synthetic parameters
  for (let i = 0; i < NUM_ENTITIES; i++) {
    const c = clusterId[i];
    const t = tier[i];
    const posInCluster = Math.floor(i / NUM_CLUSTERS);

    if (t === 0) {
      parentIdx[i] = -1;
      elevationM[i] = 2900 + rng.nextFloat() * 700;
      snowpackCapM3[i] = 48000 + rng.nextFloat() * 24000;
      storageCapM3[i] = 18000 + rng.nextFloat() * 8000;
      baseDemandM3[i] = 0;
      priorityClass[i] = 2;
      transitLagTicks[i] = 1;
    } else if (t === 1) {
      parentIdx[i] = clusterRoots[c];
      elevationM[i] = 2100 + rng.nextFloat() * 500;
      snowpackCapM3[i] = 12000 + rng.nextFloat() * 8000;
      storageCapM3[i] = 22000 + rng.nextFloat() * 12000;
      baseDemandM3[i] = 6 + rng.nextFloat() * 8;
      priorityClass[i] = 2;
      transitLagTicks[i] = 1 + (i % 2);
    } else if (t === 2) {
      const p1Slot = (posInCluster - 5) % 4;
      parentIdx[i] = clusterTier1[c * 4 + p1Slot];
      elevationM[i] = 1350 + rng.nextFloat() * 450;
      snowpackCapM3[i] = 2000 + rng.nextFloat() * 3000;
      storageCapM3[i] = 14000 + rng.nextFloat() * 9000;
      baseDemandM3[i] = 14 + rng.nextFloat() * 16;
      priorityClass[i] = i % 3 === 0 ? 1 : 2;
      transitLagTicks[i] = 1 + (i % 3);
    } else {
      const p2Slot = (posInCluster - 15) % 10;
      parentIdx[i] = clusterTier2[c * 10 + p2Slot];
      elevationM[i] = 550 + rng.nextFloat() * 600;
      snowpackCapM3[i] = 0;
      storageCapM3[i] = 3500 + rng.nextFloat() * 3000;
      baseDemandM3[i] = 24 + rng.nextFloat() * 32;
      // Ecosystem-aligned priority classes for locked ecosystems
      const e = ecoId[i];
      if (e === 3 || e === 7 || e === 14) {
        // TownIntakes, MunicipalCisterns, MunicipalTreatment-heavy
        priorityClass[i] = 1;
      } else if (e === 2 || e === 10 || e === 20) {
        // ValleyFarms, IrrigatedTerraces, OrchardDitches
        priorityClass[i] = 3;
      } else if (e === 9 || e === 15 || e === 29) {
        priorityClass[i] = 2;
      } else {
        priorityClass[i] = ((i + e) % 4) + 1;
      }
      transitLagTicks[i] = 2 + (i % 3);
    }

    evapCoeff[i] = 0.002 + rng.nextFloat() * 0.006;
    seepageCoeff[i] = 0.001 + rng.nextFloat() * 0.004;
    sedimentSensitivity[i] = 0.4 + rng.nextFloat() * 0.8;
  }

  for (let i = 0; i < NUM_ENTITIES; i++) {
    const p = parentIdx[i];
    if (p >= 0) {
      childCount[p]++;
    }
  }

  const tBuckets: number[][] = [[], [], [], []];
  for (let i = 0; i < NUM_ENTITIES; i++) {
    tBuckets[tier[i]].push(i);
  }
  const tierLists = tBuckets.map((b) => Int16Array.from(b));

  cachedRegistry = {
    count: NUM_ENTITIES,
    entityCodes,
    ecoId,
    roleId,
    clusterId,
    tier,
    parentIdx,
    childCount,
    priorityClass,
    elevationM,
    storageCapM3,
    snowpackCapM3,
    baseDemandM3,
    evapCoeff,
    seepageCoeff,
    sedimentSensitivity,
    transitLagTicks,
    ecoStart,
    ecoCount,
    clusterRoots,
    tierLists,
    roleNames,
  };

  return cachedRegistry;
}
