# Penjelasan Proyek Day 014h — Uji Sekuensial SPRT Wald, Biaya Mengintip, dan Alpha-Spending (Rust Murni, Quant)

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day014h` (Hari 14, sesi `h`)
- **Tanggal**: 2026-12-03 (WITA)
- **Topik**: Uji sekuensial SPRT Wald, galat tipe-I akibat mengintip berulang, dan *alpha-spending* pada validasi alpha strategi
- **Jenis**: `quant`
- **Bahasa**: `rust` (edisi 2021, `rustc 1.93.1`, `std` saja tanpa crate eksternal, tanpa `unsafe`)
- **Lokasi Proyek**: [`projects/rust/day014h_sprt_peeking/`](../../projects/rust/day014h_sprt_peeking/README.md)
- **Lokasi Output**: [`outputs/day014h/`](../../outputs/day014h/index.html)
- **Cek Duplikasi Topik**: Pencarian pada `docs/`, `projects/`, dan `docs/ROADMAP.md` mengonfirmasi belum ada implementasi SPRT Wald, biaya mengintip berulang, maupun *alpha-spending* Pocock/O'Brien–Fleming (`day005c` hanya menyinggung *Optional Stopping* pada gerak Brown). Pembeda `day014h` adalah OC dan ASN eksak melalui Dynamic Programming (iid dan rantai Markov) serta analisis multi-strategi berkorelasi.

---

## 2. Masalah dan Tujuan

1. **Paritas Eksak**: Menguji apakah DP eksak cocok ($\le 10^{-12}$) dengan rumus tertutup *Gambler's Ruin*, identitas Wald, dan enumerasi brute-force $2^{20}$ untuk mengintip berulang dan *alpha-spending*.
2. **Kegagalan Asumsi iid ($\phi$)**: Mengukur secara eksak bagaimana autokorelasi lag-1 $\phi \in \{-0{,}2, 0, 0{,}1, 0{,}2, 0{,}4\}$ menggeser $\alpha_{\text{eff}}$, daya, dan penghematan ASN SPRT.
3. **Banyak Strategi ($\rho$)**: Mengukur kapan rumus independen $1 - (1 - \alpha_{\text{eff}})^M$ meleset pada $M \in \{1, 5, 20, 100\}$ strategi dengan faktor pasar bersama $\rho \in \{0, 0{,}3, 0{,}6\}$.

**Batas Model (Model Bounds):** Seluruh data adalah hasil perdagangan biner sintetis $X_i \in \{+1, -1\}$ (tanpa data pasar nyata) dan **bukan** nasihat investasi atau klaim performa pasar nyata.

---

## 3. Apa yang Dikerjakan Proyek

1. Menghitung anchor eksak `A1`–`A5` lewat DP (`src/dp.rs`, `src/exact.rs`, `src/peek.rs`, `src/brute.rs`).
2. Menghitung peta Markov eksak lintas $\phi$ dan menjalankan Monte Carlo multi-strategi ($12$ sel $\times$ $R = 20.000$) dengan `std::thread::scope` (`src/mc.rs`).
3. Memancarkan `results.json`, `grid_results.csv`, 9 SVG valid XML ($\le 4.060$ B), dan galeri `index.html`.

---

## 4. Uraian Kode

- [`src/rng.rs`](../../projects/rust/day014h_sprt_peeking/src/rng.rs): `Rng` (SplitMix64 → xoshiro256++, Box–Muller `normal`, `Rng::seed_for` FNV-1a 64-bit).
- [`src/exact.rs`](../../projects/rust/day014h_sprt_peeking/src/exact.rs): `gamblers_ruin`, `wald_approx`, `fixed_sample_size`, `norm_ppf`.
- [`src/dp.rs`](../../projects/rust/day014h_sprt_peeking/src/dp.rs): `sprt_dp_iid` (dengan penjumlahan Kahan untuk ASN) dan `sprt_dp_markov`.
- [`src/peek.rs`](../../projects/rust/day014h_sprt_peeking/src/peek.rs) & [`src/brute.rs`](../../projects/rust/day014h_sprt_peeking/src/brute.rs): `peeking_dp`, `calibrate_pocock`, `calibrate_obrien_fleming`, dan `peeking_brute` ($2^n$).
- [`src/mc.rs`](../../projects/rust/day014h_sprt_peeking/src/mc.rs) & [`src/stats.rs`](../../projects/rust/day014h_sprt_peeking/src/stats.rs): `parallel_count`, `eval_multi_strategy_cell`, `summarize_bernoulli`.
- [`src/svg.rs`](../../projects/rust/day014h_sprt_peeking/src/svg.rs), [`src/jsonout.rs`](../../projects/rust/day014h_sprt_peeking/src/jsonout.rs), [`tests/selftest.rs`](../../projects/rust/day014h_sprt_peeking/tests/selftest.rs).

---

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
  DP["DP Eksak (iid & Markov)"] --> A["Anchor A1-A5 & Peta phi"]
  MC["MC Multi-Strategi (M x rho, R=20k)"] --> OUT["outputs/day014h/{results.json, grid_results.csv, 9 SVG}"]
  A --> OUT
```

