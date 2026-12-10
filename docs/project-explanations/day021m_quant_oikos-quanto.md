# Penjelasan Proyek Day 021m — Oikos (Q11: Penyesuaian Quanto dan Compo Lintas Mata Uang — Skala 3×)

## 1. Identitas dan Ringkasan Proyek

- **Kode & Nama:** `day021m` — **Oikos** (`projects/typescript/day021m_oikos_quanto/`)
- **Jenis & Konsep:** Quant Penuh Skala **3×** (`day021l` $\to$ `day021m`: `108` sel $\times$ `R = 96` replikasi = `10.368` sel-replikasi; `logic_lines_total = 3.019`, `non_catalog = 3.015`; `8` jangkar; `10` hipotesis), **Q11** (*Penyesuaian quanto dan compo — tanda korelasi, drift kuanto, PDE 2D ADI, Girsanov MC, dan dynamic hedging*)
- **Bahasa & Standar:** TypeScript (`ES2022`, Node `v24`, `0` runtime dependencies), standar `8c9a0e68c766f9c1c646c40e3fafead95932770ab4249e54e3b4ca4a54f96499` (`UMM-01..12`, `QNT-01..17`, `TS-01..07`)
- **Pertanyaan Tunggal:** *Bagaimana tanda korelasi $\rho = \text{Corr}(dW_S, dW_X)$ menentukan arah berlawanan antara penyesuaian drift quanto ($-\rho \sigma_S \sigma_X$) dan volatilitas komposit compo ($\sigma_C = \sqrt{\sigma_S^2 + \sigma_X^2 + 2\rho\sigma_S\sigma_X}$), apakah rumus tertutup quanto/compo konsisten dengan solver PDE 2D ADI dan simulasi Monte Carlo Girsanov independen, serta seberapa besar kerugian P&L dynamic hedging bila tanda korelasi keliru atau salah spesifikasi?*
- **Sumber Data & Reproduksibilitas:** `data_source: "synthetic"`, `seed = 2026121013`, `spec_sha256` tercatat di `results.json`, `grid_checksum_fnv1a = 0x7de6e3bc8fe8eed3` (`full`, 4 worker, `2.34 dtk`).

## 2. Masalah dan Tujuan

Opsi lintas mata uang hadir dalam dua bentuk utama: **quanto** (payoff dalam mata uang asing dikonversi pada kurs tetap $X_{\text{fix}}$) dan **compo** (payoff dikonversi pada kurs spot $X_T$). Perubahan ukuran ke risk-neutral domestik $\mathbb{Q}_d$ menyuntikkan koreksi drift $-\rho \sigma_S \sigma_X$ pada aset asing untuk quanto—membuat harga Call quanto **turun** saat $\rho$ naik ($\partial C_Q/\partial \rho < 0$)—sedangkan untuk compo, forward $F_C$ invarian terhadap $\rho$ dan volatilitas komposit $\sigma_C = \sqrt{\sigma_S^2 + \sigma_X^2 + 2\rho\sigma_S\sigma_X}$ membuat harga Call compo **naik** saat $\rho$ naik ($\partial C_C/\partial \rho > 0$). Oikos memverifikasi kesepakatan tiga mesin independen (rumus tertutup, PDE 2D ADI Craig–Sneyd, dan MC Girsanov $\mathbb{Q}_f \to \mathbb{Q}_d$) serta mengukur defisit P&L dynamic hedging saat tanda korelasi terbalik (`FLIP`).

## 3. Apa yang Dikerjakan Proyek

1. **Pencarian keunikan:** `git grep -ilE "\b(quanto|compo|craig-sneyd)\b" -- docs projects` menghasilkan `0` kecocokan; Oikos merupakan studi pertama di repositori yang membahas opsi lintas mata uang, perubahan ukuran Girsanov $\mathbb{Q}_f \to \mathbb{Q}_d$, dan PDE 2D ADI Craig–Sneyd.
2. **Grid skala 3× (`108` sel $\times$ `96` replikasi):** `3` $\sigma_X \in \{0.0, 0.12, 0.25\}$ $\times$ `6` rezim $\rho \in \{-0.8, -0.4, 0.0, 0.4, 0.8, \text{FLIP}\}$ $\times$ `3` moneyness $K_f/S_0 \in \{0.85, 1.00, 1.15\}$ $\times$ `2` tenor $T \in \{0.5, 2.0\}$.

## 4. Uraian Kode

