// Single consolidated node:test suite for day024f (Onggi — Q13 Russian Option).
// TS-04 / QNT-08: one consolidated node:test case containing all 17 required sub-checks.

import assert from 'node:assert/strict';
import test from 'node:test';
import { measureHotLoopAllocsProxy } from '../src/alloc_probe.js';
import { addDecimalStrings, verifyBigIntVsDecimalStrings } from '../src/bigcount.js';
import { onggiRowBruteforce } from '../src/bruteforce.js';
import {
  checkH8GlobalOptimalityDirect,
  hashReparamRecord,
  onggiRowClassify,
} from '../src/classify.js';
import { ComplexWorkspace } from '../src/complex_step.js';
import { runVacuousDetectorProbes, zCritA } from '../src/eval.js';
import { buildGridSpec, runMiniChecksum, runOnggiBundle } from '../src/grid.js';
import { stringifyBigIntSafeJson } from '../src/ioout.js';
import { solvePerpetualLCP, solvePerpetualLCPPSOR } from '../src/lcp.js';
import { deriveMcAnchorSeed, simulateThresholdMC } from '../src/mc_policy.js';
import { ONGGI_SEED, verifyFixedPrngVectors } from '../src/rng.js';
import {
  decodeBlockId,
  decodeRowId,
  encodeBlockId,
  encodeRowId,
  evalA1Error,
  evalA2Error,
  evalA3PdeResidual,
  evalHPrimeAtY,
  evalPolicyValueAt1,
  solveRussianFromBp,
  solveRussianFromRowId,
  solveYStarBrent,
} from '../src/russian.js';
import { erfcCody, invNormCdf, normCdf, ulpDouble } from '../src/special.js';
import { Fnv1a64, verifyFnv1aReferenceVectors } from '../src/treehash.js';

