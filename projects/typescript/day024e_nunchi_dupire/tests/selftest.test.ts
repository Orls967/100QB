// Single consolidated node:test suite for day024e (Nunchi — Q08 Dupire Local Vol).
// TS-04 / QNT-08: single consolidated node:test case containing all 19 sub-checks.

import assert from 'node:assert/strict';
import test from 'node:test';
import { measureHotLoopAllocsProxy } from '../src/alloc_probe.js';
import { blackCallNorm, blackCallQuadSimpson, blackPutNorm } from '../src/black.js';
import { nunchiRowBruteforce } from '../src/bruteforce.js';
import { RowClassifyWorkspace, countIndicesInInterval, nunchiRowClassify } from '../src/classify.js';
import { ComplexWorkspace } from '../src/complex_step.js';
import { solveConstantVolPDE } from '../src/dupire_pde.js';
import { runVacuousDetectorProbes, zCritA } from '../src/eval.js';
import { buildSurfaceGrid, runMiniChecksum, runNunchiBundle } from '../src/grid.js';
import { stringifyBigIntSafeJson } from '../src/ioout.js';
import { evalLocalVolPriceFormFromRow, evalLocalVolVarianceForm } from '../src/localvol.js';
import { evalNoiselessDupireFD } from '../src/noise_fd.js';
import { NUNCHI_SEED, Xoshiro256PP, fixedPrngVectors } from '../src/rng.js';
import { erfcCody, invNormCdf, normCdf } from '../src/special.js';
import {
  decodeRowId,
  decodeSurfId,
  encodeRowId,
  encodeSurfId,
  evalDurrlemanG,
  evalGatheralG,
  evalRawSVIW,
  evalSSVIPoint,
  phiOf,
  ssviSurvivalD,
  ssviToRaw,
  thetaOf,
  thetaPrimeOf,
  wingLimitG,
} from '../src/ssvi_ts.js';
import { Fnv1a64 } from '../src/treehash.js';

