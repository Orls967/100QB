// Grid specifications (small & full), full orchestration bundle, worker parity (1/2/4/8), and dump helpers.
import { writeFileSync } from 'node:fs';
import { performance } from 'node:perf_hooks';
import { FULL_N_X, SMALL_N_X } from './bigcount.js';
import {
  ClassRecord,
  FULL_NC,
  FULL_NK,
  FULL_NS,
  FULL_NT,
  FULL_ROWS,
  decodeRowId,
  encodeRowId,
  selectS12Classes,
  sAt,
  thetaAt,
} from './threshold.js';
import { BF_ROW_STRIDE_FULL, BF_WINDOW_LEN_FULL } from './bruteforce.js';
import { xunhuanRowClassify } from './classify.js';
import { evalFTildeJet6Scaled } from './ou_fundamental.js';
import { solveSingleClass } from './threshold.js';
import {
  BruteforceStageResult,
  ClassStageResult,
  ClassifyStageResult,
  McStageResult,
  runA10LocationScaleCheck,
  runA9OrderPlaceboCheck,
  runBruteforceStage,
  runClassStage,
  runClassifyStage,
  runLayerBStage,
  runLayerCMcStage,
} from './pool.js';
import { LayerBResult } from './lcp.js';
import { Fnv1a64, digestPairToHex } from './treehash.js';

export const SMALL_IK = [0, 49, 149]; // kappa in {0.01, 0.50, 1.50}
export const SMALL_IC = [0, 75, 149]; // cHat in {-3.00, 0.00, 2.96}
export const SMALL_IT = [0, 750, 1499]; // theta in {-0.5, 0.0, 749/1500}
export const SMALL_IS = [0, 1, 99, 899]; // s in {0.5, 1.0, 50.0, 450.0}

export interface GridSpec {
  fullMode: boolean;
  kIndices: Int32Array;
  cIndices: Int32Array;
  tIndices: Int32Array;
  sIndices: Int32Array;
  nX: number;
  bfWinLen: number;
  bfRowIds: number[];
}

export function buildGridSpec(fullMode: boolean): GridSpec {
  if (fullMode) {
    const kIndices = new Int32Array(FULL_NK);
    for (let i = 0; i < FULL_NK; i++) kIndices[i] = i;
    const cIndices = new Int32Array(FULL_NC);
    for (let i = 0; i < FULL_NC; i++) cIndices[i] = i;
    const tIndices = new Int32Array(FULL_NT);
    for (let i = 0; i < FULL_NT; i++) tIndices[i] = i;
    const sIndices = new Int32Array(FULL_NS);
    for (let i = 0; i < FULL_NS; i++) sIndices[i] = i;

    const bfRowIds: number[] = [];
    for (let rid = 0; rid < FULL_ROWS; rid += BF_ROW_STRIDE_FULL) {
      bfRowIds.push(rid);
    }
    return {
      fullMode: true,
      kIndices,
      cIndices,
      tIndices,
      sIndices,
      nX: FULL_N_X,
      bfWinLen: BF_WINDOW_LEN_FULL,
      bfRowIds,
    };
  }

  const kIndices = Int32Array.from(SMALL_IK);
  const cIndices = Int32Array.from(SMALL_IC);
  const tIndices = Int32Array.from(SMALL_IT);
  const sIndices = Int32Array.from(SMALL_IS);
  const bfRowIds: number[] = [];
  for (const ik of SMALL_IK) {
    for (const ic of SMALL_IC) {
      for (const it of SMALL_IT) {
        for (const is of SMALL_IS) {
          bfRowIds.push(encodeRowId(ik, ic, it, is));
        }
      }
    }
  }
  return {
    fullMode: false,
    kIndices,
    cIndices,
    tIndices,
    sIndices,
    nX: SMALL_N_X,
    bfWinLen: SMALL_N_X,
    bfRowIds,
  };
}

export interface FullRunBundle {
  spec: GridSpec;
  classStage: ClassStageResult;
  classifyStage: ClassifyStageResult;
  bruteforceStage: BruteforceStageResult;
  layerB: LayerBResult;
  layerBDigestHex: string;
  layerBSec: number;
  mcStage: McStageResult;
  sValidCount: number;
  s12ClassIds: number[];
  a9Mismatches: number;
  a10MaxRelErr: number;
  anchorsSec: number;
  gridChecksumHex: string;
}

export function combineTopDigests(
  laHi: number, laLo: number,
  clHi: number, clLo: number,
  bfHi: number, bfLo: number,
  lbHi: number, lbLo: number,
  lcHi: number, lcLo: number
): string {
  const h = new Fnv1a64();
  h.updateUint64PairBE(laHi, laLo);
  h.updateUint64PairBE(clHi, clLo);
  h.updateUint64PairBE(bfHi, bfLo);
  h.updateUint64PairBE(lbHi, lbLo);
  h.updateUint64PairBE(lcHi, lcLo);
  return h.digestHex();
}

