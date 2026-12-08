export interface CheckDistResult {
  readonly errors: string[];
  readonly checkedSessions: number;
  readonly checkedFigures: number;
}

export function checkDist(distDir: string): CheckDistResult;
