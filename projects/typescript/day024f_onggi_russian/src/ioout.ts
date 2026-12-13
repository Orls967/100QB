// Deterministic CSV + gzip (MTIME=0 via node:zlib) + BigInt-safe JSON writer for day024f (Onggi).

import * as crypto from 'node:crypto';
import * as fs from 'node:fs';
import * as os from 'node:os';
import * as path from 'node:path';
import * as zlib from 'node:zlib';
import { EvalBundle, RunAudit } from './eval.js';
import { FullRunBundle } from './grid.js';
import { digestPairToHex } from './treehash.js';

export interface ArchiveSizes {
  russian_atlas_bytes: number;
  russian_rows_sample_bytes: number;
  bruteforce_bytes: number;
  free_boundary_bytes: number;
  mc_policy_bytes: number;
  allPositive: boolean;
  maxBytes: number;
}

export function sha256FileHex(filePath: string): string {
  if (!fs.existsSync(filePath)) return '';
  return crypto.createHash('sha256').update(fs.readFileSync(filePath)).digest('hex');
}

export function readChecksumFromResultsJson(filePath: string): string {
  if (!fs.existsSync(filePath)) return '';
  const txt = fs.readFileSync(filePath, 'utf8');
  const m = txt.match(/"grid_checksum_fnv1a"\s*:\s*"([0-9a-f]{16})"/);
  return m ? m[1] : '';
}

function writeGzipDeterministic(outPath: string, content: string): number {
  const gz = zlib.gzipSync(Buffer.from(content, 'utf8'), { level: 9 });
  // Zero 4-byte MTIME header (bytes 4..7) and set OS byte (byte 9) = 0x03 (Unix) for reproducible bytes.
  gz[4] = 0;
  gz[5] = 0;
  gz[6] = 0;
  gz[7] = 0;
  gz[9] = 3;
  fs.writeFileSync(outPath, gz);
  return gz.length;
}

function fmtNum(x: number, digits = 12): string {
  if (!Number.isFinite(x)) throw new Error(`Non-finite value blocked before CSV serialization: ${x}`);
  const v = Object.is(x, -0) ? 0.0 : x;
  return Number(v.toPrecision(digits)).toString();
}

