// Worker task builders & executors for parallel stages: classes, Layer A blocks, brute force, Layer C MC, A9, A10.
import { solveSingleClass, ClassRecord, decodeRowId, kappaAt, cHatAt, thetaAt, sAt, FULL_NC, FULL_NS, FULL_NT } from './threshold.js';
import { processSingleClassBlocks, computeSingleBlockDigest, ClassChunkSummary } from './classify.js';
import { xunhuanRowBruteforce, BruteforceRowResult } from './bruteforce.js';
import {
  MC_ANCHOR_PATHS_FULL,
  MC_ANCHOR_PATHS_SMALL,
  MC_CONV_SIZES_FULL,
  MC_CONV_SIZES_SMALL,
  MC_CONV_STREAMS,
  deriveMcAnchorSeed,
  deriveMcConvSeed,
  simulateOUPolicyMC,
  McRunStats,
} from './mc_policy.js';
import { solvePhysicalBStarDirect } from './ou_fundamental.js';
import { solveThresholdLCP, ThresholdLcpResult, LCP_DZS } from './lcp.js';

export interface McJobDescriptor {
  kind: 'convergence' | 'anchor';
  jobIdx: number;
  s12Idx: number;
  classId: number;
  sizeIdx: number; // 0..2 for convergence, -1 for anchor
  streamIdx: number; // 0..15 for convergence, 0..1 for anchor start index
  nPaths: number;
  z0: number;
}

export interface McJobResult {
  job: McJobDescriptor;
  stats: McRunStats;
}

export function buildLayerCMcJobs(s12Classes: ClassRecord[], fullMode: boolean): McJobDescriptor[] {
  const jobs: McJobDescriptor[] = [];
  const sizes = fullMode ? MC_CONV_SIZES_FULL : MC_CONV_SIZES_SMALL;
  const anchorPaths = fullMode ? MC_ANCHOR_PATHS_FULL : MC_ANCHOR_PATHS_SMALL;
  let jobIdx = 0;

  for (let s12Idx = 0; s12Idx < s12Classes.length; s12Idx++) {
    const cls = s12Classes[s12Idx];
    const z0Conv = 0.5 * (cls.cHat + cls.zStar);
    for (let sizeIdx = 0; sizeIdx < sizes.length; sizeIdx++) {
      for (let streamIdx = 0; streamIdx < MC_CONV_STREAMS; streamIdx++) {
        jobs.push({
          kind: 'convergence',
          jobIdx: jobIdx++,
          s12Idx,
          classId: cls.classId,
          sizeIdx,
          streamIdx,
          nPaths: sizes[sizeIdx],
          z0: z0Conv,
        });
      }
    }
  }

  for (let s12Idx = 0; s12Idx < s12Classes.length; s12Idx++) {
    const cls = s12Classes[s12Idx];
    const starts = [cls.cHat - 1.0, 0.5 * (cls.cHat + cls.zStar)];
    for (let st = 0; st < 2; st++) {
      jobs.push({
        kind: 'anchor',
        jobIdx: jobIdx++,
        s12Idx,
        classId: cls.classId,
        sizeIdx: -1,
        streamIdx: st,
        nPaths: anchorPaths,
        z0: starts[st],
      });
    }
  }
  return jobs;
}

export function executeMcJob(job: McJobDescriptor, cls: ClassRecord, seed: number): McJobResult {
  const [sh, sl] =
    job.kind === 'convergence'
      ? deriveMcConvSeed(seed, job.s12Idx, job.sizeIdx, job.streamIdx)
      : deriveMcAnchorSeed(seed, job.s12Idx, job.streamIdx);
  const stats = simulateOUPolicyMC(cls, job.z0, job.nPaths, sh, sl);
  return { job, stats };
}

export function solveKappaStrip(
  ik: number,
  cIndices: Int32Array,
  fullMode: boolean
): ClassRecord[] {
  const out: ClassRecord[] = new Array(cIndices.length);
  let warmZ: number | undefined = undefined;
  for (let j = 0; j < cIndices.length; j++) {
    const ic = cIndices[j];
    const cid = ik * FULL_NC + ic;
    const checkA3 = !fullMode || cid % 10 === 0;
    const rec = solveSingleClass(ik, ic, warmZ, checkA3, true);
    warmZ = rec.zStar;
    out[j] = rec;
  }
  return out;
}

export function executeA10RowCheck(rowId: number, zStarTable: Float64Array): number {
  const { ik, ic, it, is } = decodeRowId(rowId);
  const kappa = kappaAt(ik);
  const cHat = cHatAt(ic);
  const theta = thetaAt(it);
  const s = sAt(is);
  const mu = 1.0;
  const sigma2 = 2.0 / (s * s);
  const r = kappa;
  const c = theta + cHat / s;
  const bDirect = solvePhysicalBStarDirect(mu, sigma2, r, theta, c);
  const bMapped = theta + zStarTable[ik * FULL_NC + ic] / s;
  return Math.abs(bDirect - bMapped) / Math.max(1.0, Math.abs(bMapped));
}

export interface LcpJobResult {
  s12Idx: number;
  dzIdx: number;
  res: ThresholdLcpResult;
}

export function executeLcpJob(s12Idx: number, dzIdx: number, cls: ClassRecord): LcpJobResult {
  return { s12Idx, dzIdx, res: solveThresholdLCP(cls, LCP_DZS[dzIdx]) };
}

export {
  processSingleClassBlocks,
  computeSingleBlockDigest,
  xunhuanRowBruteforce,
  FULL_NC,
  FULL_NS,
  FULL_NT,
  type ClassChunkSummary,
  type BruteforceRowResult,
};
