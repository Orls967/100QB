// Single QNT-11 evaluation function and QNT-14 vacuousness detector.

export type CriterionStatus =
  | "tercapai"
  | "sebagian"
  | "belum tercapai"
  | "hampa"
  | "belum diketahui";

export interface VacuousFlag {
  criterion: string;
  trigger: string;
}

export function checkVacuous(
  se: number,
  seFloor: number,
  tStat: number,
  cohenD: number
): { vacuous: boolean; trigger: string } {
  if (se < seFloor) {
    return { vacuous: true, trigger: `se=${se.toExponential(3)} < se_floor=${seFloor.toExponential(3)}` };
  }
  if (Math.abs(tStat) > 1e3) {
    return { vacuous: true, trigger: `|t_stat|=${Math.abs(tStat).toExponential(3)} > 1e3` };
  }
  if (Math.abs(cohenD) > 50.0) {
    return { vacuous: true, trigger: `|cohen_d|=${Math.abs(cohenD).toExponential(3)} > 50` };
  }
  return { vacuous: false, trigger: "" };
}

export function evaluateCriterion(
  measured: number,
  threshold: number,
  cmp: "le" | "ge" | "eq" | "range" = "le",
  opts: { hiThreshold?: number; partialOk?: boolean; isVacuous?: boolean } = {}
): CriterionStatus {
  if (Number.isNaN(measured) || Number.isNaN(threshold)) return "belum diketahui";
  if (opts.isVacuous) return "hampa";

  let passed = false;
  if (cmp === "le") passed = measured <= threshold;
  else if (cmp === "ge") passed = measured >= threshold;
  else if (cmp === "eq") passed = measured === threshold;
  else if (cmp === "range") {
    if (opts.hiThreshold === undefined || Number.isNaN(opts.hiThreshold)) return "belum diketahui";
    passed = measured >= threshold && measured <= opts.hiThreshold;
  } else {
    return "belum diketahui";
  }

  if (passed) return "tercapai";
  if (opts.partialOk) return "sebagian";
  return "belum tercapai";
}

export function summarizeCriteria(
  criteria: Array<{ status: CriterionStatus }>
): Record<string, number> {
  const s = {
    total: criteria.length,
    tercapai: 0,
    sebagian: 0,
    belum_tercapai: 0,
    hampa: 0,
    belum_diketahui: 0,
  };
  for (const c of criteria) {
    if (c.status === "tercapai") s.tercapai++;
    else if (c.status === "sebagian") s.sebagian++;
    else if (c.status === "belum tercapai") s.belum_tercapai++;
    else if (c.status === "hampa") s.hampa++;
    else s.belum_diketahui++;
  }
  return s;
}