export function writeAllArchivesGz(outDir: string, bundle: FullRunBundle): ArchiveSizes {
  fs.mkdirSync(outDir, { recursive: true });

  // 1. russian_atlas.csv.gz (views: by_sigma_lambda, by_mu_beta)
  const atlasLines: string[] = [
    'view,axis1_bp,axis2_bp,row_count,outside_count,n_stop,n_cont,mean_b_star,min_b_star,max_b_star',
  ];
  for (const r of bundle.classify.atlasSigmaLambda) {
    atlasLines.push(
      `by_sigma_lambda,${r.sigmaBp},${r.lambdaBp},${r.rowCount},${r.outsideCount},` +
      `${r.nStop.toString(10)},${r.nCont.toString(10)},${fmtNum(r.meanBStar, 10)},${fmtNum(r.minBStar, 10)},${fmtNum(r.maxBStar, 10)}`,
    );
  }
  for (const r of bundle.classify.atlasMuBeta) {
    atlasLines.push(
      `by_mu_beta,${r.muBp},${r.betaBp},${r.rowCount},${r.outsideCount},` +
      `${r.nStop.toString(10)},${r.nCont.toString(10)},${fmtNum(r.meanBStar, 10)},${fmtNum(r.minBStar, 10)},${fmtNum(r.maxBStar, 10)}`,
    );
  }
  const atlasBytes = writeGzipDeterministic(path.join(outDir, 'russian_atlas.csv.gz'), `${atlasLines.join('\n')}\n`);

  // 2. russian_rows_sample.csv.gz (every 6,075th row -> 20,000 rows in full mode)
  const sampleLines: string[] = [
    'row_id,r_bp,delta_bp,sigma_bp,lambda_bp,mu_bp,beta_bp,gamma1,gamma2,b_star,n_stop,n_cont,n_boundary_fixed,outside_grid,fuzzy_pred',
  ];
  for (const s of bundle.classify.samples) {
    sampleLines.push(
      `${s.rowId},${s.rBp},${s.dBp},${s.sBp},${s.lBp},${s.muBp},${s.betaBp},` +
      `${fmtNum(s.gamma1, 12)},${fmtNum(s.gamma2, 12)},${fmtNum(s.bStar, 12)},` +
      `${s.nStop},${s.nCont},${s.nBoundaryFixed},${s.boundaryOutsideGrid},${fmtNum(s.fuzzyPred, 8)}`,
    );
  }
  const sampleBytes = writeGzipDeterministic(
    path.join(outDir, 'russian_rows_sample.csv.gz'),
    `${sampleLines.join('\n')}\n`,
  );

  // 3. bruteforce.csv.gz (2,430 rows in full mode)
  const bfLines: string[] = [
    'row_id,i0,win_len,has_bstar,n_stop_bf,n_cont_bf,n_stop_cls,n_cont_cls,diff_stop,dom_viol,fuzzy_count,fuzzy_misclass,fuzzy_misclass_left,fuzzy_pred,b_star,n_boundary_fixed',
  ];
  for (const r of bundle.bruteforce.rows) {
    bfLines.push(
      `${r.rowId},${r.i0},${r.winLen},${r.windowContainsBStar},` +
      `${r.nStopBf},${r.nContBf},${r.nStopClsWin},${r.nContClsWin},${r.diffStop},` +
      `${r.domViolations},${r.fuzzyCount},${r.fuzzyMisclass},${r.fuzzyMisclassLeft},` +
      `${fmtNum(r.fuzzyPred, 8)},${fmtNum(r.bStar, 12)},${r.nBoundaryFixed}`,
    );
  }
  const bfBytes = writeGzipDeterministic(path.join(outDir, 'bruteforce.csv.gz'), `${bfLines.join('\n')}\n`);

  // 4. free_boundary.csv.gz (12x4 perpetual + 12x9 finite maturity)
  const fbLines: string[] = [
    'kind,row_id,dy,maturity_T,n_grid,b_star,b_num,b_raw,abs_err,grid_cell_err,lcp_residual,gap_to_perpetual',
  ];
  for (const p of bundle.layerB.perpetualRows) {
    fbLines.push(
      `perpetual,${p.rowId},${fmtNum(p.dy, 6)},0,${p.nGrid},` +
      `${fmtNum(p.bStar, 12)},${fmtNum(p.bNum, 12)},${fmtNum(p.bRaw, 12)},` +
      `${fmtNum(p.absErr, 8)},${fmtNum(p.gridCellErr, 8)},${fmtNum(p.lcpResidual, 6)},0`,
    );
  }
  for (const f of bundle.layerB.finiteRows) {
    fbLines.push(
      `finite_T,${f.rowId},0.0025,${fmtNum(f.T, 6)},0,` +
      `${fmtNum(f.bStar, 12)},${fmtNum(f.bT, 12)},${fmtNum(f.bT, 12)},` +
      `${fmtNum(Math.abs(f.gapToPerpetual), 8)},0,0,${fmtNum(f.gapToPerpetual, 10)}`,
    );
  }
  const fbBytes = writeGzipDeterministic(path.join(outDir, 'free_boundary.csv.gz'), `${fbLines.join('\n')}\n`);

  // 5. mc_policy.csv.gz (576 convergence + 24 anchor runs)
  const mcLines: string[] = [
    'kind,job_idx,s12_idx,row_id,size_idx,stream_idx,n_paths,psi0,mc_mean,mc_sd,mc_se,true_value,z_score,trunc_count,trunc_bias_bound,avg_steps,macro_k',
  ];
  for (const r of bundle.layerC.convRuns) {
    mcLines.push(
      `convergence,${r.jobIdx},${r.s12Idx},${r.rowId},${r.sizeIdx},${r.streamIdx},${r.nPaths},` +
      `${fmtNum(r.psi0, 10)},${fmtNum(r.stats.mean, 12)},${fmtNum(r.stats.sd, 10)},${fmtNum(r.stats.se, 10)},` +
      `${fmtNum(r.stats.trueValue, 12)},${fmtNum(r.stats.zScore, 6)},${r.stats.truncCount},` +
      `${fmtNum(r.stats.truncBiasBound, 6)},${fmtNum(r.stats.avgSteps, 6)},${r.stats.macroK}`,
    );
  }
  for (const r of bundle.layerC.anchorRuns) {
    mcLines.push(
      `anchor,${r.jobIdx},${r.s12Idx},${r.rowId},${r.sizeIdx},${r.streamIdx},${r.nPaths},` +
      `${fmtNum(r.psi0, 10)},${fmtNum(r.stats.mean, 12)},${fmtNum(r.stats.sd, 10)},${fmtNum(r.stats.se, 10)},` +
      `${fmtNum(r.stats.trueValue, 12)},${fmtNum(r.stats.zScore, 6)},${r.stats.truncCount},` +
      `${fmtNum(r.stats.truncBiasBound, 6)},${fmtNum(r.stats.avgSteps, 6)},${r.stats.macroK}`,
    );
  }
  const mcBytes = writeGzipDeterministic(path.join(outDir, 'mc_policy.csv.gz'), `${mcLines.join('\n')}\n`);

  const sizes = [atlasBytes, sampleBytes, bfBytes, fbBytes, mcBytes];
  return {
    russian_atlas_bytes: atlasBytes,
    russian_rows_sample_bytes: sampleBytes,
    bruteforce_bytes: bfBytes,
    free_boundary_bytes: fbBytes,
    mc_policy_bytes: mcBytes,
    allPositive: sizes.every((s) => s > 0),
    maxBytes: Math.max(...sizes),
  };
}