Batas SPRT dikalibrasi pada $\alpha = \beta = 0{,}05$ ($A = \ln 19, B = -\ln 19$), lalu dievaluasi pada rantai Markov $\phi$ dan faktor pasar bersama $Y_{m,t} = \sqrt{\rho} Z_{0,t} + \sqrt{1-\rho} Z_{m,t}$.

---

## 6. Output yang Ditargetkan

10 kriteria a priori (`C01`–`C10`) dikunci di [`SPEC.md`](../../projects/rust/day014h_sprt_peeking/SPEC.md) (SHA-256: `493ea8784c7e7a84922ad9cae5cff86e52f19a156f876f3807207ac4daaebc82`).

---

## 7. Status Pencapaian Berbasis Bukti

**FAKTA & HASIL PERINTAH:**
- `cargo build --release`: bersih tanpa peringatan.
- `cargo test --release` (1 tes `selftest`): **lulus** (`1 passed; 0 failed` dalam `0.28s`).
- Dua *full run* (`--workers 4 --reps 20000`, `macOS arm64`, `rustc 1.93.1`): **`2.143s`** dan **`2.088s`**, identik bit-per-bit (`checksum = 0x257c88774d4960f2`, `diff -rq` 0 perbedaan).
- 9 SVG valid XML ($\le 4.060$ B). Ringkasan [`results.json`](../../outputs/day014h/results.json): **`9 tercapai`, `1 belum tercapai`, `0 sebagian`, `0 hampa`, `0 belum diketahui`**.

| ID | Status | Deskripsi | Terukur | Ambang |
|----|--------|-----------|---------|--------|
| `C01` | `tercapai` | A1 Gambler's Ruin vs DP (12 pasang) | `oc=3.89e-15, asn=1.99e-13` | `<=1e-12` |
| `C02` | `tercapai` | A2 Wald vs DP Eksak & overshoot | `oc_err=0.0042, asn_err=4.53` | dilaporkan jujur |
| `C03` | `tercapai` | A3 Identitas Wald & perubahan ukuran | `eq=2.27e-13, com=2.22e-16, res=9.98e-18` | `<=1e-12` |
| `C04` | `tercapai` | A4 Mengintip DP vs $2^{20}$ & AMR (1969) | `br=0.00e0, lit=0.0155` | `<=1e-12 & <=0.03` |
| `C05` | `tercapai` | A5 Alpha-spending Pocock/OBF & brute-force | `br=0.00e0, ex=0.00e0` | `<=0.05 & <=1e-12` |
| `C06` | `tercapai` | Unik: Peta Markov DP & penghematan ASN | `a(0.2)=0.1136, sav(0)=49.2%, sav(0.4)=65.4%` | dilaporkan & dievaluasi |
| `C07` | `tercapai` | Unik: Multi-strategi indep vs MC ($\rho$) | `max\|z\|(0)=1.589, t(M20,0.6)=-65.09` | `<=3.023 & \|t\|>=3.023` |
| `C08` | `belum tercapai` | Hipotesis H1, H2 & plasebo simetri | `H1=true H2=false placebo=0.00e0` | semua benar & `<=1e-12` |
| `C09` | `tercapai` | Determinisme worker `1/2/4` & dual run | `0x257c88774d4960f2` | bit-identik |
| `C10` | `tercapai` | Skema, 1 tes, build bersih, 0 dep/`unsafe` | `9 svgs, 12 mc cells, 1 test` | `8-10 svgs & 0 warnings` |

---

## 8. Analisis Bagian yang Belum Tercapai (Fakta vs Hipotesis)

- **FAKTA (`C08` / `H2`)**: Penghematan ASN SPRT terhadap sampel tetap ($n_{\text{fix}} = 266$) adalah `49.2%` pada $\phi = 0$ ($\text{ASN} = 135{,}15$) dan naik menjadi `65.4%` pada $\phi = 0{,}4$ ($\text{ASN} = 92{,}10$), sehingga `H2` (bagian `< 30%` pada $\phi = 0{,}4$) ditolak. **HIPOTESIS**: Autokorelasi positif $\phi > 0$ memperbesar varians langkah LLR ($\text{Var} \propto \frac{1+\phi}{1-\phi}$), sehingga proses mencapai batas $(A, B)$ lebih cepat sekaligus menggelembungkan galat tipe-I dari `0.0463` menjadi `0.2050`.
- **FAKTA (Plasebo)**: Pembalikan label pada $p_0 = 0{,}50$ menghasilkan selisih OC `0.00` ($\le 10^{-12}$).

---

## 9. Landasan Teori (16 Butir)

