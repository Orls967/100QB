export type OptionKind = "quanto" | "compo";
export type RegimeLabel = "-0.8" | "-0.4" | "0.0" | "0.4" | "0.8" | "FLIP";

export interface QuantoParams {
  S0: number;
  X0: number;
  Xfix: number;
  Kf: number;
  rd: number;
  rf: number;
  q: number;
  sigmaS: number;
  sigmaX: number;
  rho: number;
  T: number;
}

export interface AnalyticalPrices {
  fwdQuanto: number;
  fwdQuantoValue: number;
  fwdCompo: number;
  fwdCompoValue: number;
  quantoCall: number;
  quantoPut: number;
  compoCall: number;
  compoPut: number;
  digitalQuantoCall: number;
  digitalQuantoPut: number;
  digitalCompoCall: number;
  digitalCompoPut: number;
  sigmaC: number;
  quantoDriftAdj: number;
  parityQuantoErr: number;
  parityCompoErr: number;
}

export interface GreeksResult {
  deltaS: number;
  gammaS: number;
  vegaS: number;
  vegaX: number;
  cegaRho: number;
  theta: number;
  rhoRd: number;
}

export interface Pde2DResult {
  quantoCall: number;
  quantoPut: number;
  compoCall: number;
  compoPut: number;
}

export interface Mc2DRepResult {
  quantoCall: number;
  compoCall: number;
  digitalQuantoCall: number;
  girsanovLambdaMean: number;
  girsanovQuantoCall: number;
}

export interface HedgingStats {
  meanPnl: number;
  stdPnl: number;
  p5Pnl: number;
  p50Pnl: number;
  p95Pnl: number;
  cvar5Pnl: number;
  driftGapMean: number;
}

export interface TaskSpec {
  cellId: number;
  sigmaX: number;
  regime: RegimeLabel;
  rhoReal: number;
  rhoImp: number;
  moneyness: number;
  Kf: number;
  T: number;
  R: number;
  mcPairs: number;
  hedgePaths: number;
  hedgeSteps: number;
  seed: number;
}

export interface CellResult {
  cellId: number;
  sigmaX: number;
  regime: RegimeLabel;
  rhoReal: number;
  rhoImp: number;
  moneyness: number;
  Kf: number;
  T: number;
  fwdQuanto: number;
  fwdCompo: number;
  quantoCall: number;
  quantoPut: number;
  compoCall: number;
  compoPut: number;
  digitalQuantoCall: number;
  sigmaC: number;
  quantoDriftAdj: number;
  cegaQuanto: number;
  cegaCompo: number;
  mcQuantoMean: number;
  mcQuantoSe: number;
  mcCompoMean: number;
  mcCompoSe: number;
  mcDigitalMean: number;
  girsanovLambdaMean: number;
  girsanovLambdaSe: number;
  girsanovQuantoMean: number;
  girsanovQuantoSe: number;
  hedgeMeanPnl: number;
  hedgeSePnl: number;
  hedgeStdPnl: number;
  hedgeCvar5Pnl: number;
  hedgeDriftGapMean: number;
  repMcQuanto: number[];
  repMcCompo: number[];
  repMcDigital: number[];
  repGirsanovLambda: number[];
  repGirsanovQuanto: number[];
  repHedgePnl: number[];
  repHedgeCvar5: number[];
}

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

export interface AnchorEntry {
  id: string;
  kind: "anchor";
  title: string;
  method: "exact" | "analytic" | "independent_method";
  anchor_value: number;
  estimate: number;
  abs_error: number;
  tolerance: number;
  status: CriterionStatus;
}

export interface HypothesisEntry {
  id: string;
  title: string;
  status: CriterionStatus;
  measured: number;
  threshold: number;
  se?: number;
  t_stat?: number;
  cohen_d?: number;
}

export interface CriterionEntry {
  id: string;
  title: string;
  status: CriterionStatus;
  measured: string;
  threshold: string;
  kind?: "anchor";
  method?: "exact" | "analytic" | "independent_method";
  anchor_value?: number;
  estimate?: number;
  abs_error?: number;
  tolerance?: number;
  se?: number;
  se_floor?: number;
  t_stat?: number;
  cohen_d?: number;
}
