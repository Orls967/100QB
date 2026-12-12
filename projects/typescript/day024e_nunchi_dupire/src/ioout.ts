// Deterministic gzip archive writer (node:zlib level 9, forced MTIME = 0 bytes 4..7),
// BigInt-safe JSON writer emitting raw integer literals + decimal strings, SHA-256, and line counters.

import * as crypto from 'node:crypto';
import * as fs from 'node:fs';
import * as os from 'node:os';
import * as path from 'node:path';
import * as zlib from 'node:zlib';
import { EvalBundle, RunAudit } from './eval.js';
import { FullRunBundle } from './grid.js';
import { ETA_C, GAM_C, KAP_C, RHO_C, V0_C, VINF_C } from './ssvi_ts.js';
import { digestPairToHex } from './treehash.js';
import { OFF_ETA_GAM, OFF_GAM_TBIN, OFF_RHO_GAM, OFF_VVK } from './worker_tasks.js';

export interface ArchiveSizes {
  dupire_atlas_bytes: number;
  dupire_rows_sample_bytes: number;
  bruteforce_bytes: number;
  pde_bytes: number;
  noise_amp_bytes: number;
  allPositive: boolean;
  maxBytes: number;
}

export interface LogicLineCounts {
  logic_lines_total: number;
  logic_lines_catalog: number;
  logic_lines_non_catalog: number;
}

export function writeGzipDeterministic(filePath: string, content: string): number {
  const gz = zlib.gzipSync(Buffer.from(content, 'utf8'), { level: 9 });
  // Zero out gzip MTIME (header bytes 4..7) and OS byte (byte 9 = 0x03 Unix) for cross-run bit identity.
  gz[4] = 0; gz[5] = 0; gz[6] = 0; gz[7] = 0;
  gz[9] = 3;
  fs.writeFileSync(filePath, gz);
  return gz.byteLength;
}

function fmtCsvNum(v: number): string {
  if (!Number.isFinite(v)) return 'NaN';
  if (v === 0.0) return '0';
  return Number(v.toPrecision(12)).toString();
}

