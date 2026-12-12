// CLI entry point for day024e (Nunchi — Dupire local volatility classification & ill-posedness).

import { spawnSync } from 'node:child_process';
import * as fs from 'node:fs';
import * as path from 'node:path';
import { performance } from 'node:perf_hooks';
import { fileURLToPath } from 'node:url';
import { measureHotLoopAllocsProxy } from './alloc_probe.js';
import { RunAudit, buildEvaluation, runVacuousDetectorProbes } from './eval.js';
import {
  checkWorkerParity1248,
  dumpRowCellsSlice,
  runNunchiBundle,
} from './grid.js';
import {
  countProjectFiles,
  countTestCalls,
  readChecksumFromResultsJson,
  sha256FileHex,
  writeAllArchivesGz,
  writeResultsJson,
} from './ioout.js';
import { NUNCHI_SEED } from './rng.js';

function getPeakRssMb(): number {
  const ru = process.resourceUsage();
  // On both macOS and Linux, Node process.resourceUsage().maxRSS is reported in kilobytes (KiB).
  return ru.maxRSS / 1024.0;
}

function findProjectDir(): string {
  const here = path.dirname(fileURLToPath(import.meta.url));
  const cands = [
    process.cwd(),
    path.resolve(here, '../..'),
    path.resolve(process.cwd(), 'projects/typescript/day024e_nunchi_dupire'),
  ];
  for (const c of cands) {
    if (fs.existsSync(path.join(c, 'SPEC.md'))) return c;
  }
  return process.cwd();
}

function compareOutputDirs(dirs: string[]): boolean {
  const archives = [
    'dupire_atlas.csv.gz',
    'dupire_rows_sample.csv.gz',
    'bruteforce.csv.gz',
    'pde.csv.gz',
    'noise_amp.csv.gz',
  ];
  const refDir = dirs[0];
  const refChk = readChecksumFromResultsJson(path.join(refDir, 'results.json'));
  if (!refChk) {
    console.error(`Missing checksum in ${refDir}/results.json`);
    return false;
  }
  for (let i = 1; i < dirs.length; i++) {
    const d = dirs[i];
    const chk = readChecksumFromResultsJson(path.join(d, 'results.json'));
    if (chk !== refChk) {
      console.error(`Checksum mismatch: ${refDir}=${refChk} vs ${d}=${chk}`);
      return false;
    }
    for (const f of archives) {
      const b1 = fs.readFileSync(path.join(refDir, f));
      const b2 = fs.readFileSync(path.join(d, f));
      if (Buffer.compare(b1, b2) !== 0) {
        console.error(`Archive byte mismatch on ${f}: ${refDir} vs ${d}`);
        return false;
      }
    }
  }
  console.log(`COMPARE DIRS OK (${dirs.join(' == ')}): checksum=${refChk}, all 5 archives bit-identical`);
  return true;
}

// Run genuine --jitless vs JIT check on mini grid inside full mode (QNT-18).
function checkJitlessInRun(mainScriptPath: string, jitMiniHash: string): { checked: boolean; match: boolean; hash: string } {
  const tmpDir = '/tmp/nunchi_jitless_inrun_chk';
  fs.rmSync(tmpDir, { recursive: true, force: true });
  const res = spawnSync(
    process.execPath,
    ['--jitless', mainScriptPath, '--mode', 'small', '--workers', '4', '--out', tmpDir, '--skip-self-audit'],
    { stdio: 'pipe', encoding: 'utf8' },
  );
  if (res.status !== 0) {
    fs.rmSync(tmpDir, { recursive: true, force: true });
    return { checked: true, match: false, hash: '' };
  }
  const jHash = readChecksumFromResultsJson(path.join(tmpDir, 'results.json'));
  fs.rmSync(tmpDir, { recursive: true, force: true });
  return { checked: true, match: jHash.length === 16 && jHash === jitMiniHash, hash: jHash };
}

