export const NS_LAMBDA = 0.6;

export interface CurveParams {
  beta0: number;
  beta1: number;
  beta2: number;
}

export function nsLoadingF(t: number, lam: number = NS_LAMBDA): number {
  const lt = lam * t;
  if (Math.abs(lt) < 1e-6) {
    return 1.0 - 0.5 * lt + (lt * lt) / 6.0 - (lt * lt * lt) / 24.0;
  }
  return (1.0 - Math.exp(-lt)) / lt;
}

export function nsLoadingH(t: number, lam: number = NS_LAMBDA): number {
  const lt = lam * t;
  if (Math.abs(lt) < 1e-6) {
    return 0.5 * lt - (lt * lt) / 3.0 + (lt * lt * lt) / 8.0;
  }
  return nsLoadingF(t, lam) - Math.exp(-lt);
}

export function nsSpotRate(t: number, p: CurveParams, lam: number = NS_LAMBDA): number {
  return p.beta0 + p.beta1 * nsLoadingF(t, lam) + p.beta2 * nsLoadingH(t, lam);
}

export function nsForwardAnalytic(t: number, p: CurveParams, lam: number = NS_LAMBDA): number {
  const e = Math.exp(-lam * t);
  return p.beta0 + p.beta1 * e + p.beta2 * lam * t * e;
}

export function nsSpotFromForwardQuad(t: number, p: CurveParams, steps: number = 400): number {
  if (t <= 0) return p.beta0 + p.beta1;
  const h = t / steps;
  let sum = 0.0;
  for (let i = 0; i <= steps; i++) {
    const w = i === 0 || i === steps ? 1 : i % 2 === 1 ? 4 : 2;
    sum += w * nsForwardAnalytic(i * h, p);
  }
  return (sum * h) / (3.0 * t);
}

export function nsShockAt(t: number, db0: number, db1: number, db2: number, lam: number = NS_LAMBDA): number {
  return db0 + db1 * nsLoadingF(t, lam) + db2 * nsLoadingH(t, lam);
}
