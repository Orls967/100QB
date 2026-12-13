// Adaptive Gauss-Kronrod G7-K15 quadrature using preallocated stack arrays (zero heap allocs).

const XG0 = 0.0;
const XG1 = 0.4058451513773972;
const XG2 = 0.7415311855993945;
const XG3 = 0.9491079123427585;

const WG0 = 0.4179591836734694;
const WG1 = 0.3818300505051189;
const WG2 = 0.2797053914892766;
const WG3 = 0.1294849661688697;

const XK1 = 0.2077849550078985;
const XK2 = XG1;
const XK3 = 0.5860872354676911;
const XK4 = XG2;
const XK5 = 0.8648644233597691;
const XK6 = XG3;
const XK7 = 0.9914553711208126;

const WK0 = 0.2094821410847278;
const WK1 = 0.2044329400752989;
const WK2 = 0.1903505780647854;
const WK3 = 0.1690047266392679;
const WK4 = 0.1406532597155259;
const WK5 = 0.1047900103222502;
const WK6 = 0.06309209262997855;
const WK7 = 0.02293532201052922;

const MAX_STACK = 256;
const stackLo = new Float64Array(MAX_STACK);
const stackHi = new Float64Array(MAX_STACK);
const stackDepth = new Int32Array(MAX_STACK);

export function adaptGK15(
  f: (x: number) => number,
  a: number,
  b: number,
  rtol = 1e-14,
  atol = 1e-300,
  maxDepth = 18
): number {
  if (!(b > a)) return 0.0;
  let sp = 0;
  stackLo[0] = a;
  stackHi[0] = b;
  stackDepth[0] = 0;
  sp = 1;
  let total = 0.0;

  while (sp > 0) {
    sp--;
    const lo = stackLo[sp];
    const hi = stackHi[sp];
    const d = stackDepth[sp];
    const mid = 0.5 * (lo + hi);
    const half = 0.5 * (hi - lo);

    const f0 = f(mid);
    const f1 = f(mid - half * XK1) + f(mid + half * XK1);
    const f2 = f(mid - half * XK2) + f(mid + half * XK2);
    const f3 = f(mid - half * XK3) + f(mid + half * XK3);
    const f4 = f(mid - half * XK4) + f(mid + half * XK4);
    const f5 = f(mid - half * XK5) + f(mid + half * XK5);
    const f6 = f(mid - half * XK6) + f(mid + half * XK6);
    const f7 = f(mid - half * XK7) + f(mid + half * XK7);

    const ik = (WK0 * f0 + WK1 * f1 + WK2 * f2 + WK3 * f3 + WK4 * f4 + WK5 * f5 + WK6 * f6 + WK7 * f7) * half;
    const ig = (WG0 * f0 + WG1 * f2 + WG2 * f4 + WG3 * f6) * half;
    const err = Math.abs(ik - ig);

    if (
      err <= atol ||
      err <= rtol * Math.abs(ik) ||
      d >= maxDepth ||
      sp + 2 >= MAX_STACK ||
      hi - lo <= 1e-15 * Math.max(1.0, Math.abs(lo), Math.abs(hi))
    ) {
      total += ik;
    } else {
      stackLo[sp] = mid;
      stackHi[sp] = hi;
      stackDepth[sp] = d + 1;
      sp++;
      stackLo[sp] = lo;
      stackHi[sp] = mid;
      stackDepth[sp] = d + 1;
      sp++;
    }
  }
  return total;
}

void XG0;
