# Standar Teknis 200QB

Kumpulan standar terukur dan gerbang praflight untuk sesi 103–200 (perluasan 100QB menuju 200QB).

## Daftar Berkas

- [UMUM.md](UMUM.md) — `12` aturan lintas jenis (`UMM-01` s.d. `UMM-12`).
- [SIM.md](SIM.md) — `17` aturan proyek simulasi skala `11e`, `11e15`, atau `11e15r` (`SIM-01` s.d. `SIM-17`).
- [SIM_BAHASA.md](SIM_BAHASA.md) — `7` aturan khusus simulasi lintas bahasa (`SLB-01` s.d. `SLB-07`).
- [QUANT.md](QUANT.md) — `17` aturan proyek kuantitatif (`QNT-01` s.d. `QNT-17`).
- [BAHASA_C.md](BAHASA_C.md) — `7` aturan C11 (`C-01` s.d. `C-07`).
- [BAHASA_CPP.md](BAHASA_CPP.md) — `7` aturan C++20 (`CPP-01` s.d. `CPP-07`).
- [BAHASA_RUST.md](BAHASA_RUST.md) — `7` aturan Rust 2021 (`RST-01` s.d. `RST-07`).
- [BAHASA_GO.md](BAHASA_GO.md) — `7` aturan Go 1.22+ (`GO-01` s.d. `GO-07`).
- [BAHASA_PYTHON.md](BAHASA_PYTHON.md) — `7` aturan Python 3.11+ (`PY-01` s.d. `PY-07`).
- [BAHASA_RUBY.md](BAHASA_RUBY.md) — `7` aturan Ruby 3.3+ (`RB-01` s.d. `RB-07`).
- [BAHASA_TYPESCRIPT.md](BAHASA_TYPESCRIPT.md) — `7` aturan TypeScript (`TS-01` s.d. `TS-07`).
- [TEMPLATE_PROMPT_SIM.md](TEMPLATE_PROMPT_SIM.md) — kerangka prompt wajib untuk sesi `sim`.
- [TEMPLATE_PROMPT_QUANT.md](TEMPLATE_PROMPT_QUANT.md) — kerangka prompt wajib untuk sesi `quant`.
- [STANDAR.lock](STANDAR.lock) — daftar SHA-256 tiap berkas standar dan hash gabungan `versi_standar`.

## Cara Memakai dalam Satu Prompt

1. Salin isi [TEMPLATE_PROMPT_SIM.md](TEMPLATE_PROMPT_SIM.md) atau [TEMPLATE_PROMPT_QUANT.md](TEMPLATE_PROMPT_QUANT.md).
2. Isi seluruh `12` bidang pada blok `KARTU STANDAR`, termasuk `versi_standar` dari baris `versi_standar:` di [STANDAR.lock](STANDAR.lock).
3. Pastikan bagian `Tugas` memuat kalimat `Ikuti standar <versi_standar>` (atau menyebut seluruh ID aturan `[wajib]` untuk kombinasi jenis dan bahasa tersebut).
4. Jalankan langkah 0 (`.venv/bin/python scripts/preflight.py --prompt <berkas-prompt>`) sebelum membuat atau mengubah berkas apa pun. Jika praflight gagal, `scripts/rollback.py` mengembalikan repo ke baseline dan sesi dihentikan.

## Catatan Kepatuhan Proyek Lama

Hasil pemeriksaan `scripts/check_project_standard.py` terhadap `7` proyek terakhir (`14b`–`14h`) sebelum standar ini dikunci (proyek lama tidak diubah):

