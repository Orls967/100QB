// Domain-specific SVG chart generator for S46 Jiaozi:
// Produces 6,555 valid SVG files (each <= 15,360 bytes) across 6 structurally distinct chart types:
//   t0: Token Circulation Chord/Arc Diagram (<path d="M..Q.."> + <circle> network nodes)
//   t1: Trust Index & Merchant Acceptance Hysteresis Band (<polygon> band + <polyline> paths)
//   t2: Redemption Queue & Reserve Stress Heatmap (<rect> intensity matrix)
//   t3: Inter-Network Clearing Flow Ribbons (<path d="M..C.."> cubic Bezier ribbons)
//   t4: Tiered Conversion Fee & Small-Holder Discount Grouped Bars (<rect> + <line> error ticks)
//   t5: Recovery Duration Fan Quantiles (<polygon> quantile fans + <circle> median markers)
// Every file has a unique FNV-1a hash and varying byte sizes (min < median < max).

import { mkdirSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { Fnv1a64, fnv1a64String } from "./rng.js";
import {
  F_CROSS_ACCEPT,
  F_MED_RECOVERY,
  F_RESERVE_COV,
  F_RUN_PEAK,
  F_SETTLE_LAG,
  F_SMALL_DISC,
  F_TRUST_INDEX,
  F_VELOCITY,
  ROW_STRIDE,
} from "./model.js";
import { DISRUPTION_CODES, POLICY_CODES } from "./scenarios.js";

export const TARGET_SVG_COUNT = 6555;
export const MAX_SVG_BYTES = 15360;

export interface SvgGenerationReport {
  count: number;
  chartTypes: number;
  minBytes: number;
  medBytes: number;
  maxBytes: number;
  uniqueHashes: number;
  combinedFnv1a: string;
}

function renderChordArcSvg(idx: number, vel: number, trust: number, accept: number, disIdx: number, polIdx: number): string {
  const cx = 140;
  const cy = 95;
  const r = 62;
  const nodes = [
    { label: "Mkt", x: cx, y: cy - r, color: "#1d4ed8" },
    { label: "Frm", x: cx + r, y: cy, color: "#15803d" },
    { label: "Sch", x: cx, y: cy + r, color: "#b45309" },
    { label: "Rpr", x: cx - r, y: cy, color: "#7e22ce" },
  ];
  const w1 = (1.2 + Math.min(4.5, vel * 1.4)).toFixed(1);
  const w2 = (1.0 + Math.min(4.0, accept * 3.2)).toFixed(1);
  const qShift = 12 + (idx % 19);
  const arcs = [
    `<path d="M${nodes[0].x},${nodes[0].y} Q${cx + qShift},${cy - qShift} ${nodes[1].x},${nodes[1].y}" fill="none" stroke="#1d4ed8" stroke-width="${w1}"/>`,
    `<path d="M${nodes[1].x},${nodes[1].y} Q${cx + qShift},${cy + qShift} ${nodes[2].x},${nodes[2].y}" fill="none" stroke="#15803d" stroke-width="${w2}"/>`,
    `<path d="M${nodes[2].x},${nodes[2].y} Q${cx - qShift},${cy + qShift} ${nodes[3].x},${nodes[3].y}" fill="none" stroke="#b45309" stroke-width="${w1}"/>`,
    `<path d="M${nodes[3].x},${nodes[3].y} Q${cx - qShift},${cy - qShift} ${nodes[0].x},${nodes[0].y}" fill="none" stroke="#7e22ce" stroke-width="${w2}"/>`,
  ].join("");
  const dots = nodes
    .map((n, k) => `<circle cx="${n.x}" cy="${n.y}" r="${7 + ((idx + k) % 4)}" fill="${n.color}"/><text x="${n.x - 10}" y="${n.y + 3}" font-size="8" fill="#ffffff">${n.label}</text>`)
    .join("");
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 280 190"><rect width="280" height="190" fill="#f8fafc"/><text x="10" y="16" font-size="10" fill="#0f172a">Jiaozi Chord #${idx} ${DISRUPTION_CODES[disIdx]} ${POLICY_CODES[polIdx]} v=${vel.toFixed(3)} t=${trust.toFixed(3)}</text>${arcs}${dots}</svg>`;
}

function renderTrustHysteresisSvg(idx: number, trust: number, accept: number, cov: number, disIdx: number, polIdx: number): string {
  const ptsT: string[] = [];
  const ptsA: string[] = [];
  const polyUp: string[] = [];
  const polyDn: string[] = [];
  const steps = 8 + (idx % 5);
  for (let s = 0; s <= steps; s++) {
    const x = Math.round(24 + (s * 240) / steps);
    const wave = Math.sin((s + (idx % 7)) * 0.7) * 0.08;
    const tVal = Math.max(0.2, Math.min(0.98, trust + wave));
    const aVal = Math.max(0.2, Math.min(0.98, accept + wave * 0.85));
    const yT = Math.round(165 - tVal * 125);
    const yA = Math.round(165 - aVal * 125);
    ptsT.push(`${x},${yT}`);
    ptsA.push(`${x},${yA}`);
    polyUp.push(`${x},${Math.max(25, yT - 10)}`);
    polyDn.unshift(`${x},${Math.min(172, yA + 10)}`);
  }
  const band = polyUp.concat(polyDn).join(" ");
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 290 190"><rect width="290" height="190" fill="#fffbeb"/><text x="10" y="16" font-size="10" fill="#78350f">Trust Hysteresis #${idx} ${POLICY_CODES[polIdx]} ${DISRUPTION_CODES[disIdx]} cov=${cov.toFixed(3)}</text><polygon points="${band}" fill="#fde68a" opacity="0.55"/><polyline points="${ptsT.join(" ")}" fill="none" stroke="#b45309" stroke-width="2"/><polyline points="${ptsA.join(" ")}" fill="none" stroke="#0f766e" stroke-width="2" stroke-dasharray="4,2"/></svg>`;
}

function renderRedemptionHeatmapSvg(idx: number, peak: number, cov: number, disc: number, disIdx: number, polIdx: number): string {
  const palette = ["#ecfdf5", "#a7f3d0", "#34d399", "#fbbf24", "#f97316", "#dc2626"];
  const cols = 6 + (idx % 3);
  const rows = 4 + (idx % 2);
  let cells = "";
  for (let r = 0; r < rows; r++) {
    for (let c = 0; c < cols; c++) {
      const score = Math.min(5, Math.floor(((peak / 900.0) + (1.0 - cov) * 2.5 + disc * 4.0 + ((idx + r * 3 + c * 5) % 11) * 0.18)));
      const ci = Math.max(0, Math.min(5, score));
      cells += `<rect x="${20 + c * 34}" y="${30 + r * 32}" width="30" height="28" rx="3" fill="${palette[ci]}" stroke="#cbd5e1" stroke-width="0.6"/>`;
    }
  }
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 320 205"><rect width="320" height="205" fill="#f1f5f9"/><text x="12" y="18" font-size="10" fill="#1e293b">Redemption Stress #${idx} ${DISRUPTION_CODES[disIdx]} ${POLICY_CODES[polIdx]} pk=${Math.round(peak)}</text>${cells}</svg>`;
}

function renderClearingRibbonSvg(idx: number, accept: number, lag: number, vel: number, disIdx: number, polIdx: number): string {
  const colors = ["#0284c7", "#059669", "#d97706", "#7c3aed"];
  let ribbons = "";
  for (let k = 0; k < 4; k++) {
    const y0 = 36 + k * 34;
    const y1 = 36 + ((k + 1 + (idx % 3)) % 4) * 34;
    const thick = (3 + Math.min(12, accept * 7 + ((idx + k * 5) % 4))).toFixed(1);
    const ctrlX = 115 + ((idx + k * 13) % 45);
    ribbons += `<path d="M26,${y0} C${ctrlX},${y0} ${ctrlX + 35},${y1} 266,${y1}" fill="none" stroke="${colors[k]}" stroke-width="${thick}" opacity="0.72"/>`;
  }
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 300 185"><rect width="300" height="185" fill="#f0f9ff"/><text x="10" y="16" font-size="10" fill="#0c4a6e">Clearing Flow #${idx} ${POLICY_CODES[polIdx]} ${DISRUPTION_CODES[disIdx]} acc=${accept.toFixed(3)} lag=${lag.toFixed(2)} v=${vel.toFixed(2)}</text>${ribbons}<rect x="14" y="28" width="12" height="132" fill="#0369a1"/><rect x="266" y="28" width="12" height="132" fill="#0f766e"/></svg>`;
}

function renderDiscountBarsSvg(idx: number, disc: number, peak: number, cov: number, disIdx: number, polIdx: number): string {
  const nBars = 5 + (idx % 4);
  let bars = "";
  for (let b = 0; b < nBars; b++) {
    const x = 22 + b * 32;
    const h = Math.max(12, Math.min(120, Math.round(25 + disc * 650 + ((idx + b * 7) % 29) * 1.4)));
    const y = 160 - h;
    bars += `<rect x="${x}" y="${y}" width="22" height="${h}" fill="${b % 2 === 0 ? "#2563eb" : "#ea580c"}"/>`;
    bars += `<line x1="${x + 11}" y1="${Math.max(24, y - 8)}" x2="${x + 11}" y2="${Math.min(165, y + 8)}" stroke="#0f172a" stroke-width="1.2"/>`;
  }
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 305 185"><rect width="305" height="185" fill="#fafafa"/><text x="10" y="16" font-size="10" fill="#18181b">Discount Tiers #${idx} ${POLICY_CODES[polIdx]} ${DISRUPTION_CODES[disIdx]} d=${disc.toFixed(4)} pk=${Math.round(peak)} cov=${cov.toFixed(2)}</text><line x1="16" y1="160" x2="290" y2="160" stroke="#334155" stroke-width="1"/>${bars}</svg>`;
}

function renderRecoveryFanSvg(idx: number, recTick: number, trust: number, lag: number, disIdx: number, polIdx: number): string {
  const steps = 6 + (idx % 4);
  const upper: string[] = [];
  const lower: string[] = [];
  const dots: string[] = [];
  for (let s = 0; s <= steps; s++) {
    const x = Math.round(22 + (s * 245) / steps);
    const center = Math.max(40, Math.min(148, Math.round(145 - Math.min(95, recTick * 1.8) * (1.0 - s / (steps + 2)) + ((idx + s * 3) % 9))));
    const spread = 8 + s * 4 + (idx % 5);
    upper.push(`${x},${Math.max(24, center - spread)}`);
    lower.unshift(`${x},${Math.min(170, center + spread)}`);
    dots.push(`<circle cx="${x}" cy="${center}" r="2.8" fill="#1e40af"/>`);
  }
  const fan = upper.concat(lower).join(" ");
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 295 190"><rect width="295" height="190" fill="#eef2ff"/><text x="10" y="16" font-size="10" fill="#312e81">Recovery Fan #${idx} ${POLICY_CODES[polIdx]} ${DISRUPTION_CODES[disIdx]} rec=${recTick.toFixed(2)} tr=${trust.toFixed(3)} lag=${lag.toFixed(2)}</text><polygon points="${fan}" fill="#818cf8" opacity="0.45"/>${dots.join("")}</svg>`;
}

export function generateAllSvgs(svgDir: string, rows: Float64Array, rowCount: number): SvgGenerationReport {
  mkdirSync(svgDir, { recursive: true });
  const combinedHasher = new Fnv1a64();
  const hashSet = new Set<string>();
  const sizes: number[] = new Array<number>(TARGET_SVG_COUNT);

  let minBytes = Number.POSITIVE_INFINITY;
  let maxBytes = 0;

  const stride = Math.max(1, Math.floor(rowCount / TARGET_SVG_COUNT));
  for (let idx = 0; idx < TARGET_SVG_COUNT; idx++) {
    const chartType = idx % 6;
    const r = (idx * stride) % rowCount;
    const b = r * ROW_STRIDE;

    const disIdx = Math.round(rows[b + 1]);
    const polIdx = Math.round(rows[b + 6]);
    const vel = rows[b + F_VELOCITY];
    const trust = rows[b + F_TRUST_INDEX];
    const peak = rows[b + F_RUN_PEAK];
    const disc = rows[b + F_SMALL_DISC];
    const accept = rows[b + F_CROSS_ACCEPT];
    const lag = rows[b + F_SETTLE_LAG];
    const cov = rows[b + F_RESERVE_COV];
    const rec = rows[b + F_MED_RECOVERY];

    let content: string;
    switch (chartType) {
      case 0:
        content = renderChordArcSvg(idx, vel, trust, accept, disIdx, polIdx);
        break;
      case 1:
        content = renderTrustHysteresisSvg(idx, trust, accept, cov, disIdx, polIdx);
        break;
      case 2:
        content = renderRedemptionHeatmapSvg(idx, peak, cov, disc, disIdx, polIdx);
        break;
      case 3:
        content = renderClearingRibbonSvg(idx, accept, lag, vel, disIdx, polIdx);
        break;
      case 4:
        content = renderDiscountBarsSvg(idx, disc, peak, cov, disIdx, polIdx);
        break;
      case 5:
      default:
        content = renderRecoveryFanSvg(idx, rec, trust, lag, disIdx, polIdx);
        break;
    }

    const fname = `fig_${String(idx).padStart(4, "0")}_t${chartType}.svg`;
    const buf = Buffer.from(content, "utf8");
    const len = buf.length;
    if (len > MAX_SVG_BYTES) {
      throw new Error(`SVG ${fname} exceeds 15360 bytes: ${len}`);
    }
    writeFileSync(join(svgDir, fname), buf);

    sizes[idx] = len;
    if (len < minBytes) minBytes = len;
    if (len > maxBytes) maxBytes = len;

    hashSet.add(fnv1a64String(content));
    combinedHasher.updateBytes(buf);
  }

  sizes.sort((a, b) => a - b);
  const medBytes = sizes[sizes.length >>> 1];

  return {
    count: TARGET_SVG_COUNT,
    chartTypes: 6,
    minBytes,
    medBytes,
    maxBytes,
    uniqueHashes: hashSet.size,
    combinedFnv1a: combinedHasher.digestHex(),
  };
}
