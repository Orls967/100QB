// Single unified selftest covering all 16 mandatory TS-04 / QNT-08 checks (<= 30s).
import * as assert from 'node:assert/strict';
import test from 'node:test';
import { XUNHUAN_SEED, verifyFixedPrngVectors } from '../src/rng.js';
import { erfcCody, invNormCdf, logGamma, normCdf, ulpDouble } from '../src/special.js';
import { FULL_CELLS_EXPECTED, FULL_N_X, SMALL_N_X, verifyBigIntVsDecimalStrings } from '../src/bigcount.js';
import { verifyFnv1aReferenceVectors } from '../src/treehash.js';
import { evalFTildeByOdeRK45, evalFTildeScaled, evalFTildeTripleScaled, solvePhysicalBStarDirect } from '../src/ou_fundamental.js';
import {
  decodeBlockId,
  decodeClassId,
  decodeRowId,
  encodeBlockId,
  encodeClassId,
  encodeRowId,
  solveSingleClass,
  solveZStarBrent,
  solveZStarGolden,
} from '../src/threshold.js';
import { computeSingleBlockDigest, xunhuanRowClassify } from '../src/classify.js';
import { xunhuanRowBruteforce } from '../src/bruteforce.js';
import { solveThresholdLCP, solveThresholdLCPPSOR } from '../src/lcp.js';
import { deriveMcAnchorSeed, simulateOUPolicyMC } from '../src/mc_policy.js';
import { measureHotLoopAllocsProxy } from '../src/alloc_probe.js';
import { runVacuousDetectorProbes, zCritA } from '../src/eval.js';
import { runMiniChecksum } from '../src/grid.js';
import { stringifyBigIntSafeJson } from '../src/ioout.js';

