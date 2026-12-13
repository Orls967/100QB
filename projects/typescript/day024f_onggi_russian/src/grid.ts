// Grid orchestration, full/small mode definitions, worker parity check, and dump utilities.

import * as fs from 'node:fs';
import { FULL_NY, SMALL_NY } from './bigcount.js';
import { onggiRowClassify } from './classify.js';
import { LayerBResult } from './lcp.js';
import {
  BruteforceStageResult,
  ClassifyStageResult,
  McStageResult,
  runBruteforceStage,
  runClassifyStage,
  runLayerBStage,
  runLayerCMcStage,
} from './pool.js';
import {
  FULL_BLOCKS,
  FULL_NL,
  FULL_NS,
  FULL_ROWS,
  deltaBpAt,
  decodeRowId,
  encodeBlockId,
  encodeRowId,
  evalHPrimeAtY,
  evalVExtOverPsiAtY,
  lambdaBpAt,
  rBpAt,
  selectS12Rows,
  sigmaBpAt,
  solveRussianFromRowId,
} from './russian.js';
import { combineDigestsBE, digestPairToHex } from './treehash.js';
import { buildLayerCMcJobs } from './worker_tasks.js';

export const SMALL_IR = [0, 5, 74];
export const SMALL_ID = [0, 4, 35];
export const SMALL_IS = [0, 49, 149];
export const SMALL_IL = [0, 19, 39, 299];

export interface GridSpec {
  fullMode: boolean;
  blockIds: Int32Array;
  sIndices: Int32Array;
  lIndices: Int32Array;
  bfRowIds: Int32Array;
  ny: number;
  invScale: number;
  winLen: number;
  sampleStride: number;
  anchorStride: number;
}

export function buildGridSpec(fullMode: boolean): GridSpec {
  if (fullMode) {
    const blockIds = new Int32Array(FULL_BLOCKS);
    for (let b = 0; b < FULL_BLOCKS; b++) blockIds[b] = b;
    const sIndices = new Int32Array(FULL_NS);
    for (let i = 0; i < FULL_NS; i++) sIndices[i] = i;
    const lIndices = new Int32Array(FULL_NL);
    for (let i = 0; i < FULL_NL; i++) lIndices[i] = i;
    const bfRows: number[] = [];
    for (let r = 0; r < FULL_ROWS; r += 50000) bfRows.push(r);
    return {
      fullMode: true,
      blockIds,
      sIndices,
      lIndices,
      bfRowIds: Int32Array.from(bfRows),
      ny: FULL_NY,
      invScale: 1e-12,
      winLen: 100_000_000,
      sampleStride: 6075,
      anchorStride: 50,
    };
  }
  const blocks: number[] = [];
  for (const ir of SMALL_IR) {
    for (const id of SMALL_ID) blocks.push(encodeBlockId(ir, id));
  }
  const bfRows: number[] = [];
  for (const ir of SMALL_IR) {
    for (const id of SMALL_ID) {
      for (const is of SMALL_IS) {
        for (const il of SMALL_IL) {
          bfRows.push(encodeRowId(ir, id, is, il));
        }
      }
    }
  }
  return {
    fullMode: false,
    blockIds: Int32Array.from(blocks),
    sIndices: Int32Array.from(SMALL_IS),
    lIndices: Int32Array.from(SMALL_IL),
    bfRowIds: Int32Array.from(bfRows),
    ny: SMALL_NY,
    invScale: 1e-6,
    winLen: SMALL_NY,
    sampleStride: 1,
    anchorStride: 1,
  };
}

export interface FullRunBundle {
  fullMode: boolean;
  sValidCount: number;
  s12RowIds: number[];
  classify: ClassifyStageResult;
  bruteforce: BruteforceStageResult;
  layerB: LayerBResult;
  layerC: McStageResult;
  gridChecksumHex: string;
}

export function combineTopDigests(
  aHi: number, aLo: number,
  bfHi: number, bfLo: number,
  bHi: number, bLo: number,
  cHi: number, cLo: number,
): string {
  const arr = new Uint32Array([aHi, aLo, bfHi, bfLo, bHi, bLo, cHi, cLo]);
  const [hi, lo] = combineDigestsBE(arr, 4);
  return digestPairToHex(hi, lo);
}

