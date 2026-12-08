import type { CriteriaStatus, HypothesisStatus } from "../types";

export interface Messages {
  readonly siteTitle: string;
  readonly skipToContent: string;
  readonly nav: {
    readonly shelf: string;
    readonly contents: string;
    readonly index: string;
    readonly stats: string;
    readonly search: string;
    readonly switchBook: string;
    readonly prev: string;
    readonly next: string;
    readonly backToShelf: string;
    readonly backToContents: string;
    readonly openBook: string;
  };
  readonly books: {
    readonly quant: string;
    readonly sim: string;
    readonly quantShort: string;
    readonly simShort: string;
  };
  readonly shelf: {
    readonly heading: string;
    readonly searchPlaceholder: string;
    readonly searchSubmit: string;
    readonly sessionsUnit: string;
    readonly dayRangeLabel: string;
    readonly uniqueSessions: string;
    readonly readmeEntries: string;
    readonly targetLabel: string;
  };
  readonly cover: {
    readonly totalSessions: string;
    readonly languagesHeading: string;
    readonly languageCol: string;
    readonly countCol: string;
  };
  readonly toc: {
    readonly heading: string;
    readonly dayPrefix: string;
    readonly jumpToDay: string;
    readonly incompleteLabel: string;
    readonly pagePrefix: string;
  };
  readonly session: {
    readonly idLabel: string;
    readonly conceptLabel: string;
    readonly languageLabel: string;
    readonly dateLabel: string;
    readonly readmeNoLabel: string;
    readonly summaryHeading: string;
    readonly summaryMissing: string;
    readonly enNotAvailable: string;
    readonly criteriaHeading: string;
    readonly criteriaEmpty: string;
    readonly hypothesesHeading: string;
    readonly codeCol: string;
    readonly nameCol: string;
    readonly statusCol: string;
    readonly runHeading: string;
    readonly completedLabel: string;
    readonly runtimeLabel: string;
    readonly scenariosLabel: string;
    readonly yes: string;
    readonly no: string;
    readonly unknownVal: string;
    readonly anchorsHeading: string;
    readonly anchorNameCol: string;
    readonly anchorValueCol: string;
    readonly anchorsEmpty: string;
    readonly figuresHeading: string;
    readonly figureAltPrefix: string;
    readonly figureAltSession: string;
    readonly linksHeading: string;
    readonly projectLink: string;
    readonly docLink: string;
    readonly warningsHeading: string;
    readonly pageLeftLabel: string;
    readonly pageRightLabel: string;
  };
  readonly glossary: {
    readonly heading: string;
    readonly emptyLetter: string;
  };
  readonly stats: {
    readonly heading: string;
    readonly loading: string;
    readonly byLanguage: string;
    readonly byDay: string;
    readonly completeness: string;
    readonly criteriaTotals: string;
    readonly completeLabel: string;
    readonly incompleteLabel: string;
    readonly labelCol: string;
    readonly countCol: string;
    readonly shareCol: string;
  };
  readonly search: {
    readonly heading: string;
    readonly placeholder: string;
    readonly promptEmpty: string;
    readonly noResults: string;
    readonly resultsCount: string;
    readonly limitNote: string;
  };
  readonly notfound: {
    readonly heading: string;
    readonly message: string;
    readonly loadErrorHeading: string;
    readonly loadErrorMessage: string;
  };
  readonly criteriaStatus: Readonly<Record<CriteriaStatus, string>>;
  readonly hypothesisStatus: Readonly<Record<HypothesisStatus, string>>;
}