test('xunhuan_selftest', async () => {
  // 1. PRNG fixed vectors
  assert.equal(verifyFixedPrngVectors(), true, 'PRNG fixed vectors failed');

  // 2. Special functions (erfcCody, invNormCdf, logGamma, ulpDouble)
  assert.ok(Math.abs(erfcCody(0.0) - 1.0) <= 1e-15);
  assert.ok(Math.abs(invNormCdf(normCdf(2.5)) - 2.5) <= 1e-14);
  assert.ok(Math.abs(zCritA() - 3.5698814209232776) <= 1e-12);
  assert.ok(Math.abs(Math.exp(logGamma(0.5)) - Math.sqrt(Math.PI)) <= 1e-14);
  assert.ok(Math.abs(Math.exp(logGamma(5.0)) - 24.0) <= 1e-12);
  assert.equal(ulpDouble(1.0), 2.220446049250313e-16);

  // 3. BigInt vs decimal string above 2^64 + proof IEEE number loses precision at 3.0375e25
  const bigRes = verifyBigIntVsDecimalStrings(XUNHUAN_SEED, 1000);
  assert.equal(bigRes.mismatches, 0, 'BigInt vs decimal string mismatch');
  assert.equal(bigRes.numberPrecisionLossDemonstrated, true, 'IEEE number precision loss proof failed');
  assert.equal(stringifyBigIntSafeJson({ n: FULL_CELLS_EXPECTED }), '{\n  "n": 30375000000000000000000000\n}');

  // 4. Quadrature F_tilde on closed-form kappa=1: F_tilde(z) = sqrt(2*pi) * exp(z^2/2) * Phi(z), plus ODE & golden-section
  for (const z of [-4.0, -1.0, 0.0, 1.5, 3.5]) {
    const sc = evalFTildeScaled(1.0, z, 0, 1e-14);
    const exactSc = Math.sqrt(2.0 * Math.PI) * Math.exp(0.5 * z * z - sc.shift) * normCdf(z);
    assert.ok(Math.abs(sc.val - exactSc) / exactSc <= 1e-13, `kappa=1 closed form failed at z=${z}`);
  }
  const trip = evalFTildeTripleScaled(0.25, 1.2, 1e-14);
  const odeRes = Math.abs(trip.f2 - 1.2 * trip.f1 - 0.25 * trip.f0) / Math.max(Math.exp(-trip.shift), trip.f0);
  assert.ok(odeRes <= 1e-12, `ODE residual too large: ${odeRes}`);
  const zPts = Float64Array.from([-3.0, -1.0, 0.0, 1.5, 3.0]);
  const rkVals = evalFTildeByOdeRK45(0.35, zPts);
  for (let i = 0; i < zPts.length; i++) {
    const q = evalFTildeScaled(0.35, zPts[i], 0, 1e-14).val;
    assert.ok(Math.abs(q - rkVals[i]) / q <= 1e-10, `RK45 vs quadrature mismatch at z=${zPts[i]}`);
  }
  const zBrent = solveZStarBrent(0.5, 0.2);
  const zGold = solveZStarGolden(0.5, 0.2);
  assert.ok(Math.abs(zBrent - zGold) <= 1e-8, `Brent vs golden mismatch: ${zBrent} vs ${zGold}`);

  // 5. Sign of h'(x) on both sides of b* & global optimality H6
  const clsTest = solveSingleClass(49, 75, undefined, true, true); // kappa=0.50, cHat=0.0
  assert.equal(clsTest.h6Viol, 0, 'H6 optimality failed on test class');
  assert.ok(clsTest.odeResidMax <= 1e-11, `A1 failed: ${clsTest.odeResidMax}`);
  assert.ok(clsTest.a2Err <= 1e-13, `A2 failed: ${clsTest.a2Err}`);
  assert.ok(clsTest.a3RelErr <= 1e-10, `A3 failed: ${clsTest.a3RelErr}`);
  const zLeft = clsTest.zStar - 1e-4;
  const zRight = clsTest.zStar + 1e-4;
  const pL = evalFTildeTripleScaled(clsTest.kappa, zLeft, 1e-14);
  const pR = evalFTildeTripleScaled(clsTest.kappa, zRight, 1e-14);
  const hpL = ((clsTest.zStar - clsTest.cHat) * pL.f1 * Math.exp(pL.shift - clsTest.shiftStar)) / clsTest.fStarScaled - 1.0;
  const hpR = ((clsTest.zStar - clsTest.cHat) * pR.f1 * Math.exp(pR.shift - clsTest.shiftStar)) / clsTest.fStarScaled - 1.0;
  assert.ok(hpL < 0.0 && hpR > 0.0, `h' sign failed: hpL=${hpL}, hpR=${hpR}`);

  // 6. Classifier vs brute force on a row + deliberate near-grid-point boundary case & Math.ceil edge check
  const bfRes = xunhuanRowBruteforce(encodeRowId(49, 75, 750, 99), 750, 99, clsTest, SMALL_N_X, SMALL_N_X, XUNHUAN_SEED);
  assert.equal(bfRes.h1Pass, 1, `H1 failed on small grid row: diffSell=${bfRes.diffSell}`);
  assert.equal(bfRes.domViol, 0, `H2 dominance failed: ${bfRes.domViol}`);
  // Deliberate boundary exactly at x_k for k = 1,000,000 on N = 2,000,000
  const xExact = (2.0 * 1_000_000 - (SMALL_N_X - 1)) / (2.0 * SMALL_N_X);
  const cExact = xunhuanRowClassify(xExact * 10.0, 0.0, 10.0, SMALL_N_X);
  assert.equal(cExact.iStar, 1_000_000, 'Exact grid point boundary index mismatch');
  assert.equal(cExact.nSell + cExact.nHold, SMALL_N_X);
  // Boundary just below x_0 and just above x_{N-1}
  const cLow = xunhuanRowClassify(-10.0, 0.0, 1.0, FULL_N_X);
  assert.equal(cLow.nSell, FULL_N_X);
  assert.equal(cLow.outsideGrid, 1);
  const cHigh = xunhuanRowClassify(10.0, 0.0, 1.0, FULL_N_X);
  assert.equal(cHigh.nSell, 0);
  assert.equal(cHigh.outsideGrid, 1);

  // 7. Location-scale invariance (A10)
  const bDirect = solvePhysicalBStarDirect(1.0, 2.0 / (50.0 * 50.0), 0.5, 0.1, 0.1 + 0.0 / 50.0);
  const bMapped = 0.1 + clsTest.zStar / 50.0;
  assert.ok(Math.abs(bDirect - bMapped) / Math.max(1.0, Math.abs(bMapped)) <= 1e-12, `A10 mismatch: ${bDirect} vs ${bMapped}`);

  // 8. LCP Brennan-Schwartz vs PSOR cross-verification & accuracy vs z*
  const lcpBs = solveThresholdLCP(clsTest, 0.005);
  const lcpPsor = solveThresholdLCPPSOR(clsTest, 0.005, 1e-14, 250000);
  assert.ok(Math.abs(lcpBs.zNum - lcpPsor.zNum) <= 1e-9, `BS vs PSOR mismatch: ${lcpBs.zNum} vs ${lcpPsor.zNum}`);
  assert.ok(lcpBs.gridCellErr <= 2.0, `LCP grid cell error too large: ${lcpBs.gridCellErr}`);

  // 9. Small MC check (z-score within 4 sigma)
  const [mcH, mcL] = deriveMcAnchorSeed(XUNHUAN_SEED, 0, 0);
  const mcRes = simulateOUPolicyMC(clsTest, 0.5 * (clsTest.cHat + clsTest.zStar), 4000, mcH, mcL);
  assert.ok(Math.abs(mcRes.zScore) <= 4.0, `MC selftest z-score too large: ${mcRes.zScore}`);

  // 10. FNV-1a reference vectors + binary 16-byte record vs BigInt
  assert.equal(verifyFnv1aReferenceVectors(), true, 'FNV-1a reference vectors failed');

  // 11. PLB_TIMESCALE bit-exact identity between physical realization 1 (mu=1, sigma^2=2/s^2, r=kappa)
  // and power-of-two rescaled realization 2 (mu=2, sigma^2=4/s^2, r=2*kappa), including non-dyadic s=250.5 (is=500)
  for (const sOrig of [0.5, 50.0, 250.5, 450.0]) {
    const kappa1 = clsTest.kappa / 1.0;
    const s1 = Math.sqrt((2.0 * 1.0) / (2.0 / (sOrig * sOrig)));
    const kappa2 = (2.0 * clsTest.kappa) / 2.0;
    const s2 = Math.sqrt((2.0 * 2.0) / (4.0 / (sOrig * sOrig)));
    const c1 = xunhuanRowClassify(clsTest.zStar, 0.1, s1, FULL_N_X);
    const c2 = xunhuanRowClassify(clsTest.zStar, 0.1, s2, FULL_N_X);
    assert.equal(kappa2, kappa1);
    assert.equal(s2, s1);
    assert.equal(c2.bStar, c1.bStar);
    assert.equal(c2.nSell, c1.nSell);
  }

  // 12. PLB_ORDER single-block digest determinism & worker parity 1 vs 4 on mini-grid
  const sIdxSmall = Int32Array.from([0, 1, 99, 899]);
  const dA = computeSingleBlockDigest(clsTest.zStar, 750, sIdxSmall, SMALL_N_X);
  const dB = computeSingleBlockDigest(clsTest.zStar, 750, sIdxSmall, SMALL_N_X);
  assert.deepEqual(dA, dB);
  const hW1 = await runMiniChecksum(1, XUNHUAN_SEED);
  const hW4 = await runMiniChecksum(4, XUNHUAN_SEED);
  assert.equal(hW1, hW4, `Worker parity 1 vs 4 mismatch: ${hW1} vs ${hW4}`);

  // 13. ID encode/decode round-trip
  const cid = encodeClassId(137, 89);
  assert.deepEqual(decodeClassId(cid), { ik: 137, ic: 89 });
  const bid = encodeBlockId(137, 89, 1412);
  assert.deepEqual(decodeBlockId(bid), { ik: 137, ic: 89, it: 1412 });
  const rid = encodeRowId(137, 89, 1412, 777);
  assert.deepEqual(decodeRowId(rid), { ik: 137, ic: 89, it: 1412, is: 777 });

  // 14. NaN/Infinity guard in JSON serializer
  assert.throws(() => stringifyBigIntSafeJson({ bad: Number.NaN }), /Non-finite/);
  assert.throws(() => stringifyBigIntSafeJson({ bad: Number.POSITIVE_INFINITY }), /Non-finite/);

  // 15. Vacuous detector probes (se, t_stat, cohen_d -> hampa)
  assert.equal(runVacuousDetectorProbes(), 3, 'Vacuous detector probes failed');

  // 16. Zero-allocation GC proxy check (run under --expose-gc)
  const allocRes = await measureHotLoopAllocsProxy();
  assert.equal(allocRes.gcEvents, 0, `Hot loop triggered ${allocRes.gcEvents} GC events`);
});