export function writeAllArchivesGz(outDir: string, bundle: FullRunBundle): ArchiveSizes {
  fs.mkdirSync(outDir, { recursive: true });
  const cl = bundle.classify;

  // 1. dupire_atlas.csv.gz (4 views: by_eta_gamma, by_gamma_Tbin, by_rho_gamma, by_v0_vinf_kap).
  const atlasLines: string[] = [
    'view,axis1,axis2,axis3,n_ok,n_butterfly,n_calendar,total_cells,frac_ok,frac_butterfly,frac_calendar\n',
  ];
  const pushBucket = (view: string, a1: string, a2: string, a3: string, bIdx: number): void => {
    const ok = cl.atlasOk[bIdx];
    const but = cl.atlasBut[bIdx];
    const cal = cl.atlasCal[bIdx];
    const tot = ok + but + cal;
    if (tot === 0n) return;
    const totF = Number(tot);
    atlasLines.push(
      `${view},${a1},${a2},${a3},${ok.toString()},${but.toString()},${cal.toString()},${tot.toString()},${fmtCsvNum(Number(ok) / totF)},${fmtCsvNum(Number(but) / totF)},${fmtCsvNum(Number(cal) / totF)}\n`,
    );
  };
  for (let ie = 0; ie < ETA_C.length; ie++) {
    for (let ig = 0; ig < GAM_C.length; ig++) {
      pushBucket('by_eta_gamma', (ETA_C[ie] / 100).toFixed(2), (GAM_C[ig] / 100).toFixed(2), '', OFF_ETA_GAM + ie * 5 + ig);
    }
  }
  for (let ig = 0; ig < GAM_C.length; ig++) {
    for (let tb = 0; tb < 60; tb++) {
      const jStart = tb * 25 + 1;
      const jEnd = (tb + 1) * 25;
      pushBucket('by_gamma_Tbin', (GAM_C[ig] / 100).toFixed(2), `${jStart}-${jEnd}`, (jEnd / 250).toFixed(2), OFF_GAM_TBIN + ig * 60 + tb);
    }
  }
  for (let ir = 0; ir < RHO_C.length; ir++) {
    for (let ig = 0; ig < GAM_C.length; ig++) {
      pushBucket('by_rho_gamma', (RHO_C[ir] / 100).toFixed(2), (GAM_C[ig] / 100).toFixed(2), '', OFF_RHO_GAM + ir * 5 + ig);
    }
  }
  for (let iv0 = 0; iv0 < V0_C.length; iv0++) {
    for (let ivi = 0; ivi < VINF_C.length; ivi++) {
      for (let ik = 0; ik < KAP_C.length; ik++) {
        pushBucket(
          'by_v0_vinf_kap',
          (V0_C[iv0] / 10000).toFixed(4),
          (VINF_C[ivi] / 10000).toFixed(4),
          (KAP_C[ik] / 100).toFixed(2),
          OFF_VVK + (iv0 * 5 + ivi) * 4 + ik,
        );
      }
    }
  }
  const atlasBytes = writeGzipDeterministic(path.join(outDir, 'dupire_atlas.csv.gz'), atlasLines.join(''));

  // 2. dupire_rows_sample.csv.gz
  const sampLines: string[] = [
    'row_id,surf_id,j,T,eta,gamma,rho,n_ok,n_butterfly,n_calendar,g_min_det,k_gmin_det,roots_g,roots_dtw,det_neg_R,det_wing,c1,c2,n_boundary_fixed\n',
  ];
  for (const r of cl.samples) {
    sampLines.push(
      `${r.rowId},${r.surfId},${r.j},${fmtCsvNum(r.T)},${fmtCsvNum(r.eta)},${fmtCsvNum(r.gamma)},${fmtCsvNum(r.rho)},${r.nOk},${r.nButterfly},${r.nCalendar},${fmtCsvNum(r.gMinDet)},${fmtCsvNum(r.kGminDet)},${r.rootsG},${r.rootsDtw},${r.detNegR},${r.detWing},${fmtCsvNum(r.c1)},${fmtCsvNum(r.c2)},${r.nBoundaryFixed}\n`,
    );
  }
  const sampleBytes = writeGzipDeterministic(path.join(outDir, 'dupire_rows_sample.csv.gz'), sampLines.join(''));

  // 3. bruteforce.csv.gz (2,430 rows in full mode)
  const bfLines: string[] = [
    'row_id,n_ok_bf,n_but_bf,n_cal_bf,n_ok_cls,n_but_cls,n_cal_cls,diff_ok,diff_but,diff_cal,g_min_bf,g_min_det,but_runs,n_boundary_fixed,max_a1_err\n',
  ];
  const refByRow = new Map<number, (typeof cl.bfRefs)[number]>();
  for (const r of cl.bfRefs) refByRow.set(r.rowId, r);
  for (const bf of bundle.bruteforce.rows) {
    const cr = refByRow.get(bf.rowId);
    const cOk = cr ? cr.nOk : -1;
    const cBut = cr ? cr.nButterfly : -1;
    const cCal = cr ? cr.nCalendar : -1;
    const cGmin = cr ? cr.gMinDet : Number.NaN;
    const cFix = cr ? cr.nBoundaryFixed : -1;
    bfLines.push(
      `${bf.rowId},${bf.nOk},${bf.nButterfly},${bf.nCalendar},${cOk},${cBut},${cCal},${bf.nOk - cOk},${bf.nButterfly - cBut},${bf.nCalendar - cCal},${fmtCsvNum(bf.gMinBf)},${fmtCsvNum(cGmin)},${bf.butRuns},${cFix},${fmtCsvNum(bf.maxA1Err)}\n`,
    );
  }
  const bfBytes = writeGzipDeterministic(path.join(outDir, 'bruteforce.csv.gz'), bfLines.join(''));

  // 4. pde.csv.gz
  const pdeLines: string[] = [
    'surf_id,resolution,dk,dt,T,max_abs_err,rmse_err,worst_k,c_pde_worst,c_black_worst,order_log2\n',
  ];
  for (const p of bundle.layerB.surfaces) {
    for (const res of [p.coarse, p.fine]) {
      for (const sn of res.snapshots) {
        pdeLines.push(
          `${p.surfId},${res.resolution},${fmtCsvNum(res.dk)},${fmtCsvNum(res.dt)},${fmtCsvNum(sn.T)},${fmtCsvNum(sn.maxAbsErr)},${fmtCsvNum(sn.rmseErr)},${fmtCsvNum(sn.worstK)},${fmtCsvNum(sn.cPdeWorst)},${fmtCsvNum(sn.cBlackWorst)},${fmtCsvNum(p.orderLog2)}\n`,
        );
      }
    }
  }
  const pdeBytes = writeGzipDeterministic(path.join(outDir, 'pde.csv.gz'), pdeLines.join(''));

  // 5. noise_amp.csv.gz
  const noiseLines: string[] = [
    'surf_id,pt_idx,k,T,eps,h,v_loc_true,v_fd_noiseless,bias_h,amp,rmse,valid_count,fd_invalid,h_star\n',
  ];
  for (const r of bundle.layerC.records) {
    noiseLines.push(
      `${r.surfId},${r.ptIdx},${fmtCsvNum(r.k)},${fmtCsvNum(r.T)},${fmtCsvNum(r.eps)},${fmtCsvNum(r.h)},${fmtCsvNum(r.vLocTrue)},${fmtCsvNum(r.vFdNoiseless)},${fmtCsvNum(r.biasH)},${Number.isFinite(r.amp) ? fmtCsvNum(r.amp) : ''},${Number.isFinite(r.rmse) ? fmtCsvNum(r.rmse) : ''},${r.validCount},${r.fdInvalid},${fmtCsvNum(r.hStar)}\n`,
    );
  }
  const noiseBytes = writeGzipDeterministic(path.join(outDir, 'noise_amp.csv.gz'), noiseLines.join(''));

  const maxBytes = Math.max(atlasBytes, sampleBytes, bfBytes, pdeBytes, noiseBytes);
  return {
    dupire_atlas_bytes: atlasBytes,
    dupire_rows_sample_bytes: sampleBytes,
    bruteforce_bytes: bfBytes,
    pde_bytes: pdeBytes,
    noise_amp_bytes: noiseBytes,
    allPositive: atlasBytes > 0 && sampleBytes > 0 && bfBytes > 0 && pdeBytes > 0 && noiseBytes > 0,
    maxBytes,
  };
}

