export type Lang = "id" | "en";
export type BookId = "quant" | "sim";

export type CriteriaStatus =
  | "tercapai"
  | "sebagian"
  | "gagal"
  | "hampa"
  | "unknown";

export type HypothesisStatus =
  | "didukung"
  | "terbantah"
  | "tidak_teruji"
  | "unknown";

export interface BilingualText {
  readonly id: string;
  readonly en: string | null;
}

export interface BilingualSummary {
  readonly id: string | null;
  readonly en: string | null;
}

export interface SessionRef {
  readonly id: string;
  readonly day: number;
  readonly session: string;
  readonly readme_no: number;
  readonly name: string;
  readonly title: BilingualText;
  readonly language: string;
  readonly date: string | null;
  readonly complete: boolean;
}

export interface DayGroup {
  readonly day: number;
  readonly sessions: readonly SessionRef[];
}

export interface GlossaryItem {
  readonly term: string;
  readonly book: BookId;
  readonly id: string;
}

export interface IndexCounts {
  readonly total: number;
  readonly quant: number;
  readonly sim: number;
  readonly target: number;
  readonly readme_entries: number;
}

export interface BookIndex {
  readonly schema_version: 1;
  readonly source_commit: string | null;
  readonly repo_url: string;
  readonly counts: IndexCounts;
  readonly books: {
    readonly quant: { readonly days: readonly DayGroup[] };
    readonly sim: { readonly days: readonly DayGroup[] };
  };
  readonly glossary: readonly GlossaryItem[];
  readonly languages: Readonly<Record<string, number>>;
}

export interface CriterionItem {
  readonly code: string;
  readonly name: string;
  readonly status: CriteriaStatus;
  readonly status_raw: string;
}

export type CriteriaSummary = Readonly<Record<CriteriaStatus, number>>;

export interface HypothesisItem {
  readonly code: string;
  readonly name: string;
  readonly status: HypothesisStatus;
  readonly status_raw: string;
}

export interface QuantAnchor {
  readonly name: string;
  readonly value: number;
}

export interface FigureRef {
  readonly file: string;
  readonly source: string;
}

export interface SessionDetail {
  readonly schema_version: 1;
  readonly id: string;
  readonly book: BookId;
  readonly day: number;
  readonly session: string;
  readonly readme_no: number;
  readonly name: string;
  readonly title: BilingualText;
  readonly summary: BilingualSummary;
  readonly language: string;
  readonly date: string | null;
  readonly concept_code: string | null;
  readonly paths: {
    readonly project: string | null;
    readonly doc: string | null;
    readonly results: string | null;
  };
  readonly urls: {
    readonly project: string | null;
    readonly doc: string | null;
  };
  readonly run: {
    readonly completed: boolean | null;
    readonly runtime_seconds: number | null;
    readonly scenarios: number | null;
  };
  readonly criteria: readonly CriterionItem[];
  readonly criteria_summary: CriteriaSummary;
  readonly hypotheses: readonly HypothesisItem[];
  readonly quant?: { readonly anchors: readonly QuantAnchor[] };
  readonly figures: readonly FigureRef[];
  readonly warnings: readonly string[];
}