| Proyek | Jenis/Bahasa | Pelanggaran | Ringkasan Temuan |
|---|---|---:|---|
| `day014b_xietong_c` | sim / c | 1 | `UMM-04`: `spec_lock_hash` (`247571396f664afd`) bukan SHA-256 `SPEC.md` saat ini (`853afb6f7f979d9c...`) |
| `day014c_gongsheng_c` | sim / c | 1 | `UMM-04`: `spec_lock_hash` (`9f89aba87bb6a9a5`) bukan SHA-256 `SPEC.md` saat ini (`185945a8c9c6d96f...`) |
| `day014d_cppi_portfolio_insurance` | quant / rust | 19 | `RST-01` (tanpa `src/main.rs`), `QNT-09` (`criteria_summary` memakai `pass`/`fail`), `UMM-02` (`14` status memakai `PASS`/`FAIL`) |
| `day014e_realized_variance_noise` | quant / go | 1 | `UMM-04`: `spec_sha256` (`56deddbe...`) tidak cocok dengan `SPEC.md` saat ini (`73056fb1...`) |
| `day014f_lsv_particle_calibration` | quant / python | 0 | Patuh penuh |
| `day014g_bocpd_change_point` | quant / ruby | 0 | Patuh penuh |
| `day014h_sprt_peeking` | quant / rust | 2 | `RST-01` (tanpa `src/main.rs`), `UMM-04` (`results.json` tidak mencatat `spec_sha256`/`spec_lock_hash`) |
| `day011a_software_security_federation_cpp` | sim / cpp | 4 | `CPP-01` (tanpa `tests/selftest.cpp`), `UMM-06` (`68` berkas terlacak > `60`), `UMM-04` (`results.json` tanpa `spec_sha256`/`spec_lock_hash`), `SIM-02` (`7` kriteria, wajib `15`) |
| `day010i_archipelago_ecosystems_cpp` | sim / cpp | 3 | `UMM-04`/`UMM-11` (tanpa `SPEC.md`), `CPP-01` (tanpa `tests/selftest.cpp`), `SIM-02` (`17` kriteria, wajib `15`) |
| `day003d_tail_risk` | quant / typescript | 5 | `UMM-04`/`UMM-11` (tanpa `SPEC.md`), `TS-01` (tanpa `tests/selftest.test.ts`), `UMM-01` (`0` fungsi tes `test(`), `QNT-07` (`0` kriteria), `QNT-09` (tanpa `criteria_summary`) |
| `day015a_hanse_c` | sim / c | 0 | Catatan audit: tuas hidup `4/8`, `C13` `sebagian`, SVG `1` jenis (`<rect>`), `POL_8` dominan tanpa trade-off antar-metrik |
| `day015b_bocage_c` | sim / c | 0 | Catatan audit: SVG `1` jenis (`<line>,<rect>`), kerangka kode `~53%` identik dengan `15a`/`15c` |
| `day015d_terroir_c` | sim / c | 0 | Catatan audit: `run1_hash != det_csv_fnv1a` (`c724dfa2fdcdc2d5` vs `76cfbe09361578a3`) |
| `day015e_epidosis_c` | sim / c | 0 | Catatan audit: `run1_hash != det_csv_fnv1a` (`c2aa41bf68eff804` vs `7f70c9204d4a7043`) |
| `day015f_kleroterion_c` | sim / c | 0 | Catatan audit: `run1_hash != det_csv_fnv1a` (`1da9b4fd9ce08c8e` vs `838ab59b77b8c93a`), CSV tanpa kolom pasangan |
| `day016a_cursus_c` | sim / c | 0 | Catatan audit: plasebo gagal (`t=6.70`, `C13` `belum tercapai`), `self_pairs=1020`, tuas hidup `6/8` |
| `day014g_bocpd_change_point` *(audit QNT-11..17, sesi 101)* | quant / ruby | 9 | `QNT-13` (tanpa entri jangkar bertanda), `QNT-14` (tanpa `vacuous_flags`), `QNT-15` (5 kunci volume/teori hilang), `QNT-17` (tanpa `runtime`, `data_source`) |
| `day014h_sprt_peeking` *(audit QNT-11..17, sesi 102)* | quant / rust | 12 | `RST-01` (tanpa `src/main.rs`), `UMM-04`/`QNT-17` (tanpa `spec_sha256`), `QNT-13`, `QNT-14`, `QNT-15` (5 kunci hilang), `QNT-17` (tanpa `runtime`, `data_source`) |
| `day018h_eranos_credibility` *(audit QNT-11..17, sesi 127)* | quant / ruby | 9 | `QNT-13` (tanpa entri jangkar bertanda), `QNT-14` (tanpa `vacuous_flags`), `QNT-15` (5 kunci volume/teori hilang), `QNT-17` (tanpa `runtime`, `data_source`) |

## Status Konsep Quant (`Q01`–`Q50`)

Hasil penelusuran `Q01`–`Q50` pada `docs/`, `projects/`, dan `docs/ROADMAP.md` (`1` dipakai, `49` belum dipakai; catatan: kemunculan `Q01`/`Q05`/`Q10`/`Q11`/`Q19` di dokumen lama merujuk kuantil atau rezim mutu sim, bukan kode konsep quant):