test('nunchi_selftest', async () => {
  // 1. PRNG fixed vectors (SplitMix64 -> xoshiro256++).
  const pv1 = fixedPrngVectors(NUNCHI_SEED);
  const pv2 = fixedPrngVectors(NUNCHI_SEED);
  assert.deepEqual(pv1, pv2);
  assert.equal(pv1[0].length, 16);
  assert.notEqual(pv1[0], pv1[1]);
  assert.notEqual(pv1[2], pv1[3]);

  // 2. Cody (1969) erfc accuracy <= 1e-15 relative error across reference table + z_crit_A check.
  const erfcTable: ReadonlyArray<[number, number]> = [
    [0.0, 1.0],
    [0.25, 7.23673609831763098e-1],
    [0.46875, 5.07386526782062086e-1],
    [0.5, 4.79500122186953481e-1],
    [1.0, 1.57299207050285161e-1],
    [2.0, 4.67773498104726449e-3],
    [3.99, 1.67392113645208072e-8],
    [4.01, 1.41969394213710518e-8],
    [5.0, 1.53745979442803494e-12],
    [10.0, 2.08848758376254457e-45],
    [20.0, 5.39586561160790118e-176],
  ];
  for (const [x, ref] of erfcTable) {
    const got = erfcCody(x);
    const rel = Math.abs(got - ref) / ref;
    assert.ok(rel <= 1e-15, `erfcCody(${x}) rel=${rel}`);
    if (x > 0) {
      assert.ok(Math.abs(erfcCody(-x) - (2.0 - got)) <= 1e-15);
    }
  }
  const zc = zCritA();
  assert.ok(Math.abs(zc - 3.0233414397391405) <= 1e-12, `zCritA=${zc}`);
  assert.ok(Math.abs(normCdf(invNormCdf(0.99875)) - 0.99875) <= 1e-15);

  // 3. Gatheral = Durrleman identity on 500 pseudo-random points.
  const rng = Xoshiro256PP.fromInt(NUNCHI_SEED ^ 0x55aa);
  for (let i = 0; i < 500; i++) {
    const th = 0.01 + 0.5 * rng.uniformOpen();
    const phi = 0.3 + 2.5 * rng.uniformOpen();
    const rho = -0.8 + 1.6 * rng.uniformOpen();
    const gam = 0.8 * rng.uniformOpen();
    const k = -2.0 + 4.0 * rng.uniformOpen();
    const ev = evalSSVIPoint(th, phi, rho, gam, k);
    const rel = Math.abs(ev.gGatheral - ev.gDurrleman) / Math.max(1.0, Math.abs(ev.gDurrleman));
    assert.ok(rel <= 1e-13, `Gatheral vs Durrleman rel=${rel}`);
  }

  // 4. d_theta w vs central FD and d_T w vs complex-step (h = 1e-30).
  const cws = new ComplexWorkspace();
  const sTest = decodeSurfId(21859);
  const TTest = 0.75;
  const thT = thetaOf(sTest.v0, sTest.vinf, sTest.kappa, TTest);
  const thpT = thetaPrimeOf(sTest.v0, sTest.vinf, sTest.kappa, TTest);
  const phiT = phiOf(sTest.eta, sTest.gamma, thT);
  cws.prepareTimeStep(sTest, TTest);
  for (const k of [-1.2, -0.3, 0.0, 0.4, 1.5]) {
    const ev = evalSSVIPoint(thT, phiT, sTest.rho, sTest.gamma, k);
    const dTh = 1e-5 * thT;
    const wP = evalSSVIPoint(thT + dTh, phiOf(sTest.eta, sTest.gamma, thT + dTh), sTest.rho, sTest.gamma, k).w;
    const wM = evalSSVIPoint(thT - dTh, phiOf(sTest.eta, sTest.gamma, thT - dTh), sTest.rho, sTest.gamma, k).w;
    const dThFd = (wP - wM) / (2.0 * dTh);
    assert.ok(Math.abs(ev.dThetaW - dThFd) <= 1e-9, `d_theta w FD err=${Math.abs(ev.dThetaW - dThFd)}`);
    const dTwAn = thpT * ev.dThetaW;
    const dTwCs = cws.evalDTwComplexStep(sTest.rho, k);
    assert.ok(Math.abs(dTwAn - dTwCs) / Math.max(1.0, Math.abs(dTwAn)) <= 1e-13);
    // Also check local vol two forms (A6)
    const lv = evalLocalVolPriceFormFromRow(thT, thpT, phiT, sTest.rho, sTest.gamma, k);
    assert.ok(Math.abs(lv.vPrice - lv.vVar) / Math.max(1e-30, Math.abs(lv.vVar)) <= 1e-12);
  }

  // 5. Wing limits at k = +/- 1e12.
  const rawT = ssviToRaw(thT, phiT, sTest.rho);
  const gLimN = wingLimitG(rawT.b, rawT.rho, -1);
  const gLimP = wingLimitG(rawT.b, rawT.rho, 1);
  assert.ok(Math.abs(evalSSVIPoint(thT, phiT, sTest.rho, sTest.gamma, -1e12).gDurrleman - gLimN) <= 1e-10);
  assert.ok(Math.abs(evalSSVIPoint(thT, phiT, sTest.rho, sTest.gamma, 1e12).gDurrleman - gLimP) <= 1e-10);

  // 6. SSVI -> raw SVI exact mapping.
  for (const k of [-1.999, -0.5, 0.0, 0.7, 1.999]) {
    const wS = evalSSVIPoint(thT, phiT, sTest.rho, sTest.gamma, k).w;
    const wR = evalRawSVIW(rawT, k);
    assert.ok(Math.abs(wS - wR) / Math.max(1.0, wS) <= 1e-14);
  }

  // 7. Normalized Black call vs Simpson quadrature + put-call parity + survival D vs complex-step.
  for (const [k, w] of [[-1.5, 0.05], [0.0, 0.04], [0.5, 0.25], [1.2, 0.6]] as const) {
    const c = blackCallNorm(k, w);
    const p = blackPutNorm(k, w);
    const cq = blackCallQuadSimpson(k, w, 20_000);
    assert.ok(Math.abs(c - cq) <= 1e-13, `Black quad diff=${Math.abs(c - cq)}`);
    assert.ok(Math.abs(c - p - (1.0 - Math.exp(k))) <= 1e-14);
  }
  for (const k of [-1.0, -0.2, 0.0, 0.3, 1.0]) {
    const dAn = ssviSurvivalD(thT, phiT, sTest.rho, k);
    const dCs = cws.evalSurvivalComplexStep(thT, phiT, sTest.rho, k);
    assert.ok(Math.abs(dAn - dCs) <= 1e-13, `Survival D diff=${Math.abs(dAn - dCs)}`);
  }

  // 8. Integer index counting on hand-crafted intervals.
  // For nk = 10: halfNk = 5, M = 9, k_i = (2*i - 9)/5 = [-1.8, -1.4, -1.0, -0.6, -0.2, 0.2, 0.6, 1.0, 1.4, 1.8]
  assert.equal(countIndicesInInterval(-1.0, 1.0, 10), 6); // i=2..7
  assert.equal(countIndicesInInterval(-0.59, 0.59, 10), 2); // i=4,5 (-0.2, 0.2)
  assert.equal(countIndicesInInterval(-10.0, 10.0, 10), 10);
  assert.equal(countIndicesInInterval(0.25, 0.55, 10), 0);

  // 9. Classifier vs brute force on deliberate root-near-grid-point row AND full mini-grid.
  {
    const ws = new RowClassifyWorkspace();
    const h = new Fnv1a64();
    // Pick an arbitrage-bearing row with high c2 so roots cross inside [-2, 2] near grid points.
    const sArb = decodeSurfId(encodeSurfId(8, 4, 0, 2, 1, 0)); // eta=2.25, gam=0.8, v0=0.01, rho=-0.7
    const TArb = 10 / 250.0;
    const thA = thetaOf(sArb.v0, sArb.vinf, sArb.kappa, TArb);
    const thpA = thetaPrimeOf(sArb.v0, sArb.vinf, sArb.kappa, TArb);
    const phiA = phiOf(sArb.eta, sArb.gamma, thA);
    nunchiRowClassify(999, thA, thpA, phiA, sArb.rho, sArb.gamma, 200_000, ws);
    const bfA = nunchiRowBruteforce(999, thA, phiA, sArb.rho, sArb.gamma, 200_000, true, h);
    assert.ok(ws.nButterfly > 0, 'crafted row must contain butterfly arbitrage');
    assert.equal(ws.nOk, bfA.nOk);
    assert.equal(ws.nButterfly, bfA.nButterfly);
    assert.equal(ws.nCalendar, bfA.nCalendar);
  }

  const miniBundle = await runNunchiBundle(false, NUNCHI_SEED, 4, false);
  assert.equal(miniBundle.h1MismatchedRows, 0, 'classifier vs bruteforce mismatches on mini grid');
  assert.equal(miniBundle.classify.h2CalCells, 0n);
  assert.equal(miniBundle.classify.h3Viol, 0);
  assert.equal(miniBundle.classify.h4Viol, 0);
  assert.equal(miniBundle.classify.h9PairMis, 0);
  assert.equal(miniBundle.classify.h9SelfMis, 0);
  assert.ok(miniBundle.classify.totalBut > 0n, 'mini grid must include butterfly cells');
  assert.ok(miniBundle.classify.totalOk > 0n, 'mini grid must include ok cells');

  // 10. Forward Dupire PDE on constant local variance matches Black with order 2.
  const pdeC = solveConstantVolPDE(0.04, 0.01, 1.0 / 200.0);
  const pdeF = solveConstantVolPDE(0.04, 0.005, 1.0 / 400.0);
  const pdeOrd = Math.log2(pdeC / pdeF);
  assert.ok(pdeF <= 5e-5, `const-vol PDE fine err=${pdeF}`);
  assert.ok(pdeOrd >= 1.9 && pdeOrd <= 2.1, `const-vol PDE order=${pdeOrd}`);

  // 11. Noiseless Dupire FD approaches analytical v_loc with order 2.
  const vTrue = evalLocalVolVarianceForm(sTest, 0.0, 0.5);
  const eFd1 = Math.abs(evalNoiselessDupireFD(sTest, 0.0, 0.5, 0.02, 0.002) - vTrue);
  const eFd2 = Math.abs(evalNoiselessDupireFD(sTest, 0.0, 0.5, 0.01, 0.001) - vTrue);
  const fdOrd = Math.log2(eFd1 / eFd2);
  assert.ok(fdOrd >= 1.9 && fdOrd <= 2.1, `noiseless FD order=${fdOrd}`);

  // 12 & 13. PLB_ORDER invariance + tree digest worker parity (1 vs 4).
  const chkW1 = await runMiniChecksum(NUNCHI_SEED, 1);
  assert.equal(chkW1, miniBundle.gridChecksumHex, 'worker 1 vs 4 mismatch');
  const mg = buildSurfaceGrid(false);
  const revSurfs = Int32Array.from(mg.surfIds).reverse();
  const chkRev = await runMiniChecksum(NUNCHI_SEED, 2, revSurfs);
  assert.equal(chkRev, miniBundle.gridChecksumHex, 'PLB_ORDER mismatch');

  // 14. ID encode/decode round-trip.
  for (const sid of [0, 4, 15484, 40500, 80999]) {
    const d = decodeSurfId(sid);
    assert.equal(encodeSurfId(d.iEta, d.iGam, d.iV0, d.iVinf, d.iKap, d.iRho), sid);
    const rid = encodeRowId(sid, 750);
    const dr = decodeRowId(rid);
    assert.equal(dr.surfId, sid);
    assert.equal(dr.j, 750);
  }

  // 15. BigInt vs Number overflow proof above 2^53 (TS-06).
  // Adding 1 to 12,150,000,000,000,000 loses precision in IEEE-754 number (ULP = 2 at 1.215e16),
  // whereas BigInt preserves exact integer count!
  const targetNum = 12_150_000_000_000_000;
  assert.equal(targetNum + 1, targetNum, 'IEEE-754 double cannot distinguish +1 at 1.215e16');
  const targetBig = 12_150_000_000_000_000n;
  assert.equal(targetBig + 1n, 12_150_000_000_000_001n);
  assert.notEqual(targetBig + 1n, targetBig);

  // 16. FNV-1a 64-bit Uint32-pair implementation vs standard reference vectors.
  const fnv = new Fnv1a64();
  assert.equal(fnv.toHex(), 'cbf29ce484222325');
  fnv.updateAscii('foobar');
  assert.equal(fnv.toHex(), '85944171f73967e8');
  fnv.reset();
  fnv.updateAscii('a');
  assert.equal(fnv.toHex(), 'af63dc4c8601ec8c');

  // 17. NaN/Infinity never leak into JSON output.
  const badJson = stringifyBigIntSafeJson({ ok: 12_150_000_000_000_000n, a: Number.NaN, b: Number.POSITIVE_INFINITY });
  assert.ok(badJson.includes('12150000000000000'));
  assert.ok(!badJson.includes('NaN') && !badJson.includes('Infinity'));
  const parsed = JSON.parse(badJson) as { a: null; b: null };
  assert.equal(parsed.a, null);
  assert.equal(parsed.b, null);

  // 18. Vacuous / hampa detector on synthetic zero-SE, high-|t|, high-|d| cases.
  assert.equal(runVacuousDetectorProbes(), 3);

  // 19. Hot-loop allocation proxy (loop_allocs === 0 GC events under --expose-gc).
  const alloc = await measureHotLoopAllocsProxy();
  assert.equal(alloc.gcExposed, true, 'run tests with --expose-gc');
  assert.equal(alloc.gcEvents, 0, `expected 0 GC events in hot loop, got ${alloc.gcEvents}`);
  assert.ok(evalDurrlemanG(0, 0.04, 0, 0) === 1.0 && evalGatheralG(0, 0.04, 0, 0) === 1.0);
});