- `src/rng.ts`, `src/math_util.ts`, `src/types.ts`: `SplitMix64` $\to$ `Xoshiro256PP` (`BigInt`), `erfc` Cody (`~1e-15`), `invNormCdf` Acklam+Halley, `fnv1a64` (`BigInt`), dan uji statistik.
- `src/analytic_quanto.ts`, `src/analytic_compo.ts`, `src/greeks.ts`, `src/digital_greeks.ts`: harga Forward, European & Digital Quanto/Compo, Put–Call Parity, serta Greeks analitik penuh + verifikasi beda hingga.
- `src/pde2d_adi.ts`: solver PDE 2D ADI Craig–Sneyd (`Float64Array` pra-alokasi, Thomas tridiagonal, grid `129 x 81 x 64`).
- `src/mc2d.ts`, `src/girsanov.ts`, `src/hedging.ts`: MC 2D $\mathbb{Q}_d$ antitetik+*control variate*, MC Girsanov $\mathbb{Q}_f$ berbobot $\Lambda_T = (X_0/X_T)e^{(r_d-r_f)T}$, dan simulator dynamic delta-FX hedging 52-langkah.
- `src/sensitivity.ts`, `src/cross_currency.ts`, `src/diagnostics.ts`, `src/multi_currency.ts`, `src/stress_quanto.ts`: inversi korelasi tersirat, titik impas korelasi, konvergensi ADI, dan uji stres.
- `src/grid.ts`, `src/worker.ts`, `src/eval.ts`, `src/io_out.ts`, `src/main.ts`, `tests/selftest.test.ts`: orkestrasi `node:worker_threads`, `evaluateCriterion` tunggal (`QNT-11`, `QNT-14`), `results.json`/`grid.csv.gz`, dan tepat 1 `test(`.

## 5. Metode dan Alur Kerja

1. Mengunci `SPEC.md` dan `spec_sha256` sebelum eksekusi penuh.
2. Memverifikasi `8` jangkar (`A1`–`A8`) secara analitik, PDE 2D ADI, dan MC Girsanov.
3. Menjalankan `108` sel $\times$ `96` replikasi di 4 worker dan mengevaluasi `10` hipotesis Bonferroni ($z_{\text{crit}} = 2.8070$) ke `14` kriteria.
4. Memverifikasi paritas bit-identik `--workers 1, 2, 4, 8`.

## 6. Output yang Ditargetkan

- `outputs/day021m/results.json`: `8` jangkar, `10` hipotesis, `criteria_summary`, `14` kriteria, `node_major_version`, `vacuous_flags`, dan metrik volume `QNT-15` (`logic_lines_total = 3019`, `catalog = 4`, `non_catalog = 3015`, `theory_items_total = theory_items_unique = 15`).
- `outputs/day021m/grid.csv.gz`: tabel lengkap 108 sel.

## 7. Status Pencapaian

| Kriteria | Status | Nilai Terukur vs Ambang | Bukti |
|---|---|---|---|
| K01 Forward Quanto/Compo & Parity | `tercapai` | `max_err = 7.105e-15 <= 1e-11` | `anchors[0..1]` |
| K02 Greeks & tanda berlawanan `cega` | `tercapai` | `rel_err = 1.122e-8`, `cegaQ=-5.98 < 0 < 8.23` | `anchors[2..3]` |
| K03 PDE 2D ADI Craig–Sneyd | `tercapai` | `max_err = 0.01387 <= 2e-2` | `anchors[4..5]` |
| K04 Girsanov $\mathbb{Q}_f \to \mathbb{Q}_d$ | `tercapai` | `z_lam=1.87, z_q=0.66, z_qd_qf=0.45` | `anchors[6..7]` |
| K05 H1–H2: Drift kuanto & tanda $\rho$ | `tercapai` | `diff_Qd=12.01, t1=60.43, t2=33.97` | `hypotheses[0..1]` |
| K06 H3–H4: Compo berlawanan & amplifikasi $\sigma_X$ | `tercapai` | `t_compo=55.53, t_amp=23.17` | `hypotheses[2..3]` |
| K07 H5–H6: Digital Quanto & efek tenor $T$ | `tercapai` | `t_dig=57.08, t_tenor=21.56` | `hypotheses[4..5]` |
| K08 H7–H8: Dynamic hedging `FLIP` & CVaR 5% | `tercapai` | `pnl_flip=-9.04, t_pnl=88.89, t_cvar=43.16` | `hypotheses[6..7]` |
| K09 H9: Plasebo `PLB_ZERO_CORR` ($\rho=0$) | `tercapai` | `fwd_err=0, |t|=0.578 < 2.8070` | `hypotheses[8]` |
| K10 H10: Plasebo `PLB_ZERO_FXVOL` ($\sigma_X=0$) | `tercapai` | `max_diff=0 <= 1e-12` | `hypotheses[9]` |
| K11 Peta 3× (108 sel, $\ge 3000$ baris) | `tercapai` | `108/108 finite, lines=3019 (non_cat=3015)` | `criteria[10]` |
| K12 Detektor `hampa` (`QNT-14`) | `tercapai` | `3/3 triggers detected` | `tests/selftest.test.ts` |
| K13 Paritas multi-worker (`1/2/4/8`) | `tercapai` | `checksum = 0x7de6e3bc8fe8eed3` | `--check-parity` |
| K14 Skema lengkap & standar TypeScript | `tercapai` | `complete` | `check_project_standard.py` |

**Ringkasan:** **`14/14 tercapai`**, `0 sebagian`, `0 belum_tercapai`, `0 hampa`, `0 belum_diketahui`.

## 8. Penjelasan Bagian yang Belum Tercapai

Tidak ada; seluruh 14 kriteria, 8 jangkar, dan 10 hipotesis berstatus `tercapai`.

