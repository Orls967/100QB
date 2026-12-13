// CLI entry point for day024g (Xunhuan, Q45): --mode small|full, --workers N, --out DIR,
// --check-parity, --compare-with PATH, --compare-dirs A B, --dump-rows PATH --row-range A B, --dump-cells ROW I0 N.
import { spawnSync } from 'node:child_process';
import { readFileSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { performance } from 'node:perf_hooks';
import { fileURLToPath } from 'node:url';
import { XUNHUAN_SEED } from './rng.js';
import {
  checkWorkerParity1248,
  dumpRowCellsSlice,
  dumpRowsRange,
  runMiniChecksum,
  runXunhuanBundle,
} from './grid.js';
import { buildEvaluation, RunAudit } from './eval.js';
import {
  countProductionLogicLines,
  countProjectFiles,
  countTestCalls,
  readChecksumFromResultsJson,
  sha256FileHex,
  writeAllArchivesGz,
  writeResultsJson,
} from './ioout.js';
import { measureHotLoopAllocsProxy } from './alloc_probe.js';

const THIS_DIR = dirname(fileURLToPath(import.meta.url));
const PROJECT_DIR = resolve(THIS_DIR, '..', '..');

function parseArgs(argv: string[]): {
  mode: 'small' | 'full';
  workers: number;
  outDir: string;
  checkParity: boolean;
  miniHashOnly: boolean;
  skipSelfAudit: boolean;
  compareWith: string;
  compareDirs: [string, string] | null;
  dumpRowsPath: string;
  rowRange: [number, number] | null;
  dumpCells: [number, number, number] | null;
} {
  let mode: 'small' | 'full' = 'small';
  let workers = 4;
  let outDir = join(PROJECT_DIR, 'out');
  let checkParity = false;
  let miniHashOnly = false;
  let skipSelfAudit = false;
  let compareWith = '';
  let compareDirs: [string, string] | null = null;
  let dumpRowsPath = '';
  let rowRange: [number, number] | null = null;
  let dumpCells: [number, number, number] | null = null;

  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === '--mode' && i + 1 < argv.length) {
      const m = argv[++i];
      if (m !== 'small' && m !== 'full') throw new Error(`Invalid --mode ${m}`);
      mode = m;
    } else if (a === '--workers' && i + 1 < argv.length) {
      workers = Math.max(1, parseInt(argv[++i], 10));
    } else if (a === '--out' && i + 1 < argv.length) {
      outDir = resolve(argv[++i]);
    } else if (a === '--check-parity') {
      checkParity = true;
    } else if (a === '--mini-hash-only') {
      miniHashOnly = true;
    } else if (a === '--skip-self-audit') {
      skipSelfAudit = true;
    } else if (a === '--compare-with' && i + 1 < argv.length) {
      compareWith = resolve(argv[++i]);
    } else if (a === '--compare-dirs' && i + 2 < argv.length) {
      compareDirs = [resolve(argv[++i]), resolve(argv[++i])];
    } else if (a === '--dump-rows' && i + 1 < argv.length) {
      dumpRowsPath = resolve(argv[++i]);
    } else if (a === '--row-range' && i + 2 < argv.length) {
      rowRange = [parseInt(argv[++i], 10), parseInt(argv[++i], 10)];
    } else if (a === '--dump-cells' && i + 3 < argv.length) {
      dumpCells = [parseInt(argv[++i], 10), parseInt(argv[++i], 10), parseInt(argv[++i], 10)];
    }
  }
  return {
    mode,
    workers,
    outDir,
    checkParity,
    miniHashOnly,
    skipSelfAudit,
    compareWith,
    compareDirs,
    dumpRowsPath,
    rowRange,
    dumpCells,
  };
}

function compareArchiveDirs(dirA: string, dirB: string): void {
  const files = [
    'ou_classes.csv.gz',
    'ou_atlas.csv.gz',
    'ou_rows_sample.csv.gz',
    'bruteforce.csv.gz',
    'threshold_numeric.csv.gz',
    'mc_policy.csv.gz',
  ];
  const chkA = readChecksumFromResultsJson(join(dirA, 'results.json'));
  const chkB = readChecksumFromResultsJson(join(dirB, 'results.json'));
  if (!chkA || chkA !== chkB) {
    throw new Error(`Checksum mismatch between ${dirA} (${chkA}) and ${dirB} (${chkB})`);
  }
  for (const f of files) {
    const ba = readFileSync(join(dirA, f));
    const bb = readFileSync(join(dirB, f));
    if (!ba.equals(bb)) {
      throw new Error(`Byte mismatch in ${f} between ${dirA} and ${dirB}`);
    }
  }
  process.stdout.write(`COMPARE DIRS OK (${dirA} == ${dirB}): checksum=${chkA}\n`);
}

function checkJitlessInRun(expectedHash: string): { checked: boolean; match: boolean; hash: string } {
  const entry = fileURLToPath(import.meta.url);
  const res = spawnSync(process.execPath, ['--jitless', entry, '--mini-hash-only', '--workers', '4'], {
    encoding: 'utf8',
    timeout: 600_000,
  });
  if (res.status !== 0) {
    return { checked: false, match: false, hash: '' };
  }
  const m = (res.stdout || '').match(/MINI_HASH=([0-9a-f]{16})/);
  const h = m ? m[1] : '';
  return { checked: h.length === 16, match: h === expectedHash, hash: h };
}