async function main(): Promise<void> {
  const args = process.argv.slice(2);
  let mode = 'full';
  let workers = 4;
  let outDir = 'out';
  let checkParityFlag = false;
  let skipSelfAudit = false;
  let compareWithPath = '';
  let dumpRowsPath = '';
  let dumpCellsArgs: [number, number, number] | null = null;
  let compareDirs: string[] | null = null;

  for (let i = 0; i < args.length; i++) {
    const a = args[i];
    if (a === '--mode' && i + 1 < args.length) mode = args[++i];
    else if (a === '--workers' && i + 1 < args.length) workers = Number.parseInt(args[++i], 10);
    else if (a === '--out' && i + 1 < args.length) outDir = args[++i];
    else if (a === '--check-parity') checkParityFlag = true;
    else if (a === '--skip-self-audit') skipSelfAudit = true;
    else if (a === '--compare-with' && i + 1 < args.length) compareWithPath = args[++i];
    else if (a === '--dump-rows' && i + 1 < args.length) dumpRowsPath = args[++i];
    else if (a === '--dump-cells' && i + 3 < args.length) {
      dumpCellsArgs = [
        Number.parseInt(args[++i], 10),
        Number.parseInt(args[++i], 10),
        Number.parseInt(args[++i], 10),
      ];
    } else if (a === '--compare-dirs') {
      compareDirs = args.slice(i + 1);
      break;
    } else {
      console.error(`Unknown argument: ${a}`);
      process.exit(2);
    }
  }

  if (compareDirs) {
    process.exit(compareOutputDirs(compareDirs) ? 0 : 1);
  }
  if (dumpCellsArgs) {
    dumpRowCellsSlice(dumpCellsArgs[0], dumpCellsArgs[1], dumpCellsArgs[2]);
    process.exit(0);
  }
  if (checkParityFlag) {
    const p = await checkWorkerParity1248(NUNCHI_SEED);
    console.log(`PARITY_CHECK (workers 1/2/4/8): hash=${p.hash} ok=${p.match ? 1 : 0}`);
    process.exit(p.match ? 0 : 1);
  }
  if (mode !== 'full' && mode !== 'small') {
    console.error(`Invalid --mode: ${mode}`);
    process.exit(2);
  }
  if (!(workers >= 1)) workers = 1;

  const fullMode = mode === 'full';
  const tWall0 = performance.now();
  const projectDir = findProjectDir();
  const specSha = sha256FileHex(path.join(projectDir, 'SPEC.md'));
  if (specSha.length !== 64) {
    console.error(`Failed to hash SPEC.md in ${projectDir}`);
    process.exit(1);
  }

  const probe = await measureHotLoopAllocsProxy();
  const audit: RunAudit = {
    fullMode,
    specSha256: specSha,
    trackedFilesCount: countProjectFiles(projectDir),
    testsCount: countTestCalls(projectDir),
    vacuousProbesPassed: runVacuousDetectorProbes(),
    gcExposed: probe.gcExposed,
    loopAllocs: probe.gcEvents,
    heapDeltaBytes: probe.heapDeltaBytes,
    parityMatch: false,
    parityHash: '',
    jitlessChecked: false,
    jitlessMatch: false,
    jitlessHash: '',
    compareProvided: false,
    run1Checksum: '',
    run2Checksum: '',
    compareMatch: false,
    archivesOk: false,
    maxArchiveBytes: 0,
    elapsedBeforeAnchorsSec: 0,
    peakRssMb: 0,
  };

  if (!skipSelfAudit) {
    if (fullMode) {
      const p = await checkWorkerParity1248(NUNCHI_SEED);
      audit.parityMatch = p.match;
      audit.parityHash = p.hash;
      const jl = checkJitlessInRun(fileURLToPath(import.meta.url), p.hash);
      audit.jitlessChecked = jl.checked;
      audit.jitlessMatch = jl.match;
      audit.jitlessHash = jl.hash;
    } else {
      const isJitless = process.execArgv.includes('--jitless');
      if (!isJitless) {
        const p = await checkWorkerParity1248(NUNCHI_SEED);
        audit.parityMatch = p.match;
        audit.parityHash = p.hash;
      }
    }
  }

  const bundle = await runNunchiBundle(
    fullMode,
    NUNCHI_SEED,
    workers,
    fullMode,
    undefined,
    dumpRowsPath || undefined,
  );
  audit.run2Checksum = bundle.gridChecksumHex;
  if (compareWithPath) {
    audit.compareProvided = true;
    audit.run1Checksum = readChecksumFromResultsJson(compareWithPath);
    audit.compareMatch = audit.run1Checksum.length === 16 && audit.run1Checksum === bundle.gridChecksumHex;
  }

  const arch = writeAllArchivesGz(outDir, bundle);
  audit.archivesOk = arch.allPositive;
  audit.maxArchiveBytes = arch.maxBytes;
  audit.elapsedBeforeAnchorsSec = (performance.now() - tWall0) / 1000.0;
  audit.peakRssMb = getPeakRssMb();

  const ev = await buildEvaluation(bundle, NUNCHI_SEED, workers, audit);
  const totalElapsedSec = (performance.now() - tWall0) / 1000.0;
  const finalRssMb = getPeakRssMb();

  writeResultsJson(outDir, projectDir, NUNCHI_SEED, workers, bundle, ev, audit, arch, totalElapsedSec, finalRssMb);

  let ter = 0, seb = 0, bel = 0, ham = 0;
  for (const c of ev.criteria) {
    if (c.status === 'tercapai') ter++;
    else if (c.status === 'sebagian') seb++;
    else if (c.status === 'belum tercapai') bel++;
    else if (c.status === 'hampa') ham++;
  }
  console.log(
    `day024e (${mode}, w=${workers}): ${ter}/${ev.criteria.length} tercapai (seb=${seb}, bel=${bel}, ham=${ham}) | ` +
    `checksum=${bundle.gridChecksumHex} | cl=${bundle.classify.elapsedSec.toFixed(2)}s bf=${bundle.bruteforce.elapsedSec.toFixed(2)}s ` +
    `B=${bundle.layerB.elapsedSec.toFixed(2)}s C=${bundle.layerC.elapsedSec.toFixed(2)}s anch=${ev.anchorsElapsedSec.toFixed(2)}s ` +
    `tot=${totalElapsedSec.toFixed(2)}s | rss=${finalRssMb.toFixed(2)}MB | gc=${audit.loopAllocs}`,
  );
}

main().catch((err) => {
  console.error(err);
  process.exit(1);
});