## 9. Landasan Teori (15 Poin Unik)

1. **Konvensi kuotasi DOM/FOR:** Kurs $X_t$ (unit domestik per 1 unit asing) berkembang di bawah $\mathbb{Q}_d$ dengan drift $r_d - r_f$.
2. **Teorema perubahan ukuran kuanto:** Pergeseran dari $\mathbb{Q}_f$ ke $\mathbb{Q}_d$ menambah kovarians instan $-\langle d\ln S, d\ln X\rangle = -\rho\sigma_S\sigma_X\,dt$ pada drift $S_t$.
3. **Invariansi Forward Compo:** Karena aset domestik $S_t X_t$ dapat diperdagangkan langsung dalam mata uang domestik, $F_C = S_0 X_0 e^{(r_d - q)T}$ bebas dari korelasi $\rho$.
4. **Volatilitas komposit:** Log-return $S_t X_t$ memiliki varians gabungan $\sigma_C^2 = \sigma_S^2 + \sigma_X^2 + 2\rho\sigma_S\sigma_X$.
5. **Tanda berlawanan sensitivitas *cega*:** Pada Call, $\partial C_Q/\partial \rho < 0$ (efek drift) sedangkan $\partial C_C/\partial \rho > 0$ (efek volatilitas komposit).
6. **Put–Call Parity lintas mata uang:** Berlaku eksak terhadap Forward Quanto $X_{\text{fix}}e^{-r_d T}(F_Q - K_f)$ dan Forward Compo $e^{-r_d T}(F_C - K_d)$.
7. **Skema ADI Craig–Sneyd:** Pemecahan operator 2D dengan langkah prediktor-korektor eksplisit pada suku silang $\rho\sigma_S\sigma_X V_{uv}$ mencapai akurasi orde-2 stabil tanpa matriks 2D penuh.
8. **Turunan Radon–Nikodym Girsanov $\mathbb{Q}_f \to \mathbb{Q}_d$:** Bobot $\Lambda_T = (X_0/X_T)e^{(r_d - r_f)T}$ memenuhi $\mathbb{E}^{\mathbb{Q}_f}[\Lambda_T] = 1$ dan memulihkan harga $\mathbb{Q}_d$ tanpa drift kuanto pada $S_t$.
9. **Momen kedua Radon–Nikodym:** Varians bobot Girsanov $\mathbb{E}^{\mathbb{Q}_f}[\Lambda_T^2] = e^{\sigma_X^2 T}$ menjelaskan kenaikan varians MC saat $\sigma_X$ dan $T$ besar.
10. **Opsi Digital Quanto:** Peluang berakhir *in-the-money* $\Phi(d_2)$ mewarisi arah sensitivitas korelasi yang sama dengan Call quanto.
11. **Replikasi delta-FX dinamis:** Posisi saham asing $\Delta_S / X_t$ dibiayai pinjaman kas asing dan diseimbangkan ke kas domestik untuk meniadakan eksposur spot FX sesaat.
12. **Risiko salah spesifikasi korelasi (`FLIP`):** Memakai $\rho_{\text{imp}} = -\rho_{\text{real}}$ merusak harga awal maupun lintasan delta, menghasilkan defisit P&L dan memburuknya CVaR 5%.
13. **Plasebo korelasi nol (`PLB_ZERO_CORR`):** Saat $\rho = 0$, drift kuanto lenyap dan harga quanto menyatu dengan Black–Scholes asing terdiskonto domestik.
14. **Plasebo volatilitas FX nol (`PLB_ZERO_FXVOL`):** Saat $\sigma_X = 0$, kurs deterministik membuat kedua kontrak invarian terhadap $\rho$.
15. **Koreksi Bonferroni $m=10$:** Ambang $z_{\text{crit}} = 2.8070$ menjaga taraf galat keluarga $0.05$ di seluruh 10 hipotesis pada 108 sel $\times$ 96 replikasi.

## 10. Kesimpulan, Deviasi, dan Batasan

- **Kesimpulan:** Seluruh 14 kriteria, 8 jangkar, dan 10 hipotesis `tercapai` (`108` sel $\times$ `96` replikasi, `3.019` baris logika, `2.34s` dengan 4 worker, checksum bit-identik lintas `1/2/4/8` worker).
- **Deviasi:** (1) Dokumen penjelasan memakai pola nama `day021m_quant_oikos-quanto.md` mengikuti `UMM-05`/`check_docs.py`. (2) Ringkasan buku diperbarui di `site/content/summaries.json` dan diverifikasi `scripts/build_book_data.py --check`.
- **Batasan model:** Seluruh data bersifat sintetis dengan volatilitas dan korelasi konstan tanpa *stochastic volatility* FX atau lompatan.

## 11. Referensi dan Jejak Bukti

- Kode sumber: `projects/typescript/day021m_oikos_quanto/`
- Keluaran terverifikasi: `outputs/day021m/results.json`, `outputs/day021m/grid.csv.gz`
- Verifikasi: `npm ci && npm run build && npm test && npm run verify && npm run run`, `check_project_standard.py` (`0 pelanggaran`).
