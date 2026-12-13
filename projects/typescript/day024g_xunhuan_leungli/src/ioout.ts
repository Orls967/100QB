// Deterministic gzip archive writer (MTIME=00000000), BigInt-safe raw-integer JSON serializer, and source auditors.
import { createHash } from 'node:crypto';
import { mkdirSync, readdirSync, readFileSync, statSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { gzipSync } from 'node:zlib';
import { FullRunBundle } from './grid.js';
import { EvalBundle, RunAudit } from './eval.js';
import { cHatAt, kappaAt, sAt } from './threshold.js';

export interface ArchiveSizes {
  ou_classes_bytes: number;
  ou_atlas_bytes: number;
  ou_rows_sample_bytes: number;
  bruteforce_bytes: number;
  threshold_numeric_bytes: number;
  mc_policy_bytes: number;
  max_bytes: number;
  all_present: boolean;
}

export function sha256FileHex(filePath: string): string {
  const buf = readFileSync(filePath);
  return createHash('sha256').update(buf).digest('hex');
}

export function readChecksumFromResultsJson(filePath: string): string {
  const txt = readFileSync(filePath, 'utf8');
  const m = txt.match(/"grid_checksum_fnv1a"\s*:\s*"([0-9a-f]+)"/);
  return m ? m[1] : '';
}

function writeGzipZeroMtime(filePath: string, content: string): number {
  const raw = Buffer.from(content, 'utf8');
  const gz = gzipSync(raw, { level: 9 });
  // Zero 4-byte MTIME header (bytes 4..7) & OS byte (byte 9 = 0x03 Unix) for cross-run bit determinism
  gz[4] = 0;
  gz[5] = 0;
  gz[6] = 0;
  gz[7] = 0;
  gz[9] = 3;
  writeFileSync(filePath, gz);
  return gz.length;
}

function assertFiniteCsv(val: number, label: string): string {
  if (!Number.isFinite(val)) throw new Error(`Non-finite CSV value for ${label}: ${val}`);
  return String(val);
}

export function writeAllArchivesGz(outDir: string, bundle: FullRunBundle): ArchiveSizes {
  mkdirSync(outDir, { recursive: true });

  // 1. ou_classes.csv.gz (22,500 rows)
  const clsLines: string[] = [
    'class_id,ik,ic,kappa,c_hat,z_star,f_star_sc,f1_star_sc,f2_star_sc,shift_star,ode_resid_max,a2_err,a3_rel_err,golden_diff,h6_viol,vpp_ratio',
  ];
  for (const c of bundle.classStage.classes) {
    clsLines.push(
      `${c.classId},${c.ik},${c.ic},${c.kappa},${c.cHat},${assertFiniteCsv(c.zStar, 'zStar')},${c.fStarScaled.toPrecision(12)},${c.f1StarScaled.toPrecision(12)},${c.f2StarScaled.toPrecision(12)},${c.shiftStar.toPrecision(10)},${c.odeResidMax.toExponential(4)},${c.a2Err.toExponential(4)},${c.a3RelErr >= 0 ? c.a3RelErr.toExponential(4) : '-1'},${c.goldenDiff.toExponential(4)},${c.h6Viol},${c.vppRatio.toPrecision(10)}`
    );
  }
  const ou_classes_bytes = writeGzipZeroMtime(join(outDir, 'ou_classes.csv.gz'), clsLines.join('\n') + '\n');

  // 2. ou_atlas.csv.gz (by_kappa_chat 22,500 + by_kappa_s 135,000 = 157,500 rows)
  const atlLines: string[] = ['view,axis1_idx,axis2_idx,axis1_val,axis2_val,row_count,outside_count,n_sell,n_hold'];
  for (const a of bundle.classifyStage.atlasKappaChat) {
    atlLines.push(
      `by_kappa_chat,${a.ik},${a.ic},${kappaAt(a.ik)},${cHatAt(a.ic)},${a.rowCount},${a.outsideCount},${a.nSell.toString()},${a.nHold.toString()}`
    );
  }
  for (const a of bundle.classifyStage.atlasKappaS) {
    atlLines.push(
      `by_kappa_s,${a.ik},${a.is},${kappaAt(a.ik)},${sAt(a.is)},${a.rowCount},${a.outsideCount},${a.nSell.toString()},${a.nHold.toString()}`
    );
  }
  const ou_atlas_bytes = writeGzipZeroMtime(join(outDir, 'ou_atlas.csv.gz'), atlLines.join('\n') + '\n');

  // 3. ou_rows_sample.csv.gz (20,000 rows)
  const smpLines: string[] = [
    'row_id,ik,ic,it,is,kappa,c_hat,theta,s,z_star,b_star,n_sell,n_hold,n_boundary_fixed,outside_grid',
  ];
  for (const r of bundle.classifyStage.sampleRows) {
    smpLines.push(
      `${r.rowId},${r.ik},${r.ic},${r.it},${r.is},${r.kappa},${r.cHat},${r.theta.toPrecision(10)},${r.s},${r.zStar.toPrecision(12)},${assertFiniteCsv(r.bStar, 'bStar')},${r.nSell},${r.nHold},${r.nBoundaryFixed},${r.outsideGrid}`
    );
  }
  const ou_rows_sample_bytes = writeGzipZeroMtime(join(outDir, 'ou_rows_sample.csv.gz'), smpLines.join('\n') + '\n');

  // 4. bruteforce.csv.gz (2,430 rows)
  const bfLines: string[] = [
    'row_id,class_id,i0,win_len,has_bstar,n_sell_bf,n_hold_bf,n_sell_cls,n_hold_cls,diff_sell,diff_cells,max_diff_dx,h1_pass,dom_viol,fuzzy_count,fuzzy_misclass,fuzzy_misclass_left,fuzzy_pred,b_star,n_boundary_fixed',
  ];
  for (const r of bundle.bruteforceStage.rows) {
    bfLines.push(
      `${r.rowId},${r.classId},${r.i0},${r.winLen},${r.hasBStar},${r.nSellBf},${r.nHoldBf},${r.nSellCls},${r.nHoldCls},${r.diffSell},${r.diffCells},${r.maxDiffDistDx.toPrecision(6)},${r.h1Pass},${r.domViol},${r.fuzzyCount},${r.fuzzyMisclass},${r.fuzzyMisclassLeft},${r.fuzzyPred.toPrecision(10)},${r.bStar.toPrecision(12)},${r.nBoundaryFixed}`
    );
  }
  const bruteforce_bytes = writeGzipZeroMtime(join(outDir, 'bruteforce.csv.gz'), bfLines.join('\n') + '\n');

  // 5. threshold_numeric.csv.gz (12 x 4 = 48 rows)
  const lbLines: string[] = [
    'class_id,dz,n_grid,z_min,z_max,z_star,z_num,z_raw,abs_err,grid_cell_err,lcp_residual,left_bc_value,v_at_origin',
  ];
  for (const r of bundle.layerB.rows) {
    lbLines.push(
      `${r.classId},${r.dz},${r.nGrid},${r.zMin.toPrecision(8)},${r.zMax.toPrecision(8)},${r.zStar.toPrecision(12)},${r.zNum.toPrecision(12)},${r.zRaw.toPrecision(12)},${r.absErr.toExponential(6)},${r.gridCellErr.toPrecision(8)},${r.lcpResidual.toExponential(4)},${r.leftBcValue.toExponential(6)},${r.vAtOrigin.toPrecision(12)}`
    );
  }
  const threshold_numeric_bytes = writeGzipZeroMtime(join(outDir, 'threshold_numeric.csv.gz'), lbLines.join('\n') + '\n');

  // 6. mc_policy.csv.gz (576 + 24 = 600 rows)
  const mcLines: string[] = [
    'kind,job_idx,s12_idx,class_id,size_idx,stream_idx,n_paths,z0,mc_mean,mc_sd,mc_se,true_value,z_score,trunc_count,trunc_bias_bound,bridge_hit_frac,discrete_mon_bias,avg_steps',
  ];
  for (const item of bundle.mcStage.results) {
    const j = item.job;
    const st = item.stats;
    mcLines.push(
      `${j.kind},${j.jobIdx},${j.s12Idx},${j.classId},${j.sizeIdx},${j.streamIdx},${j.nPaths},${j.z0.toPrecision(10)},${st.mcMean.toPrecision(12)},${st.mcSd.toPrecision(10)},${st.mcSe.toExponential(6)},${st.trueValue.toPrecision(12)},${st.zScore.toPrecision(8)},${st.truncCount},${st.truncBiasBound.toExponential(4)},${st.bridgeHitFrac.toPrecision(6)},${st.discreteMonitoringBias.toExponential(4)},${st.avgSteps.toFixed(2)}`
    );
  }
  const mc_policy_bytes = writeGzipZeroMtime(join(outDir, 'mc_policy.csv.gz'), mcLines.join('\n') + '\n');

  const allSizes = [
    ou_classes_bytes,
    ou_atlas_bytes,
    ou_rows_sample_bytes,
    bruteforce_bytes,
    threshold_numeric_bytes,
    mc_policy_bytes,
  ];
  return {
    ou_classes_bytes,
    ou_atlas_bytes,
    ou_rows_sample_bytes,
    bruteforce_bytes,
    threshold_numeric_bytes,
    mc_policy_bytes,
    max_bytes: Math.max(...allSizes),
    all_present: allSizes.every((s) => s > 0),
  };
}

export function countProductionLogicLines(projectDir: string): {
  total: number;
  catalog: number;
  nonCatalog: number;
} {
  const srcDir = join(projectDir, 'src');
  let total = 0;
  let catalog = 0;
  for (const entry of readdirSync(srcDir).sort()) {
    if (!entry.endsWith('.ts')) continue;
    const text = readFileSync(join(srcDir, entry), 'utf8');
    let inBlock = false;
    let inCatalog = false;
    for (const rawLine of text.split('\n')) {
      const line = rawLine.trim();
      if (!line) continue;
      if (inBlock) {
        if (line.includes('*/')) inBlock = false;
        continue;
      }
      if (line.startsWith('/*')) {
        if (!line.includes('*/')) inBlock = true;
        continue;
      }
      if (line.startsWith('//')) continue;
      total++;
      if (entry === 'quadrature.ts' && (line.startsWith('const XG') || line.startsWith('const WG') || line.startsWith('const XK') || line.startsWith('const WK'))) {
        catalog++;
      } else if (entry === 'special.ts' && line.startsWith('const LANCZOS_COEFFS')) {
        inCatalog = true;
        catalog++;
      } else if (inCatalog) {
        catalog++;
        if (line.includes('];')) inCatalog = false;
      }
    }
  }
  return { total, catalog, nonCatalog: total - catalog };
}

export function countProjectFiles(projectDir: string): number {
  const excluded = new Set(['node_modules', 'dist', 'out', '.git']);
  let count = 0;
  const walk = (dir: string): void => {
    for (const ent of readdirSync(dir)) {
      if (excluded.has(ent)) continue;
      const full = join(dir, ent);
      const st = statSync(full);
      if (st.isDirectory()) walk(full);
      else if (!ent.endsWith('.csv') && !ent.endsWith('.gz') && !ent.endsWith('.cpuprofile')) count++;
    }
  };
  walk(projectDir);
  return count;
}

export function countTestCalls(projectDir: string): number {
  const testDir = join(projectDir, 'tests');
  let count = 0;
  for (const ent of readdirSync(testDir)) {
    if (!ent.endsWith('.test.ts')) continue;
    const txt = readFileSync(join(testDir, ent), 'utf8');
    const matches = txt.match(/\btest\s*\(/g);
    if (matches) count += matches.length;
  }
  return count;
}

// Custom JSON serializer writing BigInt values as exact raw JSON integers (QNT-17, TS-06).
export function stringifyBigIntSafeJson(value: unknown, indent = 2, depth = 0): string {
  if (typeof value === 'bigint') return value.toString();
  if (value === null) return 'null';
  if (typeof value === 'boolean') return value ? 'true' : 'false';
  if (typeof value === 'number') {
    if (!Number.isFinite(value)) throw new Error(`Non-finite JSON number: ${value}`);
    return String(value);
  }
  if (typeof value === 'string') return JSON.stringify(value);
  const pad = ' '.repeat(indent * depth);
  const padIn = ' '.repeat(indent * (depth + 1));
  if (Array.isArray(value)) {
    if (value.length === 0) return '[]';
    const allPrim = value.every((v) => typeof v === 'number' || typeof v === 'string' || typeof v === 'boolean' || typeof v === 'bigint');
    if (allPrim && value.length <= 24) {
      return '[' + value.map((v) => stringifyBigIntSafeJson(v, indent, depth + 1)).join(', ') + ']';
    }
    return '[\n' + value.map((v) => padIn + stringifyBigIntSafeJson(v, indent, depth + 1)).join(',\n') + '\n' + pad + ']';
  }
  if (typeof value === 'object') {
    const keys = Object.keys(value as Record<string, unknown>);
    if (keys.length === 0) return '{}';
    const parts = keys.map(
      (k) => `${padIn}${JSON.stringify(k)}: ${stringifyBigIntSafeJson((value as Record<string, unknown>)[k], indent, depth + 1)}`
    );
    return '{\n' + parts.join(',\n') + '\n' + pad + '}';
  }
  throw new Error(`Unsupported JSON type: ${typeof value}`);
}

export function writeResultsJson(
  outDir: string,
  bundle: FullRunBundle,
  ev: EvalBundle,
  audit: RunAudit,
  archSizes: ArchiveSizes,
  logicLines: { total: number; catalog: number; nonCatalog: number },
  seed: number,
  workers: number
): void {
  const totalCells = bundle.classifyStage.cellsClassified;
  const sellCells = bundle.classifyStage.totalSellCells;
  const holdCells = bundle.classifyStage.totalHoldCells;
  // Exact 12-digit fractional share using BigInt scaling
  const fracSell = Number((sellCells * 1_000_000_000_000n) / totalCells) / 1e12;
  const fracHold = Number((holdCells * 1_000_000_000_000n) / totalCells) / 1e12;

  const nodeParts = process.versions.node.split('.');
  const nodeMajor = parseInt(nodeParts[0], 10);
  const nodeMinor = parseInt(nodeParts[1] ?? '0', 10);

  const nsPerRowClassify1Core =
    (bundle.classifyStage.elapsedSec * 1e9 * workers) / Math.max(1, bundle.classifyStage.rowsProcessed);
  const nsPerCellBf1Core =
    (bundle.bruteforceStage.elapsedSec * 1e9 * workers) / Math.max(1, Number(bundle.bruteforceStage.cellsEvaluated));

  const payload = {
    project: 'day024g',
    seed,
    workers,
    tests_count: audit.testsCount,
    run_completed_without_errors: true,
    spec_sha256: audit.specSha256,
    grid_checksum_fnv1a: bundle.gridChecksumHex,
    layer_a_digest: bundle.classifyStage.layerADigestHex,
    class_digest: bundle.classStage.classDigestHex,
    bruteforce_digest: bundle.bruteforceStage.bruteforceDigestHex,
    layer_b_digest: bundle.layerBDigestHex,
    layer_c_digest: bundle.mcStage.layerCDigestHex,
    cells_classified: totalCells,
    cells_classified_str: totalCells.toString(),
    cells_evaluated_bruteforce: bundle.bruteforceStage.cellsEvaluated,
    cells_evaluated_bruteforce_str: bundle.bruteforceStage.cellsEvaluated.toString(),
    rows_layer_a: bundle.classifyStage.rowsProcessed,
    classes_layer_a: bundle.classStage.classes.length,
    rows_share_class_solution: bundle.classStage.classes.length < bundle.classifyStage.rowsProcessed,
    rows_bruteforce: bundle.bruteforceStage.rows.length,
    size_multiple_vs_day024f: 50000,
    s_valid_count: bundle.sValidCount,
    s12_class_ids: bundle.s12ClassIds,
    archives: {
      ou_classes_bytes: archSizes.ou_classes_bytes,
      ou_atlas_bytes: archSizes.ou_atlas_bytes,
      ou_rows_sample_bytes: archSizes.ou_rows_sample_bytes,
      bruteforce_bytes: archSizes.bruteforce_bytes,
      threshold_numeric_bytes: archSizes.threshold_numeric_bytes,
      mc_policy_bytes: archSizes.mc_policy_bytes,
    },
    determinism: {
      compare_with_provided: audit.compareWithProvided,
      run1_checksum: audit.run1Checksum,
      run2_checksum: bundle.gridChecksumHex,
      runs_match: audit.runsMatch,
      parity_1_2_4_8_match: audit.parity1248Match,
      parity_hash_1_2_4_8: audit.parityHash1248,
      jitless_checked: audit.jitlessChecked,
      jitless_match: audit.jitlessMatch,
      jitless_hash: audit.jitlessHash,
    },
    unique_section: {
      cells_classified: totalCells,
      cells_classified_str: totalCells.toString(),
      cells_evaluated_bruteforce: bundle.bruteforceStage.cellsEvaluated,
      cells_evaluated_bruteforce_str: bundle.bruteforceStage.cellsEvaluated.toString(),
      rows_layer_a: bundle.classifyStage.rowsProcessed,
      classes_layer_a: bundle.classStage.classes.length,
      rows_share_class_solution: bundle.classStage.classes.length < bundle.classifyStage.rowsProcessed,
      total_sell_cells: sellCells,
      total_sell_cells_str: sellCells.toString(),
      total_hold_cells: holdCells,
      total_hold_cells_str: holdCells.toString(),
      frac_sell_cells: fracSell,
      frac_hold_cells: fracHold,
      boundary_outside_grid_rows: bundle.classifyStage.outsideRows,
      n_boundary_fixed_total: bundle.classifyStage.boundaryFixedTotal,
      h1_failed_windows: bundle.bruteforceStage.h1FailedWindows,
      h1_total_diff_cells: bundle.bruteforceStage.totalDiffCells,
      h2_dom_violations: bundle.bruteforceStage.h2DomViolations,
      h6_opt_violations: bundle.classStage.h6Violations,
      h7_windows_with_bstar: bundle.bruteforceStage.h7WindowsWithBStar,
      h7_misclass_pass_windows: bundle.bruteforceStage.h7MisclassPassWindows,
      h7_fuzzy_count_pass_windows: bundle.bruteforceStage.h7FuzzyCountPassWindows,
      h7_fuzzy_count_pass_prop:
        bundle.bruteforceStage.h7WindowsWithBStar > 0
          ? bundle.bruteforceStage.h7FuzzyCountPassWindows / bundle.bruteforceStage.h7WindowsWithBStar
          : 0,
      total_fuzzy_count: bundle.bruteforceStage.totalFuzzyCount,
      total_fuzzy_count_str: bundle.bruteforceStage.totalFuzzyCount.toString(),
      total_fuzzy_misclass: bundle.bruteforceStage.totalFuzzyMisclass,
      total_fuzzy_misclass_str: bundle.bruteforceStage.totalFuzzyMisclass.toString(),
      total_fuzzy_misclass_left: bundle.bruteforceStage.totalFuzzyMisclassLeft,
      total_fuzzy_misclass_left_str: bundle.bruteforceStage.totalFuzzyMisclassLeft.toString(),
      z_star_min: bundle.classStage.minZStar,
      z_star_max: bundle.classStage.maxZStar,
      h8_blocks_checked: bundle.classifyStage.h8BlocksChecked,
      h8_blocks_pass: bundle.classifyStage.h8BlocksPass,
      h9_rows_checked: bundle.classifyStage.h9Checked,
      h9_mismatches: bundle.classifyStage.h9Mismatch,
      lcp_max_a5_grid_err: bundle.layerB.maxA5GridErr,
      lcp_h5_pass_count: bundle.layerB.h5PassCount,
      lcp_h5_slopes: bundle.layerB.h5Slopes,
      mc_max_a6_abs_z: bundle.mcStage.maxA6AbsZ,
      mc_h10_pass_count: bundle.mcStage.h10PassCount,
      mc_h10_slopes: bundle.mcStage.h10Slopes,
      mc_min_se: bundle.mcStage.minSe,
      mc_total_trunc_count: bundle.mcStage.totalTruncCount,
      mc_max_trunc_bias_bound: bundle.mcStage.maxTruncBiasBound,
      mc_max_discrete_monitoring_bias: bundle.mcStage.maxDiscreteMonitoringBias,
      fail_cond_a_classifier_or_identities: ev.failCondA,
      fail_cond_b_opt_or_lcp: ev.failCondB,
      fail_cond_c_dom_or_timescale: ev.failCondC,
      fail_cond_d_mc_or_conv: ev.failCondD,
      main_claim_failed: ev.mainClaimFailed,
    },
    anchors: ev.anchors,
    hypotheses: ev.hypotheses,
    criteria_summary: ev.criteriaSummary,
    criteria: ev.criteria,
    runtime: {
      elapsed_sec: audit.elapsedSec,
      classes_sec: bundle.classStage.elapsedSec,
      classify_sec: bundle.classifyStage.elapsedSec,
      bruteforce_sec: bundle.bruteforceStage.elapsedSec,
      layer_b_lcp_sec: bundle.layerBSec,
      layer_c_mc_sec: bundle.mcStage.elapsedSec,
      anchors_sec: bundle.anchorsSec,
      ns_per_row_classify_1core_equiv: nsPerRowClassify1Core,
      ns_per_cell_bf_1core_equiv: nsPerCellBf1Core,
      peak_rss_mb: audit.peakRssMb,
      language: 'TypeScript',
      node_version: process.version,
      node_major: nodeMajor,
      node_minor: nodeMinor,
      arch: process.arch,
      workers,
      loop_allocs: audit.loopAllocsGc,
      loop_allocs_proxy: 'PerformanceObserver(gc)+heapUsed(--expose-gc)',
      heap_delta_bytes: audit.heapDeltaBytes,
      parity_hash_1_2_4_8: audit.parityHash1248,
    },
    vacuous_flags: ev.vacuousFlags,
    logic_lines_total: logicLines.total,
    logic_lines_catalog: logicLines.catalog,
    logic_lines_non_catalog: logicLines.nonCatalog,
    theory_items_total: 24,
    theory_items_unique: 24,
    data_source: 'synthetic',
  };

  writeFileSync(join(outDir, 'results.json'), stringifyBigIntSafeJson(payload, 2) + '\n', 'utf8');
}