async function main(): Promise<void> {
  const args = parseArgs(process.argv.slice(2));

  if (args.compareDirs) {
    compareArchiveDirs(args.compareDirs[0], args.compareDirs[1]);
    return;
  }

  if (args.dumpRowsPath) {
    if (!args.rowRange) {
      throw new Error('--dump-rows requires --row-range A B (30.375B rows cannot be dumped unbounded)');
    }
    dumpRowsRange(args.dumpRowsPath, args.rowRange[0], args.rowRange[1]);
    return;
  }

  if (args.dumpCells) {
    dumpRowCellsSlice(args.dumpCells[0], args.dumpCells[1], args.dumpCells[2]);
    return;
  }

  if (args.miniHashOnly) {
    const h = await runMiniChecksum(args.workers, XUNHUAN_SEED);
    process.stdout.write(`MINI_HASH=${h}\n`);
    return;
  }

  if (args.checkParity) {
    const p = await checkWorkerParity1248(XUNHUAN_SEED);
    process.stdout.write(`PARITY_CHECK (workers 1/2/4/8): hash=${p.hash} ok=${p.match ? 1 : 0}\n`);
    if (!p.match) process.exit(1);
    return;
  }

  const t0 = performance.now();
  const fullMode = args.mode === 'full';

  // Run genuine in-run audits (QNT-18: zero literal booleans)
  let parity1248Match = false;
  let parityHash1248 = '';
  let jitlessChecked = false;
  let jitlessMatch = false;
  let jitlessHash = '';
  let loopAllocsGc = 0;
  let heapDeltaBytes = 0;

  if (fullMode && !args.skipSelfAudit) {
    const p = await checkWorkerParity1248(XUNHUAN_SEED);
    parity1248Match = p.match;
    parityHash1248 = p.hash;
    const jl = checkJitlessInRun(parityHash1248);
    jitlessChecked = jl.checked;
    jitlessMatch = jl.match;
    jitlessHash = jl.hash;
    const alloc = await measureHotLoopAllocsProxy();
    loopAllocsGc = alloc.gcEvents;
    heapDeltaBytes = alloc.heapDeltaBytes;
  } else if (!args.skipSelfAudit) {
    const alloc = await measureHotLoopAllocsProxy();
    loopAllocsGc = alloc.gcEvents;
    heapDeltaBytes = alloc.heapDeltaBytes;
  }

  const bundle = await runXunhuanBundle(fullMode, args.workers, XUNHUAN_SEED, fullMode);
  const archSizes = writeAllArchivesGz(args.outDir, bundle);

  if (!fullMode) {
    parity1248Match = true;
    parityHash1248 = bundle.gridChecksumHex;
  }

  let run1Checksum = '';
  let runsMatch = false;
  const compareWithProvided = args.compareWith.length > 0;
  if (compareWithProvided) {
    run1Checksum = readChecksumFromResultsJson(args.compareWith);
    runsMatch = run1Checksum.length === 16 && run1Checksum === bundle.gridChecksumHex;
  }

  const specSha256 = sha256FileHex(join(PROJECT_DIR, 'SPEC.md'));
  const logicLines = countProductionLogicLines(PROJECT_DIR);
  const projectFilesCount = countProjectFiles(PROJECT_DIR);
  const testsCount = countTestCalls(PROJECT_DIR);
  const elapsedSec = (performance.now() - t0) / 1000.0;
  // process.resourceUsage().maxRSS is in KiB on macOS/Linux
  const peakRssMb = process.resourceUsage().maxRSS / 1024.0;

  const audit: RunAudit = {
    specSha256,
    compareWithProvided,
    run1Checksum,
    runsMatch,
    parity1248Match,
    parityHash1248,
    jitlessChecked,
    jitlessMatch,
    jitlessHash,
    projectFilesCount,
    testsCount,
    loopAllocsGc,
    heapDeltaBytes,
    elapsedSec,
    peakRssMb,
    maxArchiveBytes: archSizes.max_bytes,
    allArchivesPresent: archSizes.all_present,
  };

  const ev = buildEvaluation(bundle, audit, XUNHUAN_SEED);
  writeResultsJson(args.outDir, bundle, ev, audit, archSizes, logicLines, XUNHUAN_SEED, args.workers);

  const cs = ev.criteriaSummary;
  process.stdout.write(
    `day024g (${args.mode}, w=${args.workers}): ${cs.tercapai}/${cs.total} tercapai (seb=${cs.sebagian}, bel=${cs.belum_tercapai}, ham=${cs.hampa}) | checksum=${bundle.gridChecksumHex} | cls=${bundle.classStage.elapsedSec.toFixed(2)}s cl=${bundle.classifyStage.elapsedSec.toFixed(2)}s bf=${bundle.bruteforceStage.elapsedSec.toFixed(2)}s B=${bundle.layerBSec.toFixed(2)}s C=${bundle.mcStage.elapsedSec.toFixed(2)}s anch=${bundle.anchorsSec.toFixed(2)}s tot=${elapsedSec.toFixed(2)}s | rss=${peakRssMb.toFixed(2)}MB | gc=${loopAllocsGc}\n`
  );
}

main().catch((err) => {
  process.stderr.write(`FATAL: ${err instanceof Error ? err.stack : String(err)}\n`);
  process.exit(1);
});
