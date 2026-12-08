## Buku Arsip (data)

Bangun lapisan data JSON dan salinan SVG aman dari root repo:

```bash
.venv/bin/python scripts/build_book_data.py --out site/public/data
.venv/bin/python scripts/build_book_data.py --out site/public/data --check
```

- **Keluaran**: `site/public/data/index.json`, `site/public/data/sessions/<id>.json`, dan `site/public/fig/<id>/{1,2}.svg`.
- **Tidak dilacak git**: `site/public/data/` dan `site/public/fig/` ada di `.gitignore` dan dibangkitkan ulang saat build.
- **Menambah sesi baru**: tambahkan entri `<id>` (`title_en`, `summary_id`, `summary_en`) ke `site/content/summaries.json`, lalu jalankan `--check`.
- **Aturan ringkasan**:
  - Sumber hanya dokumen penjelasan sesi, `SPEC.md`, dan `meta.json`; tanpa klaim dunia nyata.
  - Panjang 2–4 kalimat, 180–520 karakter per bahasa; `summary_en` terjemahan setara `summary_id`.
  - Isi wajib: apa yang dimodelkan/dihitung, mekanisme atau metode inti, dan satu pembeda dari sesi lain.
  - Dilarang: angka hasil (persen, skor kriteria, runtime, hasil hipotesis), tanda seru/tanya, emoji, serta kata klise (`menarik`, `revolusioner`, `canggih`, `inovatif`, `komprehensif`, `holistik`, `sinergi`, `fascinating`, `cutting-edge`, `revolutionary`, `innovative`, `comprehensive`, `holistic`, `synergy`, `leverage`, `delve`, `tapestry`, `landscape`, `seamless`, `robust`, `powerful`).

## Situs (tahap 2)

Prasyarat: **Node 20+**. Jalankan dari folder `site/`:

```bash
npm ci
npm run data
npm run dev
npm run build
npm run preview
npm test
```

- **Rute hash (ID/EN):** `#/`, `#/{lang}`, `#/{lang}/{book}`, `#/{lang}/{book}/contents`, `#/{lang}/{book}/{day}/{session}`, `#/{lang}/{book}/index`, `#/{lang}/{book}/stats`, `#/{lang}/search?q=...`.
- **Kontrak DOM (tahap 3):** `<body data-book="quant|sim|none" data-view="...">`, `.skip-link`, `header.topbar`, `main#main`, `.shelf > a.shelf-book`, dan `.book[data-book] > .spread[data-page-left][data-page-right] > article.page.page-left + article.page.page-right`. Perpindahan halaman selalu lewat `navigate()` dan hook `transition()` di `src/main.ts` dengan mengganti isi `.spread`.
- **Keamanan DOM:** dilarang `innerHTML`, `outerHTML`, `insertAdjacentHTML`, `document.write`, `eval`, dan `new Function`; semua teks memakai `textContent`/`createTextNode`, gambar wajib `<img src>` cocok `^fig/\d{3}[a-z]+/\d+\.svg$`.