export function countProductionLogicLines(projectDir: string): {
  logic_lines_total: number;
  logic_lines_catalog: number;
  logic_lines_non_catalog: number;
} {
  const srcDir = path.join(projectDir, 'src');
  if (!fs.existsSync(srcDir)) {
    return { logic_lines_total: 0, logic_lines_catalog: 0, logic_lines_non_catalog: 0 };
  }
  const files = fs.readdirSync(srcDir).filter((f) => f.endsWith('.ts')).sort();
  let total = 0;
  let catalog = 0;
  let nonCatalog = 0;

  for (const f of files) {
    const raw = fs.readFileSync(path.join(srcDir, f), 'utf8');
    const lines = raw.split(/\r?\n/);
    let inBlock = false;
    let inConstTable = false;
    for (const line of lines) {
      let s = line.trim();
      if (inBlock) {
        const end = s.indexOf('*/');
        if (end < 0) continue;
        s = s.slice(end + 2).trim();
        inBlock = false;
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
        (s.includes('ERFC_') || s.includes('ACKLAM_') || s.includes('LCP_DYS') || s.includes('FINITE_MATURITIES'));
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

// Custom BigInt-safe JSON writer: emits BigInt as exact unquoted integer literal (no scientific notation)
// and rejects NaN/Infinity cleanly (throws if unexpected non-finite leaks into JSON).
export function stringifyBigIntSafeJson(value: unknown, indent = 2): string {
  const fmt = (val: unknown, depth: number): string => {
    if (val === null) return 'null';
    if (typeof val === 'bigint') return val.toString(10);
    if (typeof val === 'boolean') return val ? 'true' : 'false';
    if (typeof val === 'number') {
      if (!Number.isFinite(val)) throw new Error(`Non-finite number blocked from JSON serialization: ${val}`);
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
    project: 'day024f',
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
    cells_classified_str: bundle.classify.cellsClassified.toString(10),
    cells_evaluated_bruteforce: bundle.bruteforce.cellsEvaluated,
    cells_evaluated_bruteforce_str: bundle.bruteforce.cellsEvaluated.toString(10),
    rows_layer_a: bundle.classify.rowsProcessed,
    rows_bruteforce: bundle.bruteforce.rows.length,
    size_multiple_vs_day024e: bundle.fullMode ? 50000 : 0,
    size_multiple_vs_day024d: bundle.fullMode ? 2500000000 : 0,
    s_valid_count: bundle.sValidCount,
    s12_row_ids: bundle.s12RowIds,
    archives: {
      russian_atlas_bytes: arch.russian_atlas_bytes,
      russian_rows_sample_bytes: arch.russian_rows_sample_bytes,
      bruteforce_bytes: arch.bruteforce_bytes,
      free_boundary_bytes: arch.free_boundary_bytes,
      mc_policy_bytes: arch.mc_policy_bytes,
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
      layer_b_lcp_sec: bundle.layerB.elapsedSec,
      layer_c_mc_sec: bundle.layerC.elapsedSec,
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