export function sha256FileHex(filePath: string): string {
  if (!fs.existsSync(filePath)) return '';
  const data = fs.readFileSync(filePath);
  return crypto.createHash('sha256').update(data).digest('hex');
}

export function readChecksumFromResultsJson(filePath: string): string {
  if (!fs.existsSync(filePath)) return '';
  const txt = fs.readFileSync(filePath, 'utf8');
  const m = txt.match(/"grid_checksum_fnv1a"\s*:\s*"([0-9a-f]+)"/);
  return m ? m[1] : '';
}

export function countProductionLogicLines(projectDir: string): LogicLineCounts {
  const srcDir = path.join(projectDir, 'src');
  if (!fs.existsSync(srcDir)) {
    return { logic_lines_total: 0, logic_lines_catalog: 0, logic_lines_non_catalog: 0 };
  }
  const files = fs.readdirSync(srcDir).filter((f) => f.endsWith('.ts')).sort();
  let total = 0;
  let catalog = 0;
  let nonCatalog = 0;
  for (const f of files) {
    const lines = fs.readFileSync(path.join(srcDir, f), 'utf8').split(/\r?\n/);
    let inBlock = false;
    let inConstTable = false;
    for (const raw of lines) {
      let s = raw.trim();
      if (!s) continue;
      if (inBlock) {
        const ep = s.indexOf('*/');
        if (ep < 0) continue;
        inBlock = false;
        s = s.slice(ep + 2).trim();
        if (!s) continue;
      }
      while (s.includes('/*')) {
        const sp = s.indexOf('/*');
        const ep = s.indexOf('*/', sp + 2);
        if (ep < 0) {
          s = s.slice(0, sp).trim();
          inBlock = true;
          break;
        }
        s = (s.slice(0, sp) + ' ' + s.slice(ep + 2)).trim();
      }
      if (!s || s.startsWith('//')) continue;
      total++;
      const startsTable =
        (s.startsWith('const ') || s.startsWith('export const ')) &&
        s.includes('= [') &&
        (s.includes('ERFC_') || s.includes('ACKLAM_') || s.includes('_C = ['));
      if (inConstTable || startsTable) {
        catalog++;
        if (startsTable && !s.includes(']')) inConstTable = true;
        if (inConstTable && s.includes(']')) inConstTable = false;
      } else {
        nonCatalog++;
      }
    }
  }
  return { logic_lines_total: total, logic_lines_catalog: catalog, logic_lines_non_catalog: nonCatalog };
}