export async function runOnggiBundle(
  fullMode: boolean,
  seed: number,
  workers: number,
  logProgress: boolean,
  overrideBlockOrder?: Int32Array,
  dumpRowsPath?: string,
): Promise<FullRunBundle> {
  const spec = buildGridSpec(fullMode);
  const { sValidCount, s12RowIds } = selectS12Rows();
  const blocksToRun = overrideBlockOrder ?? spec.blockIds;

  const classify = await runClassifyStage(
    blocksToRun,
    spec.sIndices,
    spec.lIndices,
    spec.ny,
    spec.invScale,
    spec.sampleStride,
    spec.anchorStride,
    workers,
    true,
    logProgress,
  );

  if (dumpRowsPath) {
    dumpAllRowsCsv(dumpRowsPath, spec);
  }

  const bruteforce = await runBruteforceStage(
    spec.bfRowIds,
    seed,
    spec.ny,
    spec.invScale,
    spec.winLen,
    workers,
    logProgress,
  );

  const layerB = await runLayerBStage(s12RowIds, spec.invScale, workers);

  const mcJobs = buildLayerCMcJobs(s12RowIds, fullMode, spec.invScale);
  const layerC = await runLayerCMcStage(mcJobs, seed, spec.invScale, workers, logProgress);

  const gridChecksumHex = combineTopDigests(
    classify.digestHi, classify.digestLo,
    bruteforce.digestHi, bruteforce.digestLo,
    layerB.digestHi, layerB.digestLo,
    layerC.digestHi, layerC.digestLo,
  );

  return {
    fullMode,
    sValidCount,
    s12RowIds,
    classify,
    bruteforce,
    layerB,
    layerC,
    gridChecksumHex,
  };
}

export async function runMiniChecksum(
  seed: number,
  workers: number,
  overrideBlockOrder?: Int32Array,
): Promise<string> {
  const b = await runOnggiBundle(false, seed, workers, false, overrideBlockOrder);
  return b.gridChecksumHex;
}

export async function checkWorkerParity1248(seed: number): Promise<{ match: boolean; hash: string }> {
  const h1 = await runMiniChecksum(seed, 1);
  const h2 = await runMiniChecksum(seed, 2);
  const h4 = await runMiniChecksum(seed, 4);
  const h8 = await runMiniChecksum(seed, 8);
  return { match: h1 === h2 && h1 === h4 && h1 === h8, hash: h1 };
}

// Optional untracked row dump (--dump-rows <path in /tmp>).
function dumpAllRowsCsv(outPath: string, spec: GridSpec): void {
  const fd = fs.openSync(outPath, 'w');
  try {
    fs.writeSync(fd, 'row_id,r,delta,sigma,lambda,gamma1,gamma2,b_star,n_stop,n_cont,n_boundary_fixed,outside\n');
    const lines: string[] = [];
    for (let b = 0; b < spec.blockIds.length; b++) {
      const bid = spec.blockIds[b];
      const ir = Math.floor(bid / 36);
      const id = bid - ir * 36;
      const rBp = rBpAt(ir);
      const dBp = deltaBpAt(id);
      for (let si = 0; si < spec.sIndices.length; si++) {
        const is = spec.sIndices[si];
        const sBp = sigmaBpAt(is);
        for (let li = 0; li < spec.lIndices.length; li++) {
          const il = spec.lIndices[li];
          const lBp = lambdaBpAt(il);
          const rowId = encodeRowId(ir, id, is, il);
          const sol = solveRussianFromRowId(rowId, spec.invScale);
          const cls = onggiRowClassify(sol, spec.ny, spec.invScale);
          lines.push(
            `${rowId},${(rBp / 1e4).toFixed(4)},${(dBp / 1e4).toFixed(4)},${(sBp / 1e4).toFixed(4)},${(lBp / 1e4).toFixed(4)},` +
            `${sol.gamma1.toPrecision(12)},${sol.gamma2.toPrecision(12)},${sol.bStar.toPrecision(12)},` +
            `${cls.nStop},${cls.nCont},${cls.nBoundaryFixed},${cls.boundaryOutsideGrid}\n`,
          );
          if (lines.length >= 4096) {
            fs.writeSync(fd, lines.join(''));
            lines.length = 0;
          }
        }
      }
    }
    if (lines.length > 0) fs.writeSync(fd, lines.join(''));
  } finally {
    fs.closeSync(fd);
  }
}

// Inspection utility (--dump-cells ROW_ID I0 N).
export function dumpRowCellsSlice(rowId: number, i0: number, count: number): void {
  const { ir, id, is, il } = decodeRowId(rowId);
  const sol = solveRussianFromRowId(rowId, 1e-12);
  console.log(
    `# row_id=${rowId} r=${(rBpAt(ir) / 1e4).toFixed(4)} delta=${(deltaBpAt(id) / 1e4).toFixed(4)} ` +
    `sigma=${(sigmaBpAt(is) / 1e4).toFixed(4)} lambda=${(lambdaBpAt(il) / 1e4).toFixed(4)} ` +
    `b*=${sol.bStar.toPrecision(15)} y*=${sol.yStar.toPrecision(15)}`,
  );
  console.log('i,y,psi,h_prime,v_ext_minus_psi,class');
  for (let k = 0; k < count; k++) {
    const idx = i0 + k;
    const y = idx * 1e-12;
    const psi = Math.exp(y);
    const hp = evalHPrimeAtY(sol, y);
    const vmp = psi * (evalVExtOverPsiAtY(sol, y) - 1.0);
    const label = hp >= 0.0 ? 'berhenti' : 'lanjut';
    console.log(`${idx},${y.toFixed(12)},${psi.toPrecision(15)},${hp.toExponential(6)},${vmp.toExponential(6)},${label}`);
  }
}