export const idMessages: Messages = {
  siteTitle: "Buku Arsip 100QB",
  skipToContent: "Lompat ke konten utama",
  nav: {
    shelf: "Rak",
    contents: "Daftar Isi",
    index: "Indeks A-Z",
    stats: "Statistik",
    search: "Cari",
    switchBook: "Ganti Buku",
    prev: "Sebelumnya",
    next: "Berikutnya",
    backToShelf: "Kembali ke Rak",
    backToContents: "Daftar Isi",
    openBook: "Buka Buku",
  },
  books: {
    quant: "Buku Quant",
    sim: "Buku Sim",
    quantShort: "Quant",
    simShort: "Sim",
  },
  shelf: {
    heading: "Rak Buku Arsip 100QB",
    searchPlaceholder: "Cari nama, judul, id, bahasa, kode konsep...",
    searchSubmit: "Cari",
    sessionsUnit: "sesi",
    dayRangeLabel: "Hari",
    uniqueSessions: "sesi unik",
    readmeEntries: "entri README",
    targetLabel: "target",
  },
  cover: {
    totalSessions: "Jumlah sesi",
    languagesHeading: "Sebaran Bahasa",
    languageCol: "Bahasa",
    countCol: "Jumlah",
  },
  toc: {
    heading: "Daftar Isi",
    dayPrefix: "Hari",
    jumpToDay: "Lompat ke hari",
    incompleteLabel: "data belum lengkap",
    pagePrefix: "hal.",
  },
  session: {
    idLabel: "ID",
    conceptLabel: "Kode Konsep",
    languageLabel: "Bahasa",
    dateLabel: "Tanggal",
    readmeNoLabel: "No. README",
    summaryHeading: "Ringkasan",
    summaryMissing: "Ringkasan belum tersedia.",
    enNotAvailable: "Versi EN belum tersedia",
    criteriaHeading: "Kriteria",
    criteriaEmpty: "Tidak ada data kriteria",
    hypothesesHeading: "Hipotesis",
    codeCol: "Kode",
    nameCol: "Nama",
    statusCol: "Status",
    runHeading: "Eksekusi",
    completedLabel: "Selesai",
    runtimeLabel: "Waktu jalan",
    scenariosLabel: "Skenario",
    yes: "Ya",
    no: "Tidak",
    unknownVal: "Tidak diketahui",
    anchorsHeading: "Jangkar Quant",
    anchorNameCol: "Jangkar",
    anchorValueCol: "Nilai",
    anchorsEmpty: "Tidak ada data jangkar.",
    figuresHeading: "Grafik",
    figureAltPrefix: "Grafik",
    figureAltSession: "sesi",
    linksHeading: "Tautan Repositori",
    projectLink: "Folder Proyek",
    docLink: "Dokumen Penjelasan",
    warningsHeading: "Catatan data",
    pageLeftLabel: "Halaman",
    pageRightLabel: "Halaman",
  },
  glossary: {
    heading: "Indeks A-Z",
    emptyLetter: "Tidak ada entri untuk huruf ini.",
  },
  stats: {
    heading: "Statistik Buku",
    loading: "Memuat data sesi...",
    byLanguage: "Per Bahasa",
    byDay: "Per Hari",
    completeness: "Kelengkapan Data",
    criteriaTotals: "Total Status Kriteria",
    completeLabel: "Lengkap",
    incompleteLabel: "Belum lengkap",
    labelCol: "Kategori",
    countCol: "Jumlah",
    shareCol: "Proporsi",
  },
  search: {
    heading: "Pencarian",
    placeholder: "Ketik nama, judul, id, bahasa, atau kode konsep...",
    promptEmpty: "Masukkan kata kunci untuk mencari di kedua buku.",
    noResults: "Tidak ada hasil yang cocok.",
    resultsCount: "hasil ditemukan",
    limitNote: "Menampilkan paling banyak 50 hasil teratas.",
  },
  notfound: {
    heading: "Halaman Tidak Ditemukan",
    message: "Rute atau sesi yang diminta tidak ada di arsip ini.",
    loadErrorHeading: "Gagal Memuat Data",
    loadErrorMessage: "Berkas data arsip tidak dapat dibaca saat ini.",
  },
  criteriaStatus: {
    tercapai: "Tercapai",
    sebagian: "Sebagian",
    gagal: "Gagal",
    hampa: "Hampa",
    unknown: "Tidak diketahui",
  },
  hypothesisStatus: {
    didukung: "Didukung",
    terbantah: "Terbantah",
    tidak_teruji: "Tidak teruji",
    unknown: "Tidak diketahui",
  },
};