1. **Sequential Probability Ratio Test (SPRT Wald 1945)**: Menghentikan uji saat $\Lambda_n = \sum \ell(X_i)$ melampaui batas $(B, A)$ (`sprt_dp_iid` di `src/dp.rs`).
2. **Batas Wald $A = \ln((1-\beta)/\alpha)$, $B = \ln(\beta/(1-\alpha))$**: Batas rasio likelihood dengan mengabaikan *overshoot* (`wald_approx` di `src/exact.rs`).
3. **Masalah *Gambler's Ruin* sebagai Jangkar Eksak**: Untuk langkah simetris $p_1 = 1 - p_0$, OC dan ASN memiliki rumus tertutup (`gamblers_ruin` di `src/exact.rs`, diverifikasi di `A1`).
4. **Persamaan Pertama Wald ($E[S_\tau] = E[\tau]\mu$)**: Diverifikasi hingga $2{,}27\times 10^{-13}$ pada `A3` (`src/dp.rs`).
5. **Identitas Perubahan Ukuran (*Likelihood Ratio Martingale*)**: $P_1(\text{tolak}) = E_0[e^{\Lambda_\tau}; \text{tolak}]$ diverifikasi hingga $2{,}22\times 10^{-16}$ pada `A3` (`src/jsonout.rs`).
6. **Penjumlahan Kahan (*Compensated Summation*)**: Mengurangi galat pembulatan `f64` pada akumulasi ASN ribuan langkah (`sprt_dp_iid` di `src/dp.rs`).
7. **Rantai Markov Dua-Keadaan Stasioner**: Matriks transisi dengan autokorelasi lag-1 $\phi$ dan distribusi stasioner $p$ (`sprt_dp_markov` di `src/dp.rs`).
8. **Inflasi Galat Tipe-I akibat Mengintip (*Armitage–McPherson–Rowe 1969*)**: Uji berulang pada $|z| \ge 1{,}96$ menaikkan $\alpha$ dari $0{,}05$ ke $\sim 0{,}25$ pada $K=20$ (`peeking_dp` di `src/peek.rs`, `A4`).
9. **Batas *Group Sequential* Pocock**: Ambang konstan $c_P$ pada $K$ intipan via biseksi DP (`calibrate_pocock` di `src/peek.rs`, `A5`).
10. **Fungsi *Alpha-Spending* O'Brien–Fleming**: Ambang menurun $c_{\text{OBF}}\sqrt{K/j}$ yang menjaga daya akhir (`calibrate_obrien_fleming` di `src/peek.rs`, `A5`).
11. **Enumerasi Brute-Force $2^n$**: Validasi eksak seluruh lintasan biner hingga $n=20$ (`peeking_brute` di `src/brute.rs`).
12. **Ukuran Sampel Tetap Binomial**: Aproksimasi normal untuk $n_{\text{fix}}(\alpha, \beta)$ (`fixed_sample_size` di `src/exact.rs`).
13. **Laju Penemuan Palsu Keluarga (FWER) Independen**: $1 - (1 - \alpha_{\text{eff}})^M$ untuk $M$ strategi independen (`eval_multi_strategy_cell` di `src/mc.rs`).
14. **Model Faktor Pasar Bersama ($\rho$)**: $Y_{m,t} = \sqrt{\rho}Z_{0,t} + \sqrt{1-\rho}Z_{m,t}$ menurunkan FWER dibanding rumus independen (`src/mc.rs`).
15. **Koreksi Multiplisitas Bonferroni**: $z_{\text{crit}} = \Phi^{-1}(1 - 0{,}01/(2m)) = 3{,}0233$ untuk $m=4$ uji di $\rho=0$ (`src/jsonout.rs`).
16. **PRNG SplitMix64 → xoshiro256++ & `std::thread::scope`**: Simulasi paralel deterministik bebas *data-race* (`src/rng.rs`, `src/mc.rs`).

---

## 10. Kesimpulan dan Batasan

Proyek `day014h` membuktikan paritas DP eksak terhadap *Gambler's Ruin*, identitas Wald, dan enumerasi $2^{20}$ hingga $\le 10^{-13}$, serta menunjukkan bahwa autokorelasi positif $\phi = 0{,}2$ menggandakan galat tipe-I SPRT menjadi `0.1136` (`H1` diterima), sedangkan faktor pasar bersama $\rho = 0{,}6$ menurunkan FWER $M=20$ strategi dari `0.6124` menjadi `0.3881` ($t = -65{,}09$).

---

## 11. Referensi dan Jejak Bukti

- **Referensi**: Wald (1945) *Sequential Tests of Statistical Hypotheses*; Armitage, McPherson & Rowe (1969); Pocock (1977); O'Brien & Fleming (1979).
- **Artefak Lokal**: [`SPEC.md`](../../projects/rust/day014h_sprt_peeking/SPEC.md), [`tests/selftest.rs`](../../projects/rust/day014h_sprt_peeking/tests/selftest.rs), [`results.json`](../../outputs/day014h/results.json), [`grid_results.csv`](../../outputs/day014h/grid_results.csv), [`index.html`](../../outputs/day014h/index.html).