export async function runXunhuanBundle(
  fullMode: boolean,
  workers: number,
  seed: number,
  logProgress = false
): Promise<FullRunBundle> {
  const spec = buildGridSpec(fullMode);

  // Stage 1: Solve dimensionless classes (22,500 in full; 9 in small)
  const classStage = await runClassStage(spec.kIndices, spec.cIndices, fullMode, workers, logProgress);

  // Select S12 classes
  let sValidCount: number;
  let s12ClassIds: number[];
  let s12Classes: ClassRecord[];
  if (fullMode) {
    const sel = selectS12Classes(classStage.zStarTable);
    sValidCount = sel.sValidCount;
    s12ClassIds = sel.s12ClassIds;
    const byId = new Map<number, ClassRecord>();
    for (const c of classStage.classes) byId.set(c.classId, c);
    s12Classes = s12ClassIds.map((cid) => byId.get(cid)!);
  } else {
    // In small mode, pick classes with kappa >= 0.05 and z* in [0.2, 3.0] (or all positive z* classes)
    const valid = classStage.classes.filter((c) => c.kappa >= 0.05 && c.zStar >= 0.2 && c.zStar <= 3.0);
    const chosen = valid.length >= 2 ? valid : classStage.classes.slice(0, 4);
    sValidCount = chosen.length;
    s12ClassIds = chosen.map((c) => c.classId);
    s12Classes = chosen;
  }

  // Stage 2: Exact Layer A classification across all blocks & rows
  const classifyStage = await runClassifyStage(
    classStage.classes,
    classStage.zStarBuf,
    spec.kIndices,
    spec.tIndices,
    spec.sIndices,
    spec.nX,
    fullMode,
    workers,
    logProgress
  );

  // Stage 3: Cell-by-cell brute force verification (243B cells full / 216M cells small)
  const bruteforceStage = await runBruteforceStage(
    spec.bfRowIds,
    classStage.classes,
    spec.nX,
    spec.bfWinLen,
    seed,
    workers,
    logProgress
  );

  // Stage 4: Layer B numerical LCP thresholds
  const lbOut = await runLayerBStage(s12Classes, workers);

  // Stage 5: Layer C Monte Carlo threshold policy
  const mcStage = await runLayerCMcStage(s12Classes, fullMode, seed, workers, logProgress);

  // Stage 6: A9 (PLB_ORDER) and A10 (direct physical location-scale invariance)
  const tAnc0 = performance.now();
  const blockDigestsView = new Uint32Array(classifyStage.blockDigestsBuf);
  const a9BlockIds: number[] = [];
  const a9BlockSlots: number[] = [];
  if (fullMode) {
    // 270 blocks: block_id % 125_000 === 0 (33,750,000 / 125,000 = 270)
    const totalBlocks = FULL_NK * FULL_NC * FULL_NT;
    for (let bid = 0; bid < totalBlocks; bid += 125_000) {
      a9BlockIds.push(bid);
      a9BlockSlots.push(bid);
    }
  } else {
    let slot = 0;
    for (const cls of classStage.classes) {
      for (const it of SMALL_IT) {
        a9BlockIds.push(cls.classId * FULL_NT + it);
        a9BlockSlots.push(slot++);
      }
    }
  }
  const a9Mismatches = await runA9OrderPlaceboCheck(
    a9BlockIds,
    a9BlockSlots,
    classStage.zStarTable,
    blockDigestsView,
    spec.sIndices,
    spec.nX,
    seed,
    workers
  );

  const a10RowIds: number[] = [];
  if (fullMode) {
    // 1,000 rows: row_id % 30_375_000 === 0 (30,375,000,000 / 30,375,000 = 1,000)
    for (let rid = 0; rid < FULL_ROWS; rid += 30_375_000) {
      a10RowIds.push(rid);
    }
  } else {
    for (let i = 0; i < Math.min(12, spec.bfRowIds.length); i++) {
      a10RowIds.push(spec.bfRowIds[i * Math.max(1, Math.floor(spec.bfRowIds.length / 12))]);
    }
  }
  const a10MaxRelErr = await runA10LocationScaleCheck(a10RowIds, classStage.zStarBuf, workers);
  const anchorsSec = (performance.now() - tAnc0) / 1000.0;

  const gridChecksumHex = combineTopDigests(
    classifyStage.layerADigestHi,
    classifyStage.layerADigestLo,
    classStage.classDigestHi,
    classStage.classDigestLo,
    bruteforceStage.bruteforceDigestHi,
    bruteforceStage.bruteforceDigestLo,
    lbOut.layerBDigestHi,
    lbOut.layerBDigestLo,
    mcStage.layerCDigestHi,
    mcStage.layerCDigestLo
  );

  return {
    spec,
    classStage,
    classifyStage,
    bruteforceStage,
    layerB: lbOut.layerB,
    layerBDigestHex: lbOut.layerBDigestHex,
    layerBSec: lbOut.elapsedSec,
    mcStage,
    sValidCount,
    s12ClassIds,
    a9Mismatches,
    a10MaxRelErr,
    anchorsSec,
    gridChecksumHex,
  };
}