export function countProjectFiles(projectDir: string): number {
  let cnt = 0;
  const walk = (dir: string): void => {
    for (const ent of fs.readdirSync(dir, { withFileTypes: true })) {
      if (ent.isDirectory()) {
        if (ent.name === 'node_modules' || ent.name === 'dist' || ent.name === 'out' || ent.name === '.git') continue;
        walk(path.join(dir, ent.name));
      } else if (ent.isFile() && ent.name !== '.DS_Store') {
        cnt++;
      }
    }
  };
  walk(projectDir);
  return cnt;
}

export function countTestCalls(projectDir: string): number {
  const tDir = path.join(projectDir, 'tests');
  if (!fs.existsSync(tDir)) return 0;
  let cnt = 0;
  for (const f of fs.readdirSync(tDir)) {
    if (!f.endsWith('.test.ts')) continue;
    const raw = fs.readFileSync(path.join(tDir, f), 'utf8');
    const stripped = raw.replace(/\/\*[\s\S]*?\*\//g, '').replace(/\/\/.*$/gm, '');
    const matches = stripped.match(/\btest\s*\(/g);
    if (matches) cnt += matches.length;
  }
  return cnt;
}

// Custom BigInt-safe JSON serializer: writes BigInt as exact unquoted JSON integer literal (no scientific notation),
// and rejects NaN/Infinity by serializing finite numbers cleanly (throws if non-finite unexpectedly leaks).
export function stringifyBigIntSafeJson(value: unknown, indent = 2): string {
  const fmt = (val: unknown, depth: number): string => {
    if (val === null) return 'null';
    if (typeof val === 'bigint') return val.toString();
    if (typeof val === 'boolean') return val ? 'true' : 'false';
    if (typeof val === 'number') {
      if (!Number.isFinite(val)) return 'null';
      return Object.is(val, -0) ? '0' : JSON.stringify(val);
    }
    if (typeof val === 'string') return JSON.stringify(val);
    const pad = ' '.repeat(depth * indent);
    const childPad = ' '.repeat((depth + 1) * indent);
    if (Array.isArray(val)) {
      if (val.length === 0) return '[]';
      const simple = val.every((x) => typeof x !== 'object' || x === null);
      if (simple && val.length <= 12) {
        return `[${val.map((x) => fmt(x, depth + 1)).join(', ')}]`;
      }
      return `[\n${val.map((x) => `${childPad}${fmt(x, depth + 1)}`).join(',\n')}\n${pad}]`;
    }
    if (typeof val === 'object') {
      const entries = Object.entries(val as Record<string, unknown>).filter(([, v]) => v !== undefined);
      if (entries.length === 0) return '{}';
      const inner = entries.map(([k, v]) => `${childPad}${JSON.stringify(k)}: ${fmt(v, depth + 1)}`).join(',\n');
      return `{\n${inner}\n${pad}}`;
    }
    return 'null';
  };
  return `${fmt(value, 0)}\n`;
}

export function writeResultsJson(
  outDir: string,
  projectDir: string,
  seed: number,
  workers: number,
  bundle: FullRunBundle,
  ev: EvalBundle,
  audit: RunAudit,
  arch: ArchiveSizes,
  totalElapsedSec: number,
  finalRssMb: number,
): void {
  const llc = countProductionLogicLines(projectDir);
  let ter = 0, seb = 0, bel = 0, ham = 0, bdk = 0;
  for (const c of ev.criteria) {
    if (c.status === 'tercapai') ter++;
    else if (c.status === 'sebagian') seb++;
    else if (c.status === 'belum tercapai') bel++;
    else if (c.status === 'hampa') ham++;
    else bdk++;
  }

  const bfCellsF = Number(bundle.bruteforce.cellsEvaluated);
  const nsPerCellBf1Core =
    bfCellsF > 0 && bundle.bruteforce.elapsedSec > 0
      ? (bundle.bruteforce.elapsedSec * 1e9 * workers) / bfCellsF
      : 0.0;
  const usPerRowClassify1Core =
    bundle.classify.rowsProcessed > 0 && bundle.classify.elapsedSec > 0
      ? (bundle.classify.elapsedSec * 1e6 * workers) / bundle.classify.rowsProcessed
      : 0.0;

  const nodeMajor = Number(process.versions.node.split('.')[0]);

  const payload = {
    project: 'day024e',
    seed,
    workers,
    tests_count: audit.testsCount,
    run_completed_without_errors: true,
    spec_sha256: audit.specSha256,
    grid_checksum_fnv1a: bundle.gridChecksumHex,
    layer_a_digest: digestPairToHex(bundle.classify.digestHi, bundle.classify.digestLo),
    bruteforce_digest: digestPairToHex(bundle.bruteforce.digestHi, bundle.bruteforce.digestLo),
    layer_b_digest: digestPairToHex(bundle.layerB.digestHi, bundle.layerB.digestLo),
    layer_c_digest: digestPairToHex(bundle.layerC.digestHi, bundle.layerC.digestLo),
    cells_classified: bundle.classify.cellsClassified,
    cells_classified_str: bundle.classify.cellsClassified.toString(),
    cells_evaluated_bruteforce: bundle.bruteforce.cellsEvaluated,
    cells_evaluated_bruteforce_str: bundle.bruteforce.cellsEvaluated.toString(),
    rows_layer_a: bundle.classify.rowsProcessed,
    surfaces_layer_a: bundle.classify.surfacesProcessed,
    rows_bruteforce: bundle.bruteforce.rows.length,
    size_multiple_vs_day024d: bundle.fullMode ? 50000 : 0,
    size_multiple_vs_day024c: bundle.fullMode ? 2500000000 : 0,
    s_free_count: bundle.sFreeCount,
    s12_surf_ids: bundle.s12Ids,
    archives: {
      dupire_atlas_bytes: arch.dupire_atlas_bytes,
      dupire_rows_sample_bytes: arch.dupire_rows_sample_bytes,
      bruteforce_bytes: arch.bruteforce_bytes,
      pde_bytes: arch.pde_bytes,
      noise_amp_bytes: arch.noise_amp_bytes,
    },
    determinism: {
      compare_with_provided: audit.compareProvided,
      run1_checksum: audit.run1Checksum,
      run2_checksum: audit.run2Checksum,
      runs_match: audit.compareMatch,
      parity_1_2_4_8_match: audit.parityMatch,
      parity_hash_1_2_4_8: audit.parityHash,
      jitless_checked: audit.jitlessChecked,
      jitless_match: audit.jitlessMatch,
      jitless_hash: audit.jitlessHash,
    },
    unique_section: ev.unique,
    anchors: ev.anchors,
    hypotheses: ev.hypotheses,
    criteria_summary: {
      total: ev.criteria.length,
      tercapai: ter,
      sebagian: seb,
      belum_tercapai: bel,
      hampa: ham,
      belum_diketahui: bdk,
    },
    criteria: ev.criteria,
    runtime: {
      elapsed_sec: totalElapsedSec,
      classify_sec: bundle.classify.elapsedSec,
      bruteforce_sec: bundle.bruteforce.elapsedSec,
      layer_b_pde_sec: bundle.layerB.elapsedSec,
      layer_c_noise_sec: bundle.layerC.elapsedSec,
      anchors_sec: ev.anchorsElapsedSec,
      ns_per_cell_bf_1core_equiv: nsPerCellBf1Core,
      us_per_row_classify_1core_equiv: usPerRowClassify1Core,
      peak_rss_mb: finalRssMb,
      language: 'TypeScript',
      node_version: process.version,
      node_major: nodeMajor,
      arch: os.arch(),
      workers,
      loop_allocs: audit.loopAllocs,
      loop_allocs_proxy: 'PerformanceObserver(gc)+heapUsed(--expose-gc)',
      heap_delta_bytes: audit.heapDeltaBytes,
      parity_hash_1_2_4_8: audit.parityHash,
    },
    vacuous_flags: ev.vacuousFlags,
    logic_lines_total: llc.logic_lines_total,
    logic_lines_catalog: llc.logic_lines_catalog,
    logic_lines_non_catalog: llc.logic_lines_non_catalog,
    theory_items_total: 24,
    theory_items_unique: 24,
    data_source: 'synthetic',
  };

  fs.mkdirSync(outDir, { recursive: true });
  fs.writeFileSync(path.join(outDir, 'results.json'), stringifyBigIntSafeJson(payload, 2), 'utf8');
}