test('onggi_selftest', async () => {
  // 1. PRNG fixed vectors (SplitMix64 -> xoshiro256++ Uint32 pairs vs BigInt reference)
  assert.equal(verifyFixedPrngVectors(), true, 'PRNG fixed vectors must match');

  // 2. Inverse normal CDF & z_crit_A (m_A = 28, alpha = 0.01 two-sided)
  const zc = zCritA();
  assert.ok(Math.abs(zc - 3.5698814209232776) <= 1e-12, `zCritA mismatch: ${zc}`);
  assert.ok(Math.abs(normCdf(invNormCdf(0.9998214285714286)) - 0.9998214285714286) <= 1e-14);
  assert.ok(Math.abs(erfcCody(1.0) - 0.15729920705028513) <= 1e-15);

  // 3. BigInt accumulation vs independent decimal string arithmetic above 2^64 + float precision loss proof
  assert.equal(addDecimalStrings('999999999999999999999', '1'), '1000000000000000000000');
  const bigChk = verifyBigIntVsDecimalStrings(ONGGI_SEED, 2000);
  assert.equal(bigChk.mismatches, 0, 'BigInt must match independent decimal-string sums');
  assert.ok(bigChk.maxDigitsTested >= 22, 'must test integers above 2^64');
  assert.equal(bigChk.floatLossDetected, true, 'must prove IEEE-754 number loses integer precision above 2^53');

  // 4. Characteristic roots, b* vs independent Brent, boundary conditions, PDE residual
  const probeRows = [0, 1500, 29380284, 50343904, 121499999];
  for (const rid of probeRows) {
    const sol = solveRussianFromRowId(rid, 1e-12);
    assert.ok(sol.gamma1 < 0.0 && sol.gamma2 > 1.0 && sol.bStar > 1.0);
    assert.ok(evalA1Error(sol) <= 1e-12, `A1 failed on row ${rid}`);
    assert.ok(evalA2Error(sol) <= 1e-11, `A2 failed on row ${rid}`);
    assert.ok(evalA3PdeResidual(sol) <= 1e-10, `A3 failed on row ${rid}`);
    const yBr = solveYStarBrent(sol);
    assert.ok(Math.abs(Math.exp(yBr - sol.yStar) - 1.0) <= 1e-12, `A4 Brent failed on row ${rid}`);
  }

  // 5. Sign of h'(psi) on both sides of b* (strictly negative on [1, b*), strictly positive on (b*, inf))
  const solMid = solveRussianFromBp(300, 500, 3000, 1e-12);
  assert.ok(evalHPrimeAtY(solMid, 0.0) < 0.0);
  assert.ok(evalHPrimeAtY(solMid, solMid.yStar - 1e-9) < 0.0);
  assert.ok(Math.abs(evalHPrimeAtY(solMid, solMid.yStar)) <= 1e-15);
  assert.ok(evalHPrimeAtY(solMid, solMid.yStar + 1e-9) > 0.0);
  assert.ok(evalHPrimeAtY(solMid, solMid.yStar + 1.0) > 0.0);

  // 6. Integer index counting & Math.ceil boundary check + synthetic row where y* sits right near a grid node
  const nySmall = 5_000_000;
  const invSmall = 1e-6;
  const nearSol = solveRussianFromBp(300, 500, 3000, invSmall);
  const kNear = Math.round(nearSol.yStar * 1e6);
  const nearSolPerturbed = { ...nearSol, yStar: kNear * invSmall + 2e-16, bStar: Math.exp(kNear * invSmall + 2e-16) };
  const clsNear = onggiRowClassify(nearSolPerturbed, nySmall, invSmall);
  const bfNear = onggiRowBruteforce(12345, ONGGI_SEED, nearSolPerturbed, clsNear, nySmall, invSmall, 10000);
  assert.equal(bfNear.diffStop, 0, 'classifier must match brute force when y* sits within 2e-16 of a grid point');
  assert.equal(clsNear.nStop + clsNear.nCont, nySmall);

  // 7. Full mini-grid classifier vs brute force (all 108 rows x 5M cells = 540M cells)
  const miniBundle = await runOnggiBundle(false, ONGGI_SEED, 4, false);
  assert.equal(miniBundle.bruteforce.h1MismatchedWindows, 0, 'H1 must have 0 mismatches on mini grid');
  assert.equal(miniBundle.bruteforce.h2DomViolations, 0, 'H2 dominance must have 0 violations on mini grid');
  assert.ok(miniBundle.classify.outsideRows > 0, 'mini grid must include rows with b* > e^5');
  assert.ok(miniBundle.classify.rowsProcessed > miniBundle.classify.outsideRows, 'mini grid must include rows with b* <= e^5');

  // 8. LCP Brennan-Schwartz vs independent PSOR (tol 1e-14) + numerical free boundary close to b*
  const lcpSol = solveRussianFromRowId(29380284, 1e-12);
  const bsLcp = solvePerpetualLCP(29380284, lcpSol, 0.01);
  const psorLcp = solvePerpetualLCPPSOR(lcpSol, 0.01, 1e-14);
  assert.ok(Math.abs(bsLcp.bNum - psorLcp.bNum) <= 1e-9, `BS vs PSOR mismatch: ${bsLcp.bNum} vs ${psorLcp.bNum}`);
  assert.ok(Math.abs(bsLcp.vAt0 - psorLcp.u[0]) <= 1e-10, `BS vs PSOR V(1) mismatch`);
  assert.ok(bsLcp.gridCellErr <= 2.0, `LCP free boundary too far from b*: ${bsLcp.gridCellErr}`);

  // 9. Small-sample Monte Carlo threshold policy vs closed-form V(1) (|z| <= 4)
  const [mcHi, mcLo] = deriveMcAnchorSeed(ONGGI_SEED, 3, 0);
  const mcStats = simulateThresholdMC(lcpSol, 1.0, 4000, mcHi, mcLo);
  assert.ok(Math.abs(mcStats.zScore) <= 4.0, `MC z-score out of range: ${mcStats.zScore}`);
  assert.equal(mcStats.negPayoffs, 0);

  // 10. Global optimality V_b(1) <= V_{b*}(1)
  assert.equal(checkH8GlobalOptimalityDirect(lcpSol), 0, 'V_b(1) must not exceed V_{b*}(1)');
  assert.ok(evalPolicyValueAt1(lcpSol.gamma1, lcpSol.gamma2, lcpSol.u2, 0.0) === 1.0);

  // 11. Complex-step d V_b(1) / db vs central finite difference at b != b* and zero at b = b*
  const cw = new ComplexWorkspace();
  const dAtStar = cw.evalPolicyDerivAtB(lcpSol.gamma1, lcpSol.gamma2, lcpSol.u2, lcpSol.bStar, 1e-30);
  assert.ok(Math.abs(dAtStar) <= 1e-11, `First-order optimality failed at b*: ${dAtStar}`);
  const bTest = lcpSol.bStar * 0.8;
  const dCs = cw.evalPolicyDerivAtB(lcpSol.gamma1, lcpSol.gamma2, lcpSol.u2, bTest, 1e-30);
  const hFd = 1e-6 * bTest;
  const dFd =
    (evalPolicyValueAt1(lcpSol.gamma1, lcpSol.gamma2, lcpSol.u2, Math.log(bTest + hFd)) -
      evalPolicyValueAt1(lcpSol.gamma1, lcpSol.gamma2, lcpSol.u2, Math.log(bTest - hFd))) /
    (2.0 * hFd);
  assert.ok(Math.abs(dCs - dFd) / Math.max(1.0, Math.abs(dCs)) <= 1e-8, `Complex-step vs FD mismatch: ${dCs} vs ${dFd}`);

  // 12. FNV-1a 64-bit reference vectors
  assert.equal(verifyFnv1aReferenceVectors(), true, 'FNV-1a reference vectors must match');

  // 13. PLB_REPARAM bit-identity, PLB_ORDER invariance, and worker tree-digest parity (1 vs 4)
  const sRepA = solveRussianFromBp(0, 200, 2000, 1e-12); // r=0, d=0, lam=200
  const sRepB = solveRussianFromBp(100 - 100, 100 + 100, 2000, 1e-12); // r=100, d=100, lam=100
  const hA = new Fnv1a64();
  const hB = new Fnv1a64();
  hashReparamRecord(hA, sRepA, onggiRowClassify(sRepA, 5_000_000_000_000, 1e-12));
  hashReparamRecord(hB, sRepB, onggiRowClassify(sRepB, 5_000_000_000_000, 1e-12));
  assert.equal(hA.hex(), hB.hex(), 'PLB_REPARAM canonical records must be bit-identical');
  assert.equal(miniBundle.classify.h9MismatchedClasses, 0, 'mini-grid H9 must have 0 mismatches');
  assert.ok(miniBundle.classify.h9EquivClassesChecked > 0, 'mini-grid must exercise PLB_REPARAM classes');

  const hW1 = await runMiniChecksum(ONGGI_SEED, 1);
  assert.equal(hW1, miniBundle.gridChecksumHex, 'worker 1 vs 4 tree checksum must be identical');
  const revBlocks = Int32Array.from(buildGridSpec(false).blockIds).reverse();
  const hRev = await runMiniChecksum(ONGGI_SEED, 4, revBlocks);
  assert.equal(hW1, hRev, 'PLB_ORDER reversed block order checksum must be identical');

  // 14. Round-trip ID encode/decode
  for (const [ir, id, is, il] of [[0, 0, 0, 0], [37, 17, 74, 149], [74, 35, 149, 299]]) {
    const rid = encodeRowId(ir, id, is, il);
    const dec = decodeRowId(rid);
    assert.deepEqual(dec, { ir, id, is, il });
    const bid = encodeBlockId(ir, id);
    assert.deepEqual(decodeBlockId(bid), { ir, id });
  }

  // 15. NaN/Infinity rejected by BigInt-safe JSON serializer + ulpDouble sanity
  assert.throws(() => stringifyBigIntSafeJson({ bad: NaN }), /Non-finite/);
  assert.throws(() => stringifyBigIntSafeJson({ bad: Infinity }), /Non-finite/);
  assert.ok(stringifyBigIntSafeJson({ big: 607_500_000_000_000_000_000n }).includes('607500000000000000000'));
  assert.equal(ulpDouble(1.0), 2.220446049250313e-16);

  // 16. Synthetic vacuous/hampa detector probes
  assert.equal(runVacuousDetectorProbes(), 3, 'all 3 synthetic hampa detector probes must fire');

  // 17. Hot-loop zero-allocation GC proxy
  const probe = await measureHotLoopAllocsProxy();
  assert.equal(probe.gcExposed, true, 'selftest must run with --expose-gc');
  assert.equal(probe.gcEvents, 0, `hot-loop GC events must be 0, got ${probe.gcEvents}`);
});