export async function runMiniChecksum(workers: number, seed: number): Promise<string> {
  const b = await runXunhuanBundle(false, workers, seed, false);
  return b.gridChecksumHex;
}

export async function checkWorkerParity1248(seed: number): Promise<{ match: boolean; hash: string }> {
  const h1 = await runMiniChecksum(1, seed);
  const h2 = await runMiniChecksum(2, seed);
  const h4 = await runMiniChecksum(4, seed);
  const h8 = await runMiniChecksum(8, seed);
  return { match: h1 === h2 && h1 === h4 && h1 === h8, hash: h1 };
}

export function dumpRowsRange(outPath: string, rowStart: number, rowEnd: number): void {
  const lines: string[] = ['row_id,class_id,ik,ic,it,is,kappa,c_hat,theta,s,z_star,b_star,n_sell,n_hold,outside_grid'];
  const cache = new Map<number, ClassRecord>();
  for (let rid = rowStart; rid <= rowEnd; rid++) {
    const { ik, ic, it, is } = decodeRowId(rid);
    const cid = ik * FULL_NC + ic;
    let cls = cache.get(cid);
    if (!cls) {
      cls = solveSingleClass(ik, ic, undefined, false, false);
      cache.set(cid, cls);
    }
    const theta = thetaAt(it);
    const s = sAt(is);
    const r = xunhuanRowClassify(cls.zStar, theta, s, FULL_N_X);
    lines.push(
      `${rid},${cid},${ik},${ic},${it},${is},${cls.kappa},${cls.cHat},${theta},${s},${cls.zStar.toPrecision(15)},${r.bStar.toPrecision(15)},${r.nSell},${r.nHold},${r.outsideGrid}`
    );
  }
  writeFileSync(outPath, lines.join('\n') + '\n', 'utf8');
}

export function dumpRowCellsSlice(rowId: number, i0: number, count: number): void {
  const { ik, ic, it, is } = decodeRowId(rowId);
  const cls = solveSingleClass(ik, ic, undefined, false, false);
  const theta = thetaAt(it);
  const s = sAt(is);
  const c = theta + cls.cHat / s;
  const r = xunhuanRowClassify(cls.zStar, theta, s, FULL_N_X);
  const twoN = 2.0 * FULL_N_X;
  const nm1 = FULL_N_X - 1.0;
  const iMid = i0 + Math.floor(count / 2);
  const xMid = (2.0 * iMid - nm1) / twoN;
  const z0 = s * (xMid - theta);
  const jet = evalFTildeJet6Scaled(cls.kappa, z0, 1e-14);
  const bMinusC = (cls.zStar - cls.cHat) / s;
  const ratioPref = (bMinusC * Math.exp(jet.shift - cls.shiftStar)) / cls.fStarScaled;
  const hpPref = ratioPref * s;

  process.stdout.write(`# row_id=${rowId} class_id=${cls.classId} kappa=${cls.kappa} cHat=${cls.cHat} theta=${theta} s=${s} z*=${cls.zStar} b*=${r.bStar} i*=${r.iStar}\n`);
  process.stdout.write('i,x_i,h_prime,v_ext,payoff,cls_sell,bf_sell\n');
  for (let k = 0; k < count; k++) {
    const i = i0 + k;
    const xi = (2.0 * i - nm1) / twoN;
    const dz = s * (xi - xMid);
    const vExt =
      ratioPref *
      (jet.f0 +
        dz * (jet.f1 + dz * (0.5 * jet.f2 + dz * ((1 / 6) * jet.f3 + dz * ((1 / 24) * jet.f4 + dz * (1 / 120) * jet.f5)))));
    const hp =
      hpPref * (jet.f1 + dz * (jet.f2 + dz * (0.5 * jet.f3 + dz * ((1 / 6) * jet.f4 + dz * (1 / 24) * jet.f5)))) - 1.0;
    const pay = xi - c;
    const clsSell = i >= r.iStar ? 1 : 0;
    const bfSell = hp >= 0 ? 1 : 0;
    process.stdout.write(`${i},${xi.toPrecision(17)},${hp.toExponential(10)},${vExt.toPrecision(15)},${pay.toPrecision(15)},${clsSell},${bfSell}\n`);
  }
}

void digestPairToHex;