| Kode | Pegangan | Konsep | Status |
|---|---|---|---|
| `Q01` | `barrier` | Opsi barrier dengan monitoring diskret | **belum dipakai** |
| `Q02` | `lookback` | Opsi lookback floating/fixed | **belum dipakai** |
| `Q03` | `rannacher` | Osilasi Crank–Nicolson pada payoff diskontinu | **belum dipakai** |
| `Q04` | `sobol` | Quasi-Monte Carlo vs Monte Carlo dan dimensi efektif | **belum dipakai** |
| `Q05` | `cos` | Metode COS vs Carr–Madan | **belum dipakai** |
| `Q06` | `kou` | Lompatan eksponensial ganda Kou | **belum dipakai** |
| `Q07` | `lsmc` | Bias Longstaff–Schwartz dan batas atas dual | **belum dipakai** |
| `Q08` | `dupire` | Inversi volatilitas lokal dan ill-posedness | **belum dipakai** *(ada notebook 100QB `day003a`)* |
| `Q09` | `svi` | Kalibrasi SVI bebas arbitrase statis | **belum dipakai** |
| `Q10` | `varswap` | Replikasi variance swap dengan strike diskret | **belum dipakai** |
| `Q11` | `quanto` | Penyesuaian quanto dan compo | **belum dipakai** |
| `Q12` | `leland` | Hedging dengan biaya transaksi (Leland) | **belum dipakai** |
| `Q13` | `russian` | Opsi Rusia dan penghentian optimal | **belum dipakai** |
| `Q14` | `breeden` | Kerapatan risk-neutral dari harga opsi | **belum dipakai** |
| `Q15` | `blacklitterman` | Black–Litterman | **belum dipakai** |
| `Q16` | `riskparity` | Risk parity (ERC) | **belum dipakai** |
| `Q17` | `hrp` | Hierarchical risk parity | **belum dipakai** |
| `Q18` | `shrinkage` | Shrinkage kovarian Ledoit–Wolf | **belum dipakai** |
| `Q19` | `marchenko` | Denoising Marchenko–Pastur | **belum dipakai** |
| `Q20` | `cvar` | CVaR via LP Rockafellar–Uryasev | **belum dipakai** |
| `Q21` | `notrade` | Pita no-trade dengan biaya proporsional | **belum dipakai** |
| `Q22` | `cover` | Portofolio universal Cover | **belum dipakai** |
| `Q23` | `spt` | Teori portofolio stokastik, bobot diversitas | **belum dipakai** |
| `Q24` | `fdr` | FDR Benjamini–Hochberg untuk faktor | **belum dipakai** |
| `Q25` | `politis` | Stationary bootstrap dan panjang blok | **belum dipakai** |
| `Q26` | `tsmom` | Momentum deret waktu dengan vol-scaling | **belum dipakai** |
| `Q27` | `kyle` | Ekuilibrium Kyle (1985) | **belum dipakai** |
| `Q28` | `glosten` | Spread Glosten–Milgrom | **belum dipakai** |
| `Q29` | `queuelob` | Antrean LOB (Cont–Stoikov–Talreja) | **belum dipakai** |
| `Q30` | `lmsr` | Prediction market LMSR | **belum dipakai** |
| `Q31` | `bidding` | Lelang harga pertama | **belum dipakai** |
| `Q32` | `diamond` | Bank run Diamond–Dybvig | **belum dipakai** |
| `Q33` | `hazard` | Bootstrap CDS menjadi hazard rate | **belum dipakai** |
| `Q34` | `migration` | Migrasi kredit dan embeddability | **belum dipakai** |
| `Q35` | `kmv` | Distance-to-default Merton | **belum dipakai** |
| `Q36` | `credibility` | Kredibilitas Bühlmann–Straub | dipakai: sesi `18h` (nomor `127`, `day018h_eranos_credibility`) |
| `Q37` | `bonusmalus` | Bonus-malus Markov | **belum dipakai** |
| `Q38` | `definetti` | Penghalang dividen optimal de Finetti | **belum dipakai** |
| `Q39` | `immunization` | Imunisasi Redington | **belum dipakai** |
| `Q40` | `psa` | Prepayment PSA dan OAS | **belum dipakai** |
| `Q41` | `stoploss` | Reasuransi stop-loss | **belum dipakai** |
| `Q42` | `ccp` | Margin awal CCP | **belum dipakai** |
| `Q43` | `baumwelch` | HMM regime dan Baum–Welch | **belum dipakai** |
| `Q44` | `har` | HAR-RV | **belum dipakai** |
| `Q45` | `leungli` | Perdagangan OU optimal | **belum dipakai** |
| `Q46` | `hurst` | Estimator eksponen Hurst | **belum dipakai** |
| `Q47` | `voltarget` | Vol targeting | **belum dipakai** |
| `Q48` | `extremal` | Indeks ekstremal | **belum dipakai** |
| `Q49` | `entropic` | Risiko entropik dan harga indiferen | **belum dipakai** |
| `Q50` | `gittins` | Indeks Gittins untuk seleksi strategi | **belum dipakai** |
