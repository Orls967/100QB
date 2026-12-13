# Ringkasan Perbaikan, Optimasi, dan Penyesuaian Sesi `day022d`–`day022j`

Dokumen ini merekam keadaan awal (baseline) sebelum perubahan apa pun, hasil diagnosis akar masalah per butir (`F-01`–`F-10`), klasifikasi temuan (*bug kode*, *artefak numerik*, *dugaan hipotesis yang meleset*, *dokumen*, *optimasi*), perubahan yang diterapkan, perbandingan sebelum vs sesudah, bukti `spec_sha256` tidak berubah, serta butir yang sengaja tidak diubah beserta alasannya.

## 1. Keadaan Awal vs Akhir per Proyek (Bukti `spec_sha256` Tetap)

| Sesi | Proyek | Bahasa | `spec_sha256` (Sebelum = Sesudah) | Checksum Sebelum → Sesudah | Kriteria Sebelum → Sesudah | Runtime Sebelum → Sesudah |
|---|---|---|---|---|---|---|
| `day022d` | `day022d_utsuroi_marchenko` | C++20 | `a4b364b3fad9b82edef165556bb3bda76b11fe76c7a30183590f3295841d26c1` | `0478fe3c9e948640` → `1cc53cd1bae9dee0` | `7/1/5/1` → `7/1/5/1` (`A11` & `H12` lulus; `vacuous_flags` `2→1`) | `155,40 s` (8w) → `110,35 s` (4w, `~2,7×` per-core) |
| `day022e` | `day022e_lagom_spt` | Python | `8d9a6347f1e18cbd1266b3cc2a7f1f32efe31448b235379c4e62af819e3de63f` | `47c7589fc3f1dd60` → *(tetap)* | `14/0/0/0` → *(tetap)* | `66,58 s` (8w) → *(tidak di-rerun)* |
| `day022f` | `day022f_autarkeia_immunization` | TypeScript | `1fb4b84414175e9e6452f06fded5164e9b507f835b5be7e6b02fbfb786dc0bc4` | `c497b7625c1968cb` → `c497b7625c1968cb` *(identik)* | `12/0/2/0` → `13/0/1/0` (`K12` lulus) | `2,29 s` (2w) → `2,18 s` (2w) |
| `day022g` | `day022g_tanomoshi_migration` | Go | `d3d26a4905031f9815a1648e46401e617fc4890d052e1b11c1d49db7774ffa61` | `42cbbe2612a86a11` → `53eeac84480c13f6` | `9/0/5/0` → `12/0/2/0` (`A1,A7,H9,K02,K05,K11` lulus) | `2,71 s` (2w) → `2,89 s` (2w) |
| `day022h` | `day022h_dehesa_definetti` | TypeScript | `e46e13cd02c4fa2587d56d11492c6b8baabb37291ac06efcd9c8b9352691ad04` | `42cd668aa4bbcb92` → `42cd668aa4bbcb92` *(identik)* | `12/0/2/0` → `13/0/1/0` (`A9,K05` lulus) | `3,86 s` (2w) → `3,84 s` (2w) |
| `day022i` | `day022i_hyangyak_kmv` | Go | `a156e2087c4f93010c598c50c6f297751cdaf7f7217955ada4ffd137e43a15f2` | `e0e1aef9e0647251` → `e96fc4e6adf9b410` | `8/0/6/0` → `9/0/5/0` (`A5,H2,H8,K10` lulus; `H10` `100→2`) | `80,21 s` (4w) → `36,75 s` (4w, `2,18×`) |
| `day022j` | `day022j_piaohao_diamond` | Go | `2e700696c16ea6e9382a3d3472a5801fc3a0bb1db47ae1de550ca2599f239880` | `ef1071e8b7460799` → `ef1071e8b7460799` *(identik)* | `12/0/2/0` → `13/0/1/0` (`H8,K09` lulus) | `4,10 s` (2w) → `3,80 s` (2w) |

*(Format kriteria: `tercapai / sebagian / belum_tercapai / hampa` dari `14`. Seluruh `SPEC.md` tidak disentuh dan `spec_sha256` diverifikasi identik.)*

## 2. Tabel Diagnosis dan Perbaikan per Butir (`F-01`–`F-10`)

| Butir | Proyek | Klasifikasi | Akar Masalah (Bukti) | Perubahan yang Diterapkan | Sebelum → Sesudah | Status |
|---|---|---|---|---|---|---|
| **F-01** | `day022g` | *Bug kode* + *artefak numerik* | Iterasi Denman–Beavers dua-matriks `(Y, Z)` (`internal/logm/logm.go:73-100`) tak stabil untuk matriks tak terkondisi baik (`G4_K8_h5_d3`, $\kappa_2 = 7,85\times 10^{12}$, serta 3 matriks $P^2$ di `A7`: `i=71, 83, 95`) dan `InvertGJ` hanya pivot parsial; kegagalan ditutup sentinel `1`/`-1` di `grid.go:195`, `eval.go:316`. Pada 230.400 matriks estimasi, `669/670` `CauseLogNonReal` adalah nilai eigen negatif nyata sejati; hanya `1` replikasi (`G4_K8_h5_d3_N100000`) tercemar bug. | Diganti ke Denman–Beavers bentuk produk dengan penskalaan determinan (Higham 2008 Pers. 6.29–6.30), identitas eksak iterasi awal $Y_1 = \frac{1}{2}(gP + g^{-1}I)$, Gauss–Jordan berpivot penuh `InvertGJFullDet`, dan penghapusan sentinel `1`/`-1` (ganti `convergence_failures`). | `A1: 1 → 4,65e-11`; `A7: 1 → 4,29e-10`; `H9: {1,-1} → {4,65e-11, -4,16e-14}`; `K02/K05/K11` lulus; `9/14 → 12/14`; `log_nonreal: 670 → 669`, `H2/H3/K07` tetap `0,6667/0,4688` (jujur batas `G1`/`G4`); `K12` syarat (a) `true → false`, syarat (c) tetap `true`. | `diperbaiki` |
| **F-02** | `day022i` | *Bug kode* + *dugaan hipotesis yang meleset* + *optimasi* | (a) `108` set *deep-OTM* ($d_1 \in [-16,21; -6,15], |g'| \le 0,9963$) secara matematis memang butuh `1.002`–`5.701` iterasi (> plafon `1.000` SPEC), namun `82/108` berkonvergensi palsu akibat cabang `nd1 < 1e-12` (`fixedpoint.go:33-40`) dan `nd1*v <= 0` mengembalikan `sigV` (`fixedpoint.go:55-57`). `newton2d` gagal `145` set (`det < 1e-18`, sentinel `1`). (b) `A5 = 5,281` dari bug `nd1 < 1e-12`, rasio dicatat di lantai derau `1e-13`, dan FD bukan analitik. (c) `H10` `100` pelanggaran dari sentinel `!rs.Converged -> 1` dan `nd1 < 1e-12`. (d) `H9` gagal di sudut *deep-OTM*. (e) `H2` tercemar bug `nd1 < 1e-12`; `H3`/`H4` murni meleset secara matematis untuk $L < 1$. | Newton domain-log `erfcx` (`d1 < -4`), normalisasi tak berdimensi $u = V/D$, Newton 2D log-domain proyeksi manifold, rumus analitik $g' = h(d_1)(h(d_1)+d_1)$ + jendela rasio asimtotik bersih, penghapusan sentinel `1`, keluaran `outputs/day022i/diagnostics.json` (batas `100.000`, SPEC tetap `1.000`). | `A4: 1 (sentinel) → 0,1282 (108 lambat sah; Newton 2D 0/43.200 gagal, max 1,49e-9)`; `A5: 5,281 → 4,44e-5` (lulus); `H2: 0,9833 → 1,0` (lulus); `H8: 2 → 0` (`K10` lulus); `H10: 100 → 2` (0 di 43.092 set konvergen); `H9: 14.497 → 58.386` (jujur tanpa konvergensi palsu); `8/14 → 9/14`; `diagnostics.json`: `108/108` konvergen dalam `1.002`–`5.701` iterasi. | `diperbaiki` |
| **F-03** | `day022j` & `22i` | *Dokumen* + *bug kode* (`H8`) + *dugaan hipotesis yang meleset* (`H7`) | (a) Nama dokumen `day022i_quant_hyangyak-migration.md` dan `day022j_quant_piaohao-migration.md` sisa templat. (b) `eval.go:352` memeriksa `SStar[pi] < SStar[pi-1] - 1e-12` (nondecreasing), padahal `s*` menurun tegas terhadap $\pi$ pada `1.672/1.672` kelompok `S_THRESH` (`max diff = -3,86e-5`). (c) `H7` `572` pelanggaran = tepat `286` konfigurasi `W=0, n_e=0` (`wait(0)=R>0` memberi `EQ_UNIQ_NORUN` & `MX_NONE`, masing-masing dihitung 2×); seluruh `1.078/1.078` konfigurasi `W=0, n_e>=1` lolos. (d) `MX_SKIP_NO_PATIENT` tak terjangkau di grid (`n_e <= N-1`). | (a) `git mv` kedua berkas ke `-kmv.md` dan `-diamond.md` + perbarui seluruh tautan. (b) Balik arah ketidaksamaan `eval.go:352` ke nonincreasing (`>`). (c–d) Didokumentasikan jujur di Errata tanpa mengubah `SPEC.md`. | `H8 mono_prop: 0 → 1,0` (`1.672/1.672`), `K09` lulus; `12/14 → 13/14`; `H7`/`K08` tetap jujur `belum tercapai`; checksum `ef1071e8b7460799` identik. | `diperbaiki` |
| **F-04** | `day022h` | *Artefak numerik* (`A9`) + *dugaan hipotesis yang meleset* (`H5`) | (a) `truncationHorizon` (`src/montecarlo.ts:5`) menyelesaikan $c e^{-\delta T}/\delta = 10^{-6}$ tepat di batas kesamaan tanpa ruang pembulatan `float64`, sehingga `358/720` set melampaui `1e-6` hingga `+2,5e-21` (`12 ULP`). (b) Verifikasi analitik independen membuktikan `b*(theta)` memang tak monoton untuk seluruh `21/90` kelompok dengan $\delta/\lambda \le 0,025$ (mis. $\lambda=1,\beta=1,\delta=0,02$: $b^*(1)=10,925 > b^*(2)=10,738 > b^*(4)=10,591$). | (a) Tambah margin aman ke atas `T * (1 + 1e-12)` di `src/montecarlo.ts:5` tanpa mengubah ambang `SPEC.md`. (b) Didokumentasikan sebagai sifat model sejati di Errata. | `A9: 1,0000000000000025e-6 → 9,999999999868e-7 <= 1e-6`, `K05` lulus; `12/14 → 13/14`; `H5`/`K08` tetap jujur `belum tercapai` (`0,7667`); checksum `42cd668aa4bbcb92` identik. | `diperbaiki` |
| **F-05** | `day022d` | *Dokumen* + *bug kode* (`A11`, `H12`) + *kontradiksi SPEC/hipotesis* (`A10`, `H4`, `H10`, `H13`) | (a) Dokumen mencatat nilai pra-rerun (`logic_lines 2482` vs `2531`, runtime `157,8` vs `155,1`). (b) `stieltjes.cpp:34-41` tanpa penjaga penurunan residu/norma divergen kuadratik di 13/80 bin (`1,76e74`); `A10` mengalami selisih 1-df internal dalam `SPEC.md` terkunci (`S = X^T X/T` tak terpusat berharapan `(T-1)/(T-N)` vs rumus `SPEC.md` `(T-2)/(T-N-1)`). (c) `eval.cpp:29` mencari `|c - 0,80| < 1e-3`, gagal menemukan `150/188 = 0,7979` (`nullptr -> se=0 -> hampa`). (d–e) `H4` (`|d|>50` konsentrasi Frobenius), `H10` (spike ke-2 `S3` `2,923 < 3,023`), `H13` ($RR_{M0}$ invarian ortogonal Gaussian terhadap $\Sigma$) bukan bug. | (b) Penjaga penurunan `|F(cand)| < |F(m_bar)|` + fallback kontraksi di `stieltjes.cpp`. (c) Pencocokan berdasarkan indeks grid `c_idx` di `eval.cpp`. (a, d, e) Sinkronisasi penuh seluruh angka dokumen + Errata jujur untuk `A10`, `H4`, `H10`, `H13`. | `A11: 1,76e74 → 0,0216` (lulus, `fail_b: 1 → 0`); `H12: hampa → tercapai` (`d08=3,9502`, `vacuous_flags: 2 → 1`); `A10` tetap `belum tercapai` (`5,55`) karena `SPEC.md` terkunci; `7/1/5/1` tetap karena `K06` tertahan `A10` & `K10` tertahan `H13`. | `diperbaiki` |
| **F-06** | `day022f` | *Dugaan hipotesis yang meleset* (`H6`) + *bug kode* (`K12`) | `H6` (`acc50=0,9597 < acc100=0,9609 < acc200=0,9656`) terkonfirmasi nyata di seluruh agregasi (bias kord interpolasi linier KRD pada `(L2, A2)` membalik tanda guncangan kecil, kalah oleh konveksitas pada guncangan besar). Namun `src/evaluate.ts:426` menguji `!H6.passed` untuk syarat gagal (c) `K12`, padahal `SPEC.md:41` mengunci `(c) H4 gagal nyata tetapi H6 < 0.95`. | Perbaiki `failC` di `src/evaluate.ts:426` menjadi `H4.passed && acc100 < 0.95` sesuai `SPEC.md:41`; `H6`/`K10` dibiarkan `belum tercapai` secara jujur dan didokumentasikan di Errata. | `K12: belum tercapai → tercapai` (`fail_c: true → false`); `12/14 → 13/14`; `H6`/`K10` tetap `belum tercapai`; checksum `c497b7625c1968cb` identik. | `diperbaiki` |
| **F-07** | `day022e` | *Dokumen* | Seluruh `14/14` kriteria, `spec_sha256`, `grid_checksum_fnv1a`, runtime, dan `logic_lines_total = 983` konsisten penuh dengan `results.json`; hanya jumlah berkas di tabel `K14` & Bagian 11/CHANGELOG tertulis `14` padahal `results.json` mencatat `files=15` (`16` berkas terlacak git). | Selaraskan catatan jumlah berkas pada `day022e_quant_lagom-spt.md` dan `docs/CHANGELOG.md` tanpa menyentuh kode atau menjalankan ulang. | `14/14` tetap; inkonsistensi teks berkas diperbaiki. | `bukan bug (didokumentasikan)` |
| **F-08** | `22d`, `22i`, `22g`, `22f`, `22h`, `22j` | *Optimasi* | `22i` terjebak siklus 100-langkah 1-ULP Newton dalam (`40%` panggilan `BSCall`) + panggilan `Forward` berlebih; `22d` terjebak akses stride-`N` pada `compute_sample_cov` & `sym_eig_tridiag` serta Box–Muller/Gamma lambat; `22g` memakai 2 inversi/iterasi DB. | `22i`: penjaga langkah `|dv|<=1e-14*v`, warm-start garis singgung, `NormCDF(-dd)`, short-circuit `d2>8,5`, buffer byte formatting. `22d`: SYRK blok-`T` `4×4`, `sym_eig_tridiag` unit-stride + transpose in-place, Ziggurat normal + `chi2(5) = -2ln(u3u4)+z1^2`, dispatch beban menurun. `22g`: DB bentuk produk (1 inversi/iter) + eliminasi `j>=k`. | `22i`: `80,21 s → 36,75 s` (4w, **`<= 45 s` tercapai**, `2,18×`). `22d`: `155,40 s` (8w, `~300 s` 4w) → `110,35 s` (4w, **`~2,7×` per-core**, setara `~57 s` pada 8w; dijalankan 4w demi batas beban `<= 4` worker; RSS `61,0 → 26,0 MiB`). `22g`: `2,71 s → 2,89 s` (2w, ditambah full-pivoting GJ). `22f`: `2,29 → 2,18 s`; `22h`: `3,86 → 3,84 s`; `22j`: `4,10 → 3,80 s`. | `diperbaiki` |
| **F-09** | `22d`–`22j` | *Dokumen* | Penyelarasan seluruh README proyek, 11 bagian dokumen penjelasan + Errata, `docs/project-explanations/README.md`, `docs/CHANGELOG.md`, README utama (`update_readme.py`), dan `site/content/summaries.json`. | Seluruh berkas diselaraskan langsung dari `results.json` final; `update_readme.py`, `check_docs.py`, `build_book_data.py --check`, dan `check_project_standard.py` lulus `0` pelanggaran. | Sinkronisasi 100% seluruh `7` proyek. | `diperbaiki` |
| **F-10** | `docs/analisis/day022_fixes.md` | *Dokumen* | Ringkasan baseline, akar masalah, klasifikasi, perubahan, perbandingan sebelum vs sesudah, serta butir yang sengaja tidak diubah. | Ditulis lengkap di `docs/analisis/day022_fixes.md`. | Lengkap `F-01`–`F-10`. | `diperbaiki` |

## 3. Butir yang Sengaja Tidak Diubah (Bukan Bug Kode / Terkunci di `SPEC.md`)

1. **`day022g` `H2` (`64/96`), `H3` (`45/96`), `K07`, `K12` syarat (c):** Generator tridiagonal `G1`/`G4` memiliki entri luar-diagonal $Q_{ij} = 0$ (tepat di batas kerucut embeddable), sehingga fluktuasi sampling kohort membuat $\log(\hat{P})$ melanggar non-negativitas hampir 100% pada $K \ge 6$ bahkan di $N = 10^6$. Bukan bug `logm`.
2. **`day022i` `H1` (`108` set pada batas `1.000`), `H3` (`26,39%`), `H4` (`43,61%`), `H9` (`58.386` gagal bernoise), `H10` (`2` set tak konvergen pada iter=1000):** Batas `1.000` iterasi terkunci di `SPEC.md` (seluruh 108 set terbukti sah konvergen dalam `1.002`–`5.701` iterasi di `diagnostics.json`); ketidakmonotonan `H3`/`H4` adalah sifat analitik $g'(\sigma^*)$ saat $L < 1$.
3. **`day022j` `H7` (`572` pelanggaran) & `MX_SKIP_NO_PATIENT` (`hits = 0`):** Pada `286` konfigurasi `W=0, n_e=0`, `wait(0) = R > 0` secara sah menghasilkan `EQ_UNIQ_NORUN` & `MX_NONE` (`SPEC.md` lupa mengecualikan `n_e = 0`). `MX_SKIP_NO_PATIENT` tak terjangkau karena grid mengiterasi `n_e <= N-1`.
4. **`day022h` `H5` (`69/90 = 76,67%`):** Sifat matematis asli penghalang de Finetti pada $\delta/\lambda \le 0,025$ di mana $b^*(\theta)$ memuncak lalu sedikit menurun pada $\theta \in [1, 4]$.
5. **`day022d` `A10` (`max z = 5,55`), `H4` (`hampa`, `|d| > 50`), `H10` (`1,00`), `H13` (`rr_s2 ≈ rr_s1`), `K14` (`sebagian`):** `A10` terbentur kontradiksi 1-df internal di `SPEC.md` terkunci (`S = X^T X/T` vs `(T-2)/(T-N-1)`); `H4`, `H10`, `H13` adalah hasil matematis jujur tanpa melonggarkan `SPEC.md`.
6. **`day022f` `H6` (`acc50 = 0,9597 < acc200 = 0,9656`):** Sifat nyata bias kord KRD pada `(L2, A2)` yang kalah oleh suku konveksitas pada guncangan besar.
7. **`day022e` kode dan keluaran:** Seluruh `14/14` kriteria sudah `tercapai`; tidak dijalankan ulang.

---

## Bagian 2 (sesi day023a)

Audit ulang menyeluruh, uji regresi berpasangan, uji reproduksi ke `/tmp`, audit standar/dokumen `22a`–`22k`, dan verifikasi klaim Bagian 1.

### Baseline Sebelum Audit `day023a` (`HEAD = 9eb1f011cc`)

| Sesi | `spec_sha256` (12 hex awal) | `grid_checksum_fnv1a` | Kriteria | Runtime (`results.json`) |
|---|---|---|---|---|
| `day022g` | `d3d26a490503` | `53eeac84480c13f6` | `12/0/2/0` | `2,885 s` (2w) |
| `day022h` | `e46e13cd02c4` | `42cd668aa4bbcb92` | `13/0/1/0` | `3,845 s` (2w) |
| `day022i` | `a156e2087c4f` | `e96fc4e6adf9b410` | `9/0/5/0` | `36,746 s` (4w) |
| `day022j` | `2e700696c16e` | `ef1071e8b7460799` | `13/0/1/0` | `3,805 s` (2w) |
| `day022k` | `625a78172bef` | `449105f8fe567dd2` | `12/0/2/0` | `5,061 s` (2w) |

### Tabel Tindak Lanjut `G-01`–`G-08`

| Butir | Proyek | Klasifikasi | Temuan & Bukti Diagnosis | Tindakan | Sebelum → Sesudah | Status |
|---|---|---|---|---|---|---|
| **G-01** | `day022k` | *Dugaan hipotesis yang meleset* + *dokumen* | (a) Rekomputasi Welford independen pada sel gagal `N06_B02_P0_A0_T01` (`n=6, α=0,3`): `se = seW = 0,009544` (`|se-seW| = 2,95e-17`, nol bug SE), `z = -2,8085` vs `z_crit = 2,807034` (terpaut `0,0015` SE; skewness `+0,414`), terkopel CRN di `8` nilai `b` (`184/192 = 95,83%`). Uji independen `R = 100.000` memberi `emp = 0,782803` vs `teori = 0,782022` (`z = +0,7868`), membuktikan nol bias sampler. (b) Seluruh `8` pelanggaran `H8` (`N02_B00..B07_P3_A1_T01`) adalah $n=2$ dengan prior `spike = (0,5; 0,5) == uniform` (kasus terdegenerasi). | Dicatat sebagai errata di `day022k_quant_forum-lmsr.md` tanpa mengubah kode, seed, atau ambang SPEC; perbaiki typo nama fungsi `BuildAllSpecs` → `BuildFullSpecs`. | `12/0/2/0` (tetap); checksum `449105f8fe567dd2` tetap. | `bukan bug (didokumentasikan)` |
| **G-02** | `day022i` | *Bukan regresi* + *dokumen* | (a) `A4`: pada seluruh `43.092` set FP konvergen, `max |FP - Newton2D| = 3,191e-10` (`0` melebihi `1e-6`); `Newton2D` vs kebenaran maks `1,493e-9` di seluruh `43.200` set. Ketidaksepakatan `A4 = 0,1282` berasal murni dari `62` di antara `108` set lambat sah (`worst = L30_S01_T00_R00`) yang terpotong plafon `1.000` iterasi SPEC. (b) **Uji regresi** pada `2.000` set tetap (`idx = 0, 21, …, 41979`, `200.000` penyelesaian pada `ν = 0,10` dengan RNG identik, `5e3310dbdf` vs `HEAD`): `bothConv = 199.729`, `bothFail = 51`, `oldConvNewFail = 220`, `oldFailNewConv = 0`. Seluruh **`220/220` (`100%`)** `oldConvNewFail` adalah **konvergensi palsu** di kode lama (residu Merton `> 1e-6`, `179` di antaranya `N(d1) < 1e-12` berhenti di `iter=2` dengan `sigV=0, res=+Inf`), dan **`0/220` regresi sejati**. (c) Dua pelanggaran `H10` ($\kappa \in \{7,3; 0,2\}$): `L28_S01_T00_R02` (`maxRelErr = 2,280e-8`) dan `L28_S01_T00_R03` (`5,426e-8`), keduanya non-konvergen pada `iter = 1000`. | Dicatat sebagai errata lengkap di `day022i_quant_hyangyak-kmv.md` tanpa mengubah kode atau plafon `1.000` SPEC. | `9/0/5/0` (tetap); `0` regresi pada `200.000` uji. | `bukan bug (didokumentasikan)` |
| **G-03** | `22g`–`22k` | *Verifikasi* | Full run ulang ke `/tmp/repro_*`: `22g` (`53eeac84480c13f6`, `2,920 s`), `22h` (`42cd668aa4bbcb92`, `3,805 s`), `22i` (`e96fc4e6adf9b410`, `36,671 s`), `22j` (`ef1071e8b7460799`, `3,836 s`), `22k` (`449105f8fe567dd2`, `5,098 s`) — seluruh `5/5` identik bit-demi-bit pada `grid_checksum_fnv1a`, `criteria_summary`, dan seluruh JSON non-runtime. | Tidak ada perubahan kode. | `5/5` identik penuh. | `tidak ada temuan` |
| **G-04** | `22a`–`22k` | *Audit* | `check_project_standard.py` `0` pelanggaran pada `11/11` proyek (`22a`–`22k`); `check_docs.py` `0`; `build_book_data.py --check` `0 errors`; baris README `155`–`165` (`154` = `21p`) berurutan; seluruh nama berkas `day022*` sesuai format; `0` sisa nama proyek lain; seluruh `44` commit memakai `Orls967 <2410817210017@mhs.ulm.ac.id>` dengan `0` `claude`/`co-authored`; jumlah commit tiap sesi (`2`–`6`) dalam batas kartu. | Tidak ada perubahan kode. | `11/11` bersih. | `tidak ada temuan` |
| **G-05** | `22a`–`22k` | *Audit* | Skrip pemeriksa `/tmp` memverifikasi `spec_sha256` penuh, `grid_checksum_fnv1a`, `logic_lines_{total,catalog,non_catalog}`, runtime, dan RSS puncak pada seluruh `11/11` dokumen penjelasan `22a`–`22k` (`miss = []`, `in_doc = True` di semua sesi). | Tidak ada dokumen tidak sinkron. | `11/11` sinkron. | `tidak ada temuan` |
| **G-06** | `22d`, `22i` | *Optimasi* | Profil CPU tunggal pada `day022i` (`36,75 s`, 4w): `81,9%` CPU berada di panggilan transendental IEEE-754 tak tereduksi (`math.Erfc` `38,2%`, `math.Exp` `24,1%`, `math.Log` `19,6%`) di dalam `solveVFast`, sedangkan pembagian kerja `RunGrid` sudah strided lintas 4 worker dan nol alokasi loop panas (`2,18×` lebih cepat dari `80,21 s`). `day022d` (`110,35 s` 4w, setara `~57 s` 8w) tidak diubah kodenya dan tidak dijalankan ulang sesuai aturan. | Tidak mengubah kode demi menjaga presisi IEEE-754 dan checksum identik. | Runtime `22i` `36,75 s`, `22d` `110,35 s` (tetap). | `bukan bug (didokumentasikan)` |
| **G-07** | `day022_fixes.md` | *Dokumen* | Cocokkan seluruh angka Bagian 1 terhadap `git show 5e3310dbdf:outputs/day022*/results.json` dan `HEAD`: semua hash, kriteria, dan `spec_sha256` cocok 100%; ditemukan 2 salah pembulatan ganda `0,01 s` (`22h`: `3,8446 s` tertulis `3,85 s`; `22j`: `3,8049 s` tertulis `3,81 s`). | Koreksi kedua angka menjadi `3,84 s` dan `3,80 s`. | `2` pembulatan dikoreksi. | `diperbaiki` |
| **G-08** | Dokumen | *Dokumen* | Menambahkan `Bagian 2 (sesi day023a)` di `docs/analisis/day022_fixes.md`, errata di `day022i`/`day022k`, dan entri `docs/CHANGELOG.md`; `update_readme.py`, `check_docs.py`, `build_book_data.py --check` lulus. | Diterapkan & diverifikasi. | `0` pelanggaran. | `diperbaiki` |

---

## Bagian 3 (sesi day023b)

Audit ulang menyeluruh, verifikasi independen Python/NumPy pada `day023a` (`H-01`), uji reproduksi `6` proyek ke `/tmp`, audit standar/dokumen/commit `22a`–`23a`, dan verifikasi klaim Bagian 1–2.

### Baseline Sebelum Audit `day023b` (`HEAD = 052bd10ac8`)

| Sesi | `spec_sha256` (12 hex awal) | `grid_checksum_fnv1a` | Kriteria | Runtime (`results.json`) |
|---|---|---|---|---|
| `day022g` | `d3d26a490503` | `53eeac84480c13f6` | `12/0/2/0` | `2,885 s` (2w) |
| `day022h` | `e46e13cd02c4` | `42cd668aa4bbcb92` | `13/0/1/0` | `3,845 s` (2w) |
| `day022i` | `a156e2087c4f` | `e96fc4e6adf9b410` | `9/0/5/0` | `36,746 s` (4w) |
| `day022j` | `2e700696c16e` | `ef1071e8b7460799` | `13/0/1/0` | `3,805 s` (2w) |
| `day022k` | `625a78172bef` | `449105f8fe567dd2` | `12/0/2/0` | `5,061 s` (2w) |
| `day023a` | `9cb212dfbc61` | `26bf4f681a096f08` | `11/0/3/0` | `9,917 s` (2w) |

### Tabel Tindak Lanjut `H-01`–`H-08`

| Butir | Proyek | Klasifikasi | Temuan & Bukti Diagnosis | Tindakan | Sebelum → Sesudah | Status |
|---|---|---|---|---|---|---|
| **H-01** | `day023a` | *Dugaan hipotesis yang meleset* | (a) Implementasi ulang independen Python/NumPy pada `12` run gagal `H1` ($\lambda=0,02$, `N08..N15`) cocok dengan Go hingga `1,23e-5` (efek pelenyapan `WinProbPowerDiff` pada `pb` kecil vs `WinProbSum` bebas pelenyapan; mayoritas `<= 4,6e-12`). Ekstrapolasi hingga $T = 5.000$ ronde tetap mempertahankan `osc = 0,0010–0,0116`, membuktikan sebab **(iii) sifat model kisi diskret** pada $n\cdot\alpha \ge 15$, bukan bug definisi `converged` dan bukan sisa transien. (b) Pada `H9` ($n=2,\alpha=1$), seluruh `26/84` pelanggaran berasal dari `S1`/`S2` pada $\lambda \ge 0,10$ (siklus cobweb diskret sejati; cocok dengan NumPy hingga `4,75e-12` di $\lambda \ge 0,5$), sedangkan `S0` lulus `28/28` dan $\lambda \le 0,05$ lulus `36/36`. (c) `K12` `main_claim_failed = true` konsisten penuh dengan `H1`. | Dicatat sebagai errata di `day023a_quant_pnyx-bidding.md` tanpa mengubah kode atau SPEC. | `11/0/3/0` tetap; checksum `26bf4f681a096f08` tetap. | `bukan bug (didokumentasikan)` |
| **H-02** | `day023a` | *Dokumen* | `day023a_quant_pnyx-bidding.md` melaporkan `H1`, `H2`, `H9`, `K12` apa adanya, tautan di `docs/project-explanations/README.md` benar, seluruh angka cocok dengan `results.json`, dan `0` sisa kata `Forum`/`LMSR`. | Tambah catatan errata hasil verifikasi `H-01`. | `0` pelanggaran. | `tidak ada temuan` |
| **H-03** | `22g`–`23a` | *Verifikasi* | Full run ulang ke `/tmp/repro_*`: `22g` (`53eeac84480c13f6`, `2,955 s`), `22h` (`42cd668aa4bbcb92`, `3,798 s`), `22i` (`e96fc4e6adf9b410`, `36,538 s`), `22j` (`ef1071e8b7460799`, `3,909 s`), `22k` (`449105f8fe567dd2`, `5,061 s`), `23a` (`26bf4f681a096f08`, `9,745 s`) — seluruh `6/6` identik bit-demi-bit pada `grid_checksum_fnv1a`, `criteria_summary`, dan JSON non-runtime. | Tidak ada perubahan kode. | `6/6` identik penuh. | `tidak ada temuan` |
| **H-04** | `22a`–`23a` | *Audit* | `check_project_standard.py` `0` pelanggaran pada `12/12` proyek (`22a`–`23a`), `check_docs.py` `0`, `build_book_data.py --check` `0 errors`; baris README `155`–`166` (`152` = `21n`) berurutan; `0` sisa nama proyek lain; seluruh commit `22a`–`23a` memakai `Orls967 <2410817210017@mhs.ulm.ac.id>`, `0` `claude`/`co-authored`, dan dalam batas kartu. | Catat tabel jarak waktu commit `22k`–`23a` di bawah. | `12/12` bersih. | `tidak ada temuan` |
| **H-05** | `22a`–`23a` | *Audit* | Pemeriksa `/tmp` memverifikasi `spec_sha256` penuh, `grid_checksum_fnv1a`, `logic_lines_total`, runtime, dan RSS puncak pada `12/12` dokumen penjelasan (`miss = []`). | Tidak ada dokumen tidak sinkron. | `12/12` sinkron. | `tidak ada temuan` |
| **H-06** | `22d`, `22i` | *Optimasi* | Profil `22i` (`36,75 s`, 4w) didominasi `81,9%` panggilan transendental IEEE-754 (`math.Erfc`, `math.Exp`, `math.Log`) di `solveVFast` dengan argumen kontinu; tidak ada optimasi murni tanpa risiko mengubah ULP/`grid_checksum_fnv1a`. `22d` (`110,35 s` 4w) tidak diubah kodenya dan tidak dijalankan ulang. | Kode dipertahankan agar `grid_checksum_fnv1a` tetap identik. | Runtime `22i` `36,75 s`, `22d` `110,35 s` tetap. | `bukan bug (didokumentasikan)` |
| **H-07** | `day022_fixes.md` | *Verifikasi* | Seluruh baris Bagian 1 dan Bagian 2 (`G-01`–`G-08`) dicocokkan dengan `outputs/day022*/results.json` dan `day023a/results.json`; semua angka, hash, dan kriteria cocok 100%. | Tidak ada klaim salah. | 100% cocok. | `tidak ada temuan` |
| **H-08** | Dokumen | *Dokumen* | Menambahkan `Bagian 3 (sesi day023b)` di `docs/analisis/day022_fixes.md`, errata `H-01` di `day023a`, dan entri `docs/CHANGELOG.md`; `update_readme.py`, `check_docs.py`, `build_book_data.py --check` lulus. | Diterapkan & diverifikasi. | `0` pelanggaran. | `diperbaiki` |

### Jarak Waktu Commit per Sesi (`22k`–`23a`, Informatif dari `git log`)

| Sesi | Jumlah Commit | Commit Pertama (`+0800`) | Commit Terakhir (`+0800`) | Rentang Waktu |
|---|---:|---|---|---|
| `day022k` | `5` (`4a1a5f90e0`..`9eb1f011cc`) | `2026-12-11 23:47:43` | `2026-12-11 23:58:34` | `10 mnt 51 dtk` |
| `day023a` | `5` (`3899f494aa`..`052bd10ac8`) | `2026-12-12 03:24:42` | `2026-12-12 03:34:15` | `9 mnt 33 dtk` |

---

## Bagian 4 (sesi day023c)

Audit ulang menyeluruh, verifikasi independen Python atas `day023b` (`I-01`), uji reproduksi `7` proyek ke `/tmp`, audit standar/dokumen/commit `22a`–`23b`, dan verifikasi klaim Bagian 1–3.

### Baseline Sebelum Audit `day023c` (`HEAD = caceb3881f`)

| Sesi | `spec_sha256` (12 hex awal) | `grid_checksum_fnv1a` | Kriteria | Runtime (`results.json`) |
|---|---|---|---|---|
| `day022g` | `d3d26a490503` | `53eeac84480c13f6` | `12/0/2/0` | `2,885 s` (2w) |
| `day022h` | `e46e13cd02c4` | `42cd668aa4bbcb92` | `13/0/1/0` | `3,845 s` (2w) |
| `day022i` | `a156e2087c4f` | `e96fc4e6adf9b410` | `9/0/5/0` | `36,746 s` (4w) |
| `day022j` | `2e700696c16e` | `ef1071e8b7460799` | `13/0/1/0` | `3,805 s` (2w) |
| `day022k` | `625a78172bef` | `449105f8fe567dd2` | `12/0/2/0` | `5,061 s` (2w) |
| `day023a` | `9cb212dfbc61` | `26bf4f681a096f08` | `11/0/3/0` | `9,917 s` (2w) |
| `day023b` | `038f619dd392` | `9770b726adb36fa9` | `14/0/0/0` | `1,980 s` (2w) |

### Tabel Tindak Lanjut `I-01`–`I-08`

| Butir | Proyek | Klasifikasi | Temuan & Bukti Diagnosis | Tindakan | Sebelum → Sesudah | Status |
|---|---|---|---|---|---|---|
| **I-01** | `day023b` | *Verifikasi* | Seluruh `14/14` kriteria, `10/10` jangkar, dan `10/10` hipotesis berstatus `tercapai`: (a) `H9` `max_dv_opt=0`, `max_dv_gi=0`; (b) `A4` (`β=0,9, D=250`) = `0,702889` (`abs_err=1,081e-5 <= 3e-4`); (c) `H6` `432/432` (`max_gap_gi=1,207e-5`), `H7` `432/432` (`max_gap_gr=0,07495`), `H10` `2.411/2.411` (`max_diff=1,776e-15 <= 1e-8`); (d) implementasi ulang independen Python pada `24` sel indeks cocok hingga `4,849e-11 <= 1e-9` dan pada `6` sel kebijakan `N=24` hingga `4,93e-10 <= 1e-9`; (e) `check_project_standard.py` `0` pelanggaran. | Tidak ada bug; seluruh hasil terkonfirmasi. | `14/0/0/0` (tetap). | `tidak ada temuan` |
| **I-02** | `day023b` | *Dokumen* | `day023b_quant_mesta-gittins.md` melaporkan seluruh angka identik dengan `results.json`, tautan `docs/project-explanations/README.md` benar, dan `0` sisa kata `Pnyx`/`lelang`/`auction`/`kappa`. | Tidak ada perubahan. | `0` pelanggaran. | `tidak ada temuan` |
| **I-03** | `22g`–`23b` | *Verifikasi* | Full run ulang ke `/tmp/repro_*`: `22g` (`53eeac84480c13f6`, `3,058 s`), `22h` (`42cd668aa4bbcb92`, `4,027 s`), `22i` (`e96fc4e6adf9b410`, `37,253 s`), `22j` (`ef1071e8b7460799`, `3,952 s`), `22k` (`449105f8fe567dd2`, `5,144 s`), `23a` (`26bf4f681a096f08`, `9,854 s`), `23b` (`9770b726adb36fa9`, `1,945 s`) — seluruh `7/7` identik bit-demi-bit pada `grid_checksum_fnv1a`, `criteria_summary`, dan JSON non-runtime. | Tidak ada perubahan kode. | `7/7` identik penuh. | `tidak ada temuan` |
| **I-04** | `22a`–`23b` | *Audit* | `check_project_standard.py` `0` pelanggaran pada `13/13` proyek (`22a`–`23b`), `check_docs.py` `0`, `build_book_data.py --check` `0 errors`; baris README `155`–`167` (`152`=`21n`) berurutan; `0` sisa nama proyek lain; seluruh commit `22a`–`23b` memakai `Orls967 <2410817210017@mhs.ulm.ac.id>`, `0` `claude`/`co-authored`, dan dalam batas kartu. | Catat tabel jarak waktu commit `23a`–`23b`. | `13/13` bersih. | `tidak ada temuan` |
| **I-05** | `22a`–`23b` | *Audit* | Pemeriksa `/tmp` memverifikasi `spec_sha256` penuh, `grid_checksum_fnv1a`, `logic_lines_total`, runtime, dan RSS puncak pada `13/13` dokumen penjelasan (`miss = []`). | Tidak ada dokumen tidak sinkron. | `13/13` sinkron. | `tidak ada temuan` |
| **I-06** | `22d`, `22i`, `23b` | *Optimasi* | `23b` hanya `1,98 s` (`<= 30 s`, jauh di bawah target); `22i` (`36,75 s`) tetap didominasi `81,9%` panggilan transendental IEEE-754 kontinu tanpa optimasi murni bebas risiko ubah checksum; `22d` (`110,35 s` 4w) tidak diubah dan tidak dijalankan ulang. | Kode dipertahankan agar `grid_checksum_fnv1a` tetap identik. | Runtime seluruhnya tetap. | `bukan bug (didokumentasikan)` |
| **I-07** | `day022_fixes.md` | *Verifikasi* | Seluruh baris Bagian 1, 2, dan 3 cocok 100% dengan `results.json` dan `git log`. | Tidak ada klaim salah. | 100% cocok. | `tidak ada temuan` |
| **I-08** | Dokumen | *Dokumen* | Menambahkan `Bagian 4 (sesi day023c)` di `docs/analisis/day022_fixes.md` dan entri `docs/CHANGELOG.md`; `update_readme.py`, `check_docs.py`, `build_book_data.py --check` lulus. | Diterapkan & diverifikasi. | `0` pelanggaran. | `diperbaiki` |

### Jarak Waktu Commit per Sesi (`23a`–`23b`, Informatif dari `git log`)

| Sesi | Jumlah Commit | Commit Pertama (`+0800`) | Commit Terakhir (`+0800`) | Rentang Waktu |
|---|---:|---|---|---|
| `day023a` | `5` (`3899f494aa`..`052bd10ac8`) | `2026-12-12 03:24:42` | `2026-12-12 03:34:15` | `9 mnt 33 dtk` |
| `day023b` | `5` (`aa554dbc9b`..`caceb3881f`) | `2026-12-12 15:48:14` | `2026-12-12 15:52:25` | `4 mnt 11 dtk` |

---

## Bagian 5 (sesi `day023d`): Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`23c`

### Baseline Sebelum Audit `day023d` (`HEAD = 1dfa98f3ce`)

| Sesi | `spec_sha256` (12 hex awal) | `grid_checksum_fnv1a` | Kriteria | Runtime (`results.json`) |
|---|---|---|---|---|
| `day022g` | `d3d26a490503` | `53eeac84480c13f6` | `12/0/2/0` | `2,885 s` (2w) |
| `day022h` | `e46e13cd02c4` | `42cd668aa4bbcb92` | `13/0/1/0` | `3,845 s` (2w) |
| `day022i` | `a156e2087c4f` | `e96fc4e6adf9b410` | `9/0/5/0` | `36,746 s` (4w) |
| `day022j` | `2e700696c16e` | `ef1071e8b7460799` | `13/0/1/0` | `3,805 s` (2w) |
| `day022k` | `625a78172bef` | `449105f8fe567dd2` | `12/0/2/0` | `5,061 s` (2w) |
| `day023a` | `9cb212dfbc61` | `26bf4f681a096f08` | `11/0/3/0` | `9,917 s` (2w) |
| `day023b` | `038f619dd392` | `9770b726adb36fa9` | `14/0/0/0` | `1,980 s` (2w) |
| `day023c` | `89eafc3f7def` | `5141ab3182642bfe` | `14/0/0/0` | `0,631 s` (2w) |

### Tabel Tindak Lanjut `J-01`–`J-08`

| Butir | Proyek | Klasifikasi | Temuan & Bukti Diagnosis | Tindakan | Sebelum → Sesudah | Status |
|---|---|---|---|---|---|---|
| **J-01** | `day023c` | *Verifikasi* | Seluruh `14/14` kriteria, `10/10` jangkar, dan `10/10` hipotesis `tercapai`: (a) `H6` `770/792 = 97,22% >= 95%`, tepat `22` sel `mu=0,05` berprior ekstrem (`GM_M01_P00_Q0_V1` dkk., `ratio=2,83..3,07`) melebar sementara; (b) `H3` `0` pelanggaran; (c) `A5` `0,7933 <= 2,6901`; (d) `H8` `33/33`, `H7` `0` pelanggaran; (e) implementasi ulang Python di `/tmp` pada `24` sel (`t ∈ {1,10,100,300}`) cocok hingga `max_ask=4,678e-11`, `max_bid=4,973e-11`, `max_post=4,701e-11 <= 1e-9`; (f) `check_project_standard.py` `0` pelanggaran. | Tidak ada bug; hasil terkonfirmasi. | `14/0/0/0` (tetap). | `tidak ada temuan` |
| **J-02** | `day023c` | *Dokumen* | `day023c_quant_koinonia-glosten.md` memuat `0` sisa kata `Mesta`/`Gittins`/`bandit`, seluruh angka cocok dengan `results.json`, tautan README benar. | Tidak ada sisa templat. | `0` pelanggaran. | `tidak ada temuan` |
| **J-03** | `22g`–`23c` | *Verifikasi* | Full run ulang ke `/tmp/repro_*`: `22g` (`53eeac84480c13f6`, `3,21 s`), `22h` (`42cd668aa4bbcb92`, `3,87 s`), `22i` (`e96fc4e6adf9b410`, `67,57 s` 2w), `22j` (`ef1071e8b7460799`, `3,90 s`), `22k` (`449105f8fe567dd2`, `5,30 s`), `23a` (`26bf4f681a096f08`, `9,89 s`), `23b` (`9770b726adb36fa9`, `2,03 s`), `23c` (`5141ab3182642bfe`, `0,69 s`) — seluruh `8/8` identik pada `grid_checksum_fnv1a` & `criteria_summary`. | Tidak ada perubahan kode. | `8/8` identik penuh. | `tidak ada temuan` |
| **J-04** | `22a`–`23c` | *Audit* | `check_project_standard.py` `0` pelanggaran pada `12/12` proyek quant pasca-standar `22d`–`23c` (`22b`/`22c` proyek sim pra-QNT-17), `check_docs.py` `0`, `build_book_data.py --check` `0 errors`; baris README `154`–`168` berurutan; seluruh commit `22a`–`23c` memakai `Orls967 <2410817210017@mhs.ulm.ac.id>`, `0` `claude`/`co-authored`, dan `<= 5` commit/sesi. | Catat tabel jarak waktu commit `23a`–`23c`. | `12/12` bersih. | `tidak ada temuan` |
| **J-05** | `22a`–`23c` | *Dokumen* | Pemeriksa `/tmp` menemukan `spec_sha256` penuh belum ditulis eksplisit di `day023c_quant_koinonia-glosten.md` (seluruh `13` sesi lainnya sinkron `miss = []`). | Menambahkan `spec_sha256` penuh ke Bagian 1 dokumen `23c`. | `13/14` → `14/14` sinkron. | `diperbaiki` |
| **J-06** | `22d`, `22i` | *Optimasi* | `22i` (`36,75 s` 4w) tetap didominasi transendental IEEE-754 tanpa optimasi murni bebas risiko ubah checksum; `22d` (`110,35 s` 4w) tidak diubah dan tidak dijalankan ulang. | Kode dipertahankan demi integritas checksum. | Runtime seluruhnya tetap. | `bukan bug (didokumentasikan)` |
| **J-07** | `day022_fixes.md` | *Verifikasi* | Seluruh checksum dan klaim Bagian 1–4 cocok 100% dengan `outputs/*/results.json` (`1cc53cd1bae9dee0`..`9770b726adb36fa9`). | Tidak ada klaim salah. | 100% cocok. | `tidak ada temuan` |
| **J-08** | Dokumen | *Dokumen* | Menambahkan `Bagian 5 (sesi day023d)` di `docs/analisis/day022_fixes.md` dan entri `docs/CHANGELOG.md`; `update_readme.py`, `check_docs.py`, `build_book_data.py --check` lulus. | Diterapkan & diverifikasi. | `0` pelanggaran. | `diperbaiki` |

### Jarak Waktu Commit per Sesi (`23a`–`23c`, Informatif dari `git log`)

| Sesi | Jumlah Commit | Commit Pertama (`+0800`) | Commit Terakhir (`+0800`) | Rentang Waktu |
|---|---:|---|---|---|
| `day023a` | `5` (`3899f494aa`..`052bd10ac8`) | `2026-12-12 03:24:42` | `2026-12-12 03:34:15` | `9 mnt 33 dtk` |
| `day023b` | `5` (`aa554dbc9b`..`caceb3881f`) | `2026-12-12 15:48:14` | `2026-12-12 15:52:25` | `4 mnt 11 dtk` |
| `day023c` | `5` (`ee78cbf8a7`..`1dfa98f3ce`) | `2026-12-12 16:18:33` | `2026-12-12 16:24:28` | `5 mnt 55 dtk` |

---

## Bagian 6 (sesi `day023e`): Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`23d`

### Baseline Sebelum Audit `day023e` (`HEAD = c396c4500e`)

| Sesi | `spec_sha256` (12 hex awal) | `grid_checksum_fnv1a` | Kriteria | Runtime (`results.json`) |
|---|---|---|---|---|
| `day022g` | `d3d26a490503` | `53eeac84480c13f6` | `12/0/2/0` | `2,885 s` (2w) |
| `day022h` | `e46e13cd02c4` | `42cd668aa4bbcb92` | `13/0/1/0` | `3,845 s` (2w) |
| `day022i` | `a156e2087c4f` | `e96fc4e6adf9b410` | `9/0/5/0` | `36,746 s` (4w) |
| `day022j` | `2e700696c16e` | `ef1071e8b7460799` | `13/0/1/0` | `3,805 s` (2w) |
| `day022k` | `625a78172bef` | `449105f8fe567dd2` | `12/0/2/0` | `5,061 s` (2w) |
| `day023a` | `9cb212dfbc61` | `26bf4f681a096f08` | `11/0/3/0` | `9,917 s` (2w) |
| `day023b` | `038f619dd392` | `9770b726adb36fa9` | `14/0/0/0` | `1,980 s` (2w) |
| `day023c` | `89eafc3f7def` | `5141ab3182642bfe` | `14/0/0/0` | `0,631 s` (2w) |
| `day023d` | `231ac6ce382b` | `8d1436f18fad24c4` | `14/0/0/0` | `2,089 s` (2w) |

### Tabel Tindak Lanjut `K-01`–`K-08`

| Butir | Proyek | Klasifikasi | Temuan & Bukti Diagnosis | Tindakan | Sebelum → Sesudah | Status |
|---|---|---|---|---|---|---|
| **K-01** | `day023d` | *Verifikasi* | Seluruh `14/14` kriteria, `10/10` jangkar, dan `10/10` hipotesis `tercapai`: (a) `H4` `12/12 = 100%`, `H7` `11/12 = 91,67%` (hanya `rho=0,6, T=400` seri `0,2708 == 0,2708`); (b) `H6` `142/144 = 98,61%` (hanya `DG_R2_S0_T2` dataset `4` & `14`), `H10` `0/24 = 0%`; (c) `H5` `0` pelanggaran; (d) `A7` `9,263e-10 <= 1e-8`, `A8` `1,3112 <= 2,6901`; (e) implementasi ulang Python `/tmp` pada `6` dataset cocok eksak (`max_ll=4,936e-8`, `max_errA=4,405e-11`, `max_it=0`); (f) `check_project_standard.py` `0` pelanggaran. | Tidak ada bug; seluruh hasil terkonfirmasi. | `14/0/0/0` (tetap). | `tidak ada temuan` |
| **K-02** | `day023d` | *Dokumen* | `day023d_quant_dougong-baumwelch.md` memuat `0` sisa `Koinonia`/`Glosten`/`spread`/`Mesta`/`Gittins`, angka cocok dengan `results.json`, tautan README benar. | Tidak ada perubahan. | `0` pelanggaran. | `tidak ada temuan` |
| **K-03** | `22g`–`23d` | *Verifikasi* | Full run ulang ke `/tmp/repro_*`: `22g` (`53eeac84480c13f6`, `3,58 s`), `22h` (`42cd668aa4bbcb92`, `4,13 s`), `22i` (`e96fc4e6adf9b410`, `70,39 s` 2w), `22j` (`ef1071e8b7460799`, `4,07 s`), `22k` (`449105f8fe567dd2`, `5,32 s`), `23a` (`26bf4f681a096f08`, `9,90 s`), `23b` (`9770b726adb36fa9`, `1,99 s`), `23c` (`5141ab3182642bfe`, `0,69 s`), `23d` (`8d1436f18fad24c4`, `2,44 s`) — seluruh `9/9` identik pada `grid_checksum_fnv1a` & `criteria_summary`. | Tidak ada perubahan kode. | `9/9` identik penuh. | `tidak ada temuan` |
| **K-04** | `22a`–`23d` | *Audit* | `check_project_standard.py` `0` pelanggaran pada `13/13` proyek quant pasca-standar `22d`–`23d`, `check_docs.py` `0`, `build_book_data.py --check` `0 errors`; baris README `154`–`169` berurutan; seluruh commit memakai `Orls967 <2410817210017@mhs.ulm.ac.id>`, `0` `claude`/`co-authored`, `<= 5` commit/sesi. | Catat tabel jarak waktu commit `23a`–`23d`. | `13/13` bersih. | `tidak ada temuan` |
| **K-05** | `22a`–`23d` | *Audit* | Pemeriksa `/tmp` memverifikasi sinkronisasi `spec_sha256` & `grid_checksum_fnv1a` pada seluruh `15/15` dokumen `22a`–`23d` (`miss = []`). | Tidak ada dokumen tidak sinkron. | `15/15` sinkron. | `tidak ada temuan` |
| **K-06** | `22d`, `22i` | *Optimasi* | `22i` (`36,75 s` 4w) didominasi transendental IEEE-754 tanpa optimasi murni bebas risiko ubah checksum; `22d` (`110,35 s` 4w) tak diubah. | Kode dipertahankan demi integritas checksum. | Runtime tetap. | `bukan bug (didokumentasikan)` |
| **K-07** | `day022_fixes.md` | *Verifikasi* | Seluruh klaim & checksum Bagian 1–5 cocok 100% dengan `outputs/*/results.json` & `git log`. | Tidak ada klaim salah. | 100% cocok. | `tidak ada temuan` |
| **K-08** | Dokumen | *Dokumen* | Menambahkan `Bagian 6 (sesi day023e)` di `docs/analisis/day022_fixes.md` dan entri `docs/CHANGELOG.md`; `update_readme.py`, `check_docs.py`, `build_book_data.py --check` lulus. | Diterapkan & diverifikasi. | `0` pelanggaran. | `diperbaiki` |

### Jarak Waktu Commit per Sesi (`23a`–`23d`, Informatif dari `git log`)

| Sesi | Jumlah Commit | Commit Pertama (`+0800`) | Commit Terakhir (`+0800`) | Rentang Waktu |
|---|---:|---|---|---|
| `day023a` | `5` (`3899f494aa`..`052bd10ac8`) | `2026-12-12 03:24:42` | `2026-12-12 03:34:15` | `9 mnt 33 dtk` |
| `day023b` | `5` (`aa554dbc9b`..`caceb3881f`) | `2026-12-12 15:48:14` | `2026-12-12 15:52:25` | `4 mnt 11 dtk` |
| `day023c` | `5` (`ee78cbf8a7`..`1dfa98f3ce`) | `2026-12-12 16:18:33` | `2026-12-12 16:24:28` | `5 mnt 55 dtk` |
| `day023d` | `5` (`d941106f26`..`c396c4500e`) | `2026-12-12 17:41:31` | `2026-12-12 17:46:37` | `5 mnt 06 dtk` |

---

## Bagian 7 (sesi `day023f`): Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`23e`

### Baseline Sebelum Audit `day023f` (`HEAD = 79ad343396`)

| Sesi | `spec_sha256` (12 hex awal) | `grid_checksum_fnv1a` | Kriteria | Runtime (`results.json`) |
|---|---|---|---|---|
| `day022g` | `d3d26a490503` | `53eeac84480c13f6` | `12/0/2/0` | `2,885 s` (2w) |
| `day022h` | `e46e13cd02c4` | `42cd668aa4bbcb92` | `13/0/1/0` | `3,845 s` (2w) |
| `day022i` | `a156e2087c4f` | `e96fc4e6adf9b410` | `9/0/5/0` | `36,746 s` (4w) |
| `day022j` | `2e700696c16e` | `ef1071e8b7460799` | `13/0/1/0` | `3,805 s` (2w) |
| `day022k` | `625a78172bef` | `449105f8fe567dd2` | `12/0/2/0` | `5,061 s` (2w) |
| `day023a` | `9cb212dfbc61` | `26bf4f681a096f08` | `11/0/3/0` | `9,917 s` (2w) |
| `day023b` | `038f619dd392` | `9770b726adb36fa9` | `14/0/0/0` | `1,980 s` (2w) |
| `day023c` | `89eafc3f7def` | `5141ab3182642bfe` | `14/0/0/0` | `0,631 s` (2w) |
| `day023d` | `231ac6ce382b` | `8d1436f18fad24c4` | `14/0/0/0` | `2,089 s` (2w) |
| `day023e` | `2a26a820eea1` | `6bf85e4de1636976` | `12/0/2/0` | `0,180 s` (2w) |

### Tabel Tindak Lanjut `L-01`–`L-08`

| Butir | Proyek | Klasifikasi | Temuan & Bukti Diagnosis | Tindakan | Sebelum → Sesudah | Status |
|---|---|---|---|---|---|---|
| **L-01** | `day023e` | *Dugaan hipotesis yang meleset* | `12/14` `tercapai`, `2` `belum tercapai` (`K09`, `K12`) karena `H6 = 13/18 = 72,22% < 75%`: (a) `k=1` menang di `(a=0,5, m=0,15, S=5, 9)` (saturasi kelas atas) dan `k=4` menang di `(a=1, m=0,08, S=14)` serta `(a=3, m=0,08, S=9, 14)` (frekuensi rendah, tangga tinggi); (b) `H7`, `H8`, `H10` seluruhnya `0` pelanggaran; (c) `A3 = 3,644e-12 <= 1e-7`, `A4 = 7,922e-12 <= 1e-8`; (e) rekomputasi Python `/tmp` pada `12` sel $\lambda$ & `6` sel portofolio cocok hingga `max_mc=4,923e-11`, `max_eta=5,118e-12`, `max_rc=4,657e-11`, `max_r2=3,904e-11 <= 1e-8`; (f) `check_project_standard.py` `0` pelanggaran. | Bukan bug; `H6` tetap `belum tercapai` apa adanya. | `12/0/2/0` (tetap). | `bukan bug (didokumentasikan)` |
| **L-02** | `day023e` | *Dokumen* | `day023e_quant_tulou-bonusmalus.md` memuat `0` sisa `Dougong`/`HMM`/`Baum-Welch`/`Viterbi`, kegagalan `H6` dilaporkan jujur, angka & tautan README cocok. | Tidak ada perubahan. | `0` pelanggaran. | `tidak ada temuan` |
| **L-03** | `22g`–`23e` | *Verifikasi* | Full run ulang ke `/tmp/repro_*`: `22g` (`53eeac84480c13f6`, `3,20 s`), `22h` (`42cd668aa4bbcb92`, `7,70 s`), `22i` (`e96fc4e6adf9b410`, `74,62 s` 2w), `22j` (`ef1071e8b7460799`, `4,70 s`), `22k` (`449105f8fe567dd2`, `5,60 s`), `23a` (`26bf4f681a096f08`, `10,53 s`), `23b` (`9770b726adb36fa9`, `2,12 s`), `23c` (`5141ab3182642bfe`, `0,73 s`), `23d` (`8d1436f18fad24c4`, `2,69 s`), `23e` (`6bf85e4de1636976`, `0,27 s`) — seluruh `10/10` identik. | Tidak ada perubahan kode. | `10/10` identik penuh. | `tidak ada temuan` |
| **L-04** | `22a`–`23e` | *Audit* | `check_project_standard.py` `0` pelanggaran pada `14/14` proyek quant pasca-standar `22d`–`23e`, `check_docs.py` `0`, `build_book_data.py --check` `0 errors`; baris README `154`–`170` berurutan; seluruh commit memakai `Orls967 <2410817210017@mhs.ulm.ac.id>`, `0` `claude`/`co-authored`, `<= 5` commit/sesi. | Catat tabel jarak waktu commit `23a`–`23e`. | `14/14` bersih. | `tidak ada temuan` |
| **L-05** | `22a`–`23e` | *Audit* | Pemeriksa `/tmp` memverifikasi sinkronisasi `spec_sha256` & `grid_checksum_fnv1a` pada seluruh `16/16` dokumen `22a`–`23e` (`miss = []`). | Tidak ada dokumen tidak sinkron. | `16/16` sinkron. | `tidak ada temuan` |
| **L-06** | `22d`, `22i` | *Optimasi* | `22i` (`36,75 s` 4w) didominasi transendental IEEE-754 tanpa optimasi murni bebas risiko ubah checksum; `22d` (`110,35 s` 4w) tak diubah. | Kode dipertahankan demi integritas checksum. | Runtime tetap. | `bukan bug (didokumentasikan)` |
| **L-07** | `day022_fixes.md` | *Verifikasi* | Seluruh klaim & checksum Bagian 1–6 cocok 100% dengan `outputs/*/results.json` & `git log`. | Tidak ada klaim salah. | 100% cocok. | `tidak ada temuan` |
| **L-08** | Dokumen | *Dokumen* | Menambahkan `Bagian 7 (sesi day023f)` di `docs/analisis/day022_fixes.md` dan entri `docs/CHANGELOG.md`; `update_readme.py`, `check_docs.py`, `build_book_data.py --check` lulus. | Diterapkan & diverifikasi. | `0` pelanggaran. | `diperbaiki` |

### Jarak Waktu Commit per Sesi (`23a`–`23e`, Informatif dari `git log`)

| Sesi | Jumlah Commit | Commit Pertama (`+0800`) | Commit Terakhir (`+0800`) | Rentang Waktu |
|---|---:|---|---|---|
| `day023a` | `5` (`3899f494aa`..`052bd10ac8`) | `2026-12-12 03:24:42` | `2026-12-12 03:34:15` | `9 mnt 33 dtk` |
| `day023b` | `5` (`aa554dbc9b`..`caceb3881f`) | `2026-12-12 15:48:14` | `2026-12-12 15:52:25` | `4 mnt 11 dtk` |
| `day023c` | `5` (`ee78cbf8a7`..`1dfa98f3ce`) | `2026-12-12 16:18:33` | `2026-12-12 16:24:28` | `5 mnt 55 dtk` |
| `day023d` | `5` (`d941106f26`..`c396c4500e`) | `2026-12-12 17:41:31` | `2026-12-12 17:46:37` | `5 mnt 06 dtk` |
| `day023e` | `5` (`22233c5266`..`79ad343396`) | `2026-12-12 23:21:14` | `2026-12-12 23:25:14` | `4 mnt 00 dtk` |


## Bagian 8 (sesi `day024a`): Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`23f`

Audit ulang menyeluruh atas seluruh temuan `M-01`–`M-08` dilaksanakan sebelum memulai proyek baru `day024a` (**Kaizen**, Q33). Tidak ditemukan regresi maupun ketidakcocokan checksum pada seluruh proyek yang diaudit ulang; seluruh `spec_sha256` tetap utuh.

| Butir | Sasaran | Klasifikasi | Diagnosis & Bukti | Perbaikan | Hasil Sebelum → Sesudah | Status |
|---|---|---|---|---|---|---|
| **M-01** | `day023f` (Wuxing, Go) | *Verifikasi* | `outputs/day023f/results.json`: `14/14` `tercapai`, `0` `sebagian`/`belum_tercapai`/`hampa`; seluruh `A1`–`A10` (`method` `independent_method`/`exact`) dan `H1`–`H10` `tercapai`. Rekomputasi Python independen di `/tmp` atas `18` sel dasar (`max_err = 4,641e-10 <= 1e-8`) dan `6` sel aditivitas (`max_err = 1,463e-09 <= 1e-8`) cocok. | Tidak diperlukan perbaikan kode. | `14/14` tetap `14/14`. | `tidak ada temuan` |
| **M-02** | `day023f` dokumen | *Dokumen* | `docs/project-explanations/day023f_quant_wuxing-entropic.md` diperiksa: `0` sisa `Tulou`/`bonus-malus`/`Loimaranta`, seluruh angka (`spec_sha256`, `grid_checksum_fnv1a`, runtime `3,190 dtk`, kriteria `14/14`) cocok dengan `results.json`. | Tidak diperlukan suntingan. | `0` ketidaksesuaian. | `tidak ada temuan` |
| **M-03** | `22g`–`23f` (11 proyek) | *Reproduksi* | Uji ulang full run ke `/tmp/repro_24a` dengan `nice -n 10` (`22g`: `3,04 s`, `53eeac84480c13f6`; `22h`: `4,55 s`, `42cd668aa4bbcb92`; `22i`: `39,07 s`, `e96fc4e6adf9b410`; `22j`: `4,02 s`, `ef1071e8b7460799`; `22k`: `5,33 s`, `449105f8fe567dd2`; `23a`: `9,99 s`, `26bf4f681a096f08`; `23b`: `2,10 s`, `9770b726adb36fa9`; `23c`: `0,71 s`, `5141ab3182642bfe`; `23d`: `2,56 s`, `8d1436f18fad24c4`; `23e`: `0,28 s`, `6bf85e4de1636976`; `23f`: `4,10 s`, `8a309e4c76dd228d`). | Seluruh `11/11` proyek cocok 100% checksum & ringkasan kriteria. | `11/11` identik. | `tidak ada temuan` |
| **M-04** | `22a`–`23f` | *Audit* | `check_project_standard.py` `0` pelanggaran pada `17/17` proyek (`22a`–`23f`), `check_docs.py` `0`, `build_book_data.py --check` `0 errors`; baris README `155`–`171` (`22a`–`23f`) berurutan; `0` sisa nama proyek lain antar dokumen; seluruh commit memakai `Orls967 <2410817210017@mhs.ulm.ac.id>`, `0` `claude`/`co-authored`, `<= 5` commit/sesi. | Catat tabel jarak waktu commit `23a`–`23f`. | `17/17` bersih. | `tidak ada temuan` |
| **M-05** | `22a`–`23f` | *Audit* | Pemeriksa `/tmp` memverifikasi sinkronisasi `spec_sha256` & `grid_checksum_fnv1a` pada seluruh `17/17` dokumen `22a`–`23f`. | Tidak ada dokumen tidak sinkron. | `17/17` sinkron. | `tidak ada temuan` |
| **M-06** | `22d`, `22i` | *Optimasi* | `22i` (`36,75 s` di `results.json` / `39,07 s` repro `2` worker) didominasi transendental IEEE-754 tanpa optimasi murni bebas risiko ubah checksum; `22d` (`110,35 s`) tak diubah. | Kode dipertahankan demi integritas checksum. | Runtime tetap. | `bukan bug (didokumentasikan)` |
| **M-07** | `day022_fixes.md` | *Verifikasi* | Seluruh klaim & checksum Bagian 1–7 cocok 100% dengan `outputs/*/results.json` & `git log`. | Tidak ada klaim salah. | 100% cocok. | `tidak ada temuan` |
| **M-08** | Dokumen | *Dokumen* | Menambahkan `Bagian 8 (sesi day024a)` di `docs/analisis/day022_fixes.md` dan entri `docs/CHANGELOG.md`; `update_readme.py`, `check_docs.py`, `build_book_data.py --check` lulus. | Diterapkan & diverifikasi. | `0` pelanggaran. | `diperbaiki` |

### Jarak Waktu Commit per Sesi (`23a`–`23f`, Informatif dari `git log`)

| Sesi | Jumlah Commit | Commit Pertama (`+0800`) | Commit Terakhir (`+0800`) | Rentang Waktu |
|---|---:|---|---|---|
| `day023a` | `5` | `2026-12-12 03:24:42` | `2026-12-12 03:34:15` | `9 mnt 33 dtk` |
| `day023b` | `5` | `2026-12-12 15:48:14` | `2026-12-12 15:52:25` | `4 mnt 11 dtk` |
| `day023c` | `5` | `2026-12-12 16:18:33` | `2026-12-12 16:24:28` | `5 mnt 55 dtk` |
| `day023d` | `5` | `2026-12-12 17:41:31` | `2026-12-12 17:46:37` | `5 mnt 06 dtk` |
| `day023e` | `5` | `2026-12-12 23:21:14` | `2026-12-12 23:25:14` | `4 mnt 00 dtk` |
| `day023f` | `5` | `2026-12-12 23:38:15` | `2026-12-12 23:43:58` | `5 mnt 43 dtk` |


## Bagian 9 (sesi `day024b`): Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`24a`

Audit ulang menyeluruh atas seluruh temuan `N-01`–`N-08` dilaksanakan sebelum memulai proyek baru `day024b` (**Jeong**, Q24). Tidak ditemukan regresi maupun ketidakcocokan checksum pada seluruh proyek yang diaudit ulang; seluruh `spec_sha256` tetap utuh.

| Butir | Sasaran | Klasifikasi | Diagnosis & Bukti | Perbaikan | Hasil Sebelum → Sesudah | Status |
|---|---|---|---|---|---|---|
| **N-01** | `day024a` (Kaizen, Go) | *Verifikasi* | `outputs/day024a/results.json`: `14/14` `tercapai`, `0` `sebagian`/`belum_tercapai`/`hampa`; `A1`–`A10` & `H1`–`H10` `tercapai` (`H4 = 106/108 = 0,9815`, `H5 = 78/81 = 0,9630`, `weibull_fail_frac` maks `0,0875` di `KZ_033`). Rekomputasi Python `/tmp` atas `6` sel × `400` replikasi (`2.400` dataset) cocok hingga `3,344e-13 <= 1e-9`. | Tidak diperlukan perbaikan kode. | `14/14` tetap `14/14`. | `tidak ada temuan` |
| **N-02** | `day024a` dokumen | *Dokumen* | `docs/project-explanations/day024a_quant_kaizen-hazard.md` diperiksa: `0` sisa `Wuxing`/`entropik`, seluruh angka cocok dengan `results.json`. | Tidak diperlukan suntingan. | `0` ketidaksesuaian. | `tidak ada temuan` |
| **N-03** | `22g`–`24a` (12 proyek) | *Reproduksi* | Uji ulang full run ke `/tmp/repro_24b` dengan `nice -n 10` (`22g`: `3,84 s`, `53eeac84480c13f6`; `22h`: `5,32 s`, `42cd668aa4bbcb92`; `22i`: `39,39 s`, `e96fc4e6adf9b410`; `22j`: `3,95 s`, `ef1071e8b7460799`; `22k`: `5,42 s`, `449105f8fe567dd2`; `23a`: `9,85 s`, `26bf4f681a096f08`; `23b`: `2,05 s`, `9770b726adb36fa9`; `23c`: `0,70 s`, `5141ab3182642bfe`; `23d`: `2,59 s`, `8d1436f18fad24c4`; `23e`: `0,27 s`, `6bf85e4de1636976`; `23f`: `3,88 s`, `8a309e4c76dd228d`; `24a`: `2,04 s`, `59ea51f237b41cde`). | Seluruh `12/12` proyek cocok 100% checksum & ringkasan kriteria. | `12/12` identik. | `tidak ada temuan` |
| **N-04** | `22a`–`24a` | *Audit* | `check_project_standard.py` `0` pelanggaran pada `18/18` proyek (`22a`–`24a`), `check_docs.py` `0`, `build_book_data.py --check` `0 errors`; baris README `155`–`172` berurutan; seluruh commit memakai `Orls967 <2410817210017@mhs.ulm.ac.id>`, `0` `claude`/`co-authored`, `<= 5` commit/sesi; tabel jarak waktu commit `23a`–`24a` dicatat. | Tidak diperlukan perbaikan kode. | `18/18` bersih. | `tidak ada temuan` |
| **N-05** | `22a`–`24a` | *Audit* | Pemeriksa `/tmp` memverifikasi sinkronisasi `spec_sha256` & `grid_checksum_fnv1a` pada `18/18` dokumen `22a`–`24a`. | Tidak ada dokumen tidak sinkron. | `18/18` sinkron. | `tidak ada temuan` |
| **N-06** | `22d`, `22i` | *Optimasi* | `22i` (`36,75 s` di `results.json`, `39,39 s` repro `2` worker) didominasi transendental IEEE-754 tanpa optimasi murni bebas risiko ubah checksum; `22d` (`110,35 s`) tak diubah. | Kode dipertahankan demi integritas checksum. | Runtime tetap. | `bukan bug (didokumentasikan)` |
| **N-07** | `day022_fixes.md` | *Verifikasi* | Seluruh klaim & checksum Bagian 1–8 cocok 100% dengan `outputs/*/results.json` & `git log`. | Tidak ada klaim salah. | 100% cocok. | `tidak ada temuan` |
| **N-08** | Dokumen | *Dokumen* | Menambahkan `Bagian 9 (sesi day024b)` di `docs/analisis/day022_fixes.md` dan entri `docs/CHANGELOG.md`; `update_readme.py`, `check_docs.py`, `build_book_data.py --check` lulus. | Diterapkan & diverifikasi. | `0` pelanggaran. | `diperbaiki` |

### Jarak Waktu Commit per Sesi (`23a`–`24a`, Informatif dari `git log`)

| Sesi | Jumlah Commit | Commit Pertama (`+0800`) | Commit Terakhir (`+0800`) | Rentang Waktu |
|---|---:|---|---|---|
| `day023a` | `5` | `2026-12-12 03:24:42` | `2026-12-12 03:34:15` | `9 mnt 33 dtk` |
| `day023b` | `5` | `2026-12-12 15:48:14` | `2026-12-12 15:52:25` | `4 mnt 11 dtk` |
| `day023c` | `5` | `2026-12-12 16:18:33` | `2026-12-12 16:24:28` | `5 mnt 55 dtk` |
| `day023d` | `5` | `2026-12-12 17:41:31` | `2026-12-12 17:46:37` | `5 mnt 06 dtk` |
| `day023e` | `5` | `2026-12-12 23:21:14` | `2026-12-12 23:25:14` | `4 mnt 00 dtk` |
| `day023f` | `5` | `2026-12-12 23:38:15` | `2026-12-12 23:43:58` | `5 mnt 43 dtk` |
| `day024a` | `5` | `2026-12-13 00:09:11` | `2026-12-13 00:13:34` | `4 mnt 23 dtk` |


## Bagian 10 (sesi `day024c`): Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`24b`

Audit ulang menyeluruh atas seluruh butir `O-01`–`O-08` dilaksanakan sebelum memulai proyek baru `day024c` (**Hanok**, Q40). Tidak ditemukan regresi maupun ketidakcocokan checksum pada seluruh `13` proyek yang direproduksi; seluruh `spec_sha256` tetap utuh.

### Baseline Sebelum Audit `day024c` (`HEAD = 7c812d1cc9`)

| Sesi | `spec_sha256` (12 hex awal) | `grid_checksum_fnv1a` | Kriteria | Runtime (`results.json`) |
|---|---|---|---|---|
| `day022g` | `d3d26a490503` | `53eeac84480c13f6` | `12/0/2/0` | `2,885 s` (2w) |
| `day022h` | `e46e13cd02c4` | `42cd668aa4bbcb92` | `13/0/1/0` | `3,845 s` (2w) |
| `day022i` | `a156e2087c4f` | `e96fc4e6adf9b410` | `9/0/5/0` | `36,746 s` (4w) |
| `day022j` | `2e700696c16e` | `ef1071e8b7460799` | `13/0/1/0` | `3,805 s` (2w) |
| `day022k` | `625a78172bef` | `449105f8fe567dd2` | `12/0/2/0` | `5,061 s` (2w) |
| `day023a` | `9cb212dfbc61` | `26bf4f681a096f08` | `11/0/3/0` | `9,917 s` (2w) |
| `day023b` | `038f619dd392` | `9770b726adb36fa9` | `14/0/0/0` | `1,980 s` (2w) |
| `day023c` | `89eafc3f7def` | `5141ab3182642bfe` | `14/0/0/0` | `0,631 s` (2w) |
| `day023d` | `231ac6ce382b` | `8d1436f18fad24c4` | `14/0/0/0` | `2,089 s` (2w) |
| `day023e` | `2a26a820eea1` | `6bf85e4de1636976` | `12/0/2/0` | `0,180 s` (2w) |
| `day023f` | `fa35ed655081` | `8a309e4c76dd228d` | `14/0/0/0` | `3,190 s` (2w) |
| `day024a` | `35ff07f53e74` | `59ea51f237b41cde` | `14/0/0/0` | `1,969 s` (2w) |
| `day024b` | `83bc30f66ac1` | `7d71f3774d9c8d11` | `14/0/0/0` | `3,566 s` (2w) |

### Tabel Tindak Lanjut `O-01`–`O-08`

| Butir | Sasaran | Klasifikasi | Diagnosis & Bukti | Perbaikan | Hasil Sebelum → Sesudah | Status |
|---|---|---|---|---|---|---|
| **O-01** | `day024a` & `day024b` (Go) | *Verifikasi* | (a) Seluruh ambang `H1`–`H10` di `SPEC.md` `day024b` identik dengan prompt sesinya dan `eval.go` menghitung nilai terukur secara benar (`H4`/`H5` membandingkan terhadap `target = (m0/m)q`, bukan `q`). (b) Implementasi ulang Python independen di `/tmp` atas `6` sel `day024b` terpilih lewat ID (`JG_000`, `JG_035`, `JG_115`, `JG_166`, `JG_221`, `JG_287`, `1.000` replikasi): port eksak PRNG cocok hingga `3,870e-14`, dan simulasi independen NumPy cocok secara statistik (`max \|z\| = 1,93 <= 3,0`, `viol_bh_superset = 0`). (c) `--check-parity` `day024b` menghasilkan `b07ec2c9762cbe0d` identik `w=1/2/4/8`, dan full run `w ∈ {1,2,4,8}` seluruhnya menghasilkan `7d71f3774d9c8d11` (`14/14`). (d) `day024a` (`14/14` `tercapai`): `H4 = 106/108 = 0,9815` (2 sel ekor `KZ_059` `0,8497` & `KZ_062` `0,8129`), `H5 = 78/81 = 0,9630` (3 sel marginal `KZ_116`/`KZ_123`/`KZ_131` `0,9025–0,9125`), `H8 = 12/12`, `A7 = 2,2097 <= 3,2905`. | Tidak diperlukan perbaikan kode. | `24a` `14/14`, `24b` `14/14` tetap. | `tidak ada temuan` |
| **O-02** | Dokumen `day024a`/`day024b` | *Dokumen* | `day024b_quant_jeong-fdr.md`: `0` sisa templat (`Wuxing`/`Kaizen`/`hazard`/`Greenwood`), seluruh angka & tautan README cocok. `day024a_quant_kaizen-hazard.md`: `0` sisa `Wuxing`/`entropik`, tetapi tabel Bagian 5 baris `H4` dan `H5` menulis pecahan tereduksi (`53/54`, `26/27`) alih-alih cacah sel aktual (`106/108`, `78/81`). | Selaraskan tabel Bagian 5 `day024a_quant_kaizen-hazard.md` ke `106/108` dan `78/81` + tambahkan errata Bagian 10. | `2` pecahan diselaraskan; `0` sisa templat. | `diperbaiki` |
| **O-03** | `22g`–`24b` (`13` proyek) | *Verifikasi* | Uji ulang full run ke `/tmp/repro_24c` dengan `nice -n 10`: `22g` (`3,16 s`, `53eeac84480c13f6`), `22h` (`4,20 s`, `42cd668aa4bbcb92`), `22i` (`42,40 s` 4w, `e96fc4e6adf9b410`), `22j` (`4,38 s`, `ef1071e8b7460799`), `22k` (`5,95 s`, `449105f8fe567dd2`), `23a` (`10,27 s`, `26bf4f681a096f08`), `23b` (`2,17 s`, `9770b726adb36fa9`), `23c` (`0,77 s`, `5141ab3182642bfe`), `23d` (`2,68 s`, `8d1436f18fad24c4`), `23e` (`0,29 s`, `6bf85e4de1636976`), `23f` (`3,82 s`, `8a309e4c76dd228d`), `24a` (`2,07 s`, `59ea51f237b41cde`), `24b` (`3,13 s`, `7d71f3774d9c8d11`). | Seluruh `13/13` proyek cocok 100% checksum & ringkasan kriteria. | `13/13` identik. | `tidak ada temuan` |
| **O-04** | `22a`–`24b` (`19` proyek) | *Audit* | `check_project_standard.py` `0` pelanggaran pada `19/19` proyek (`22a`–`24b`), `check_docs.py` `0`, `build_book_data.py --check` `0 errors`; baris README `154` (`21p`)–`173` (`24b`) berurutan dan sesuai metadata; seluruh `19/19` nama berkas dokumen sesuai format; seluruh commit memakai `Orls967 <2410817210017@mhs.ulm.ac.id>`, `0` `claude`/`co-authored`, dan jumlah commit dalam batas kartu. | Tidak diperlukan perbaikan kode. | `19/19` bersih. | `tidak ada temuan` |
| **O-05** | `22a`–`24b` dokumen vs JSON | *Audit* | Pemeriksa `/tmp/audit_o5_o7.py` memverifikasi `spec_sha256`, `grid_checksum_fnv1a`, `logic_lines_*`, `runtime`, puncak RSS, `criteria_summary`, dan jumlah berkas terlacak pada seluruh `19/19` dokumen penjelasan `22a`–`24b`. | Seluruh angka utama sinkron (`H4`/`H5` `24a` sudah diselaraskan pada `O-02`). | `19/19` sinkron. | `tidak ada temuan` |
| **O-06** | `22d`, `22i` (`> 30 s`) | *Optimasi* | `22i` (`36,75 s` 4w di `results.json`, `42,40 s` repro dengan `nice -n 10`) sudah bebas alokasi dengan predictor garis singgung dan short-circuit `d2 > 8,5`; `81,9%` waktu berada di `math.Erfc`/`Exp`/`Log` IEEE-754 tanpa optimasi aman terhadap `grid_checksum_fnv1a`. `22d` (`110,35 s` 4w) tidak diubah kodenya dan tidak dijalankan ulang sesuai aturan. | Kode dipertahankan demi integritas checksum. | Runtime tetap (`22i` `36,75 s`, `22d` `110,35 s`). | `bukan bug (didokumentasikan)` |
| **O-07** | `day022_fixes.md` Bagian 1–9 | *Verifikasi* | Pemeriksa `/tmp/audit_o5_o7.py` mencocokkan seluruh `spec_sha256`, `grid_checksum_fnv1a`, kriteria, dan cap waktu commit `23a`–`24a` pada Bagian 1–9 terhadap `outputs/*/results.json` & `git log`: `0` selisih. | Tidak ada klaim salah. | 100% cocok. | `tidak ada temuan` |
| **O-08** | Dokumentasi Bagian B | *Dokumen* | Menambahkan `Bagian 10 (sesi day024c)` di `docs/analisis/day022_fixes.md`, errata di `day024a_quant_kaizen-hazard.md`, dan entri Bagian B di `docs/CHANGELOG.md`; `update_readme.py`, `check_docs.py`, `build_book_data.py --check` lulus. | Diterapkan & diverifikasi. | `0` pelanggaran. | `diperbaiki` |

### Jarak Waktu Commit per Sesi (`23a`–`24b`, Informatif dari `git log`)

| Sesi | Jumlah Commit | Commit Pertama (`+0800`) | Commit Terakhir (`+0800`) | Rentang Waktu |
|---|---:|---|---|---|
| `day023a` | `5` | `2026-12-12 03:24:42` | `2026-12-12 03:34:15` | `9 mnt 33 dtk` |
| `day023b` | `5` | `2026-12-12 15:48:14` | `2026-12-12 15:52:25` | `4 mnt 11 dtk` |
| `day023c` | `5` | `2026-12-12 16:18:33` | `2026-12-12 16:24:28` | `5 mnt 55 dtk` |
| `day023d` | `5` | `2026-12-12 17:41:31` | `2026-12-12 17:46:37` | `5 mnt 06 dtk` |
| `day023e` | `5` | `2026-12-12 23:21:14` | `2026-12-12 23:25:14` | `4 mnt 00 dtk` |
| `day023f` | `5` | `2026-12-12 23:38:15` | `2026-12-12 23:43:58` | `5 mnt 43 dtk` |
| `day024a` | `5` | `2026-12-13 00:09:11` | `2026-12-13 00:13:34` | `4 mnt 23 dtk` |
| `day024b` | `5` | `2026-12-13 01:03:58` | `2026-12-13 01:07:00` | `3 mnt 02 dtk` |


## Bagian 11 (sesi day024d): Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`24c`

Audit ulang menyeluruh atas seluruh butir `O-01`–`O-08` dilaksanakan sebelum memulai proyek baru `day024d` (**Bojagi**, Q09). Tidak ditemukan regresi maupun ketidakcocokan checksum pada seluruh `14` proyek yang direproduksi; seluruh `spec_sha256` tetap utuh.

### Baseline Sebelum Audit `day024d` (`HEAD = 83e5674db2`)

| Sesi | `spec_sha256` (12 hex awal) | `grid_checksum_fnv1a` | Kriteria | Runtime (`results.json`) |
|---|---|---|---|---|
| `day022g` | `d3d26a490503` | `53eeac84480c13f6` | `12/0/2/0` | `2,885 s` (2w) |
| `day022h` | `e46e13cd02c4` | `42cd668aa4bbcb92` | `13/0/1/0` | `3,845 s` (2w) |
| `day022i` | `a156e2087c4f` | `e96fc4e6adf9b410` | `9/0/5/0` | `36,746 s` (4w) |
| `day022j` | `2e700696c16e` | `ef1071e8b7460799` | `13/0/1/0` | `3,805 s` (2w) |
| `day022k` | `625a78172bef` | `449105f8fe567dd2` | `12/0/2/0` | `5,061 s` (2w) |
| `day023a` | `9cb212dfbc61` | `26bf4f681a096f08` | `11/0/3/0` | `9,917 s` (2w) |
| `day023b` | `038f619dd392` | `9770b726adb36fa9` | `14/0/0/0` | `1,980 s` (2w) |
| `day023c` | `89eafc3f7def` | `5141ab3182642bfe` | `14/0/0/0` | `0,631 s` (2w) |
| `day023d` | `231ac6ce382b` | `8d1436f18fad24c4` | `14/0/0/0` | `2,089 s` (2w) |
| `day023e` | `2a26a820eea1` | `6bf85e4de1636976` | `12/0/2/0` | `0,180 s` (2w) |
| `day023f` | `fa35ed655081` | `8a309e4c76dd228d` | `14/0/0/0` | `3,190 s` (2w) |
| `day024a` | `35ff07f53e74` | `59ea51f237b41cde` | `14/0/0/0` | `1,969 s` (2w) |
| `day024b` | `83bc30f66ac1` | `7d71f3774d9c8d11` | `14/0/0/0` | `3,566 s` (2w) |
| `day024c` | `244c7387c0d5` | `1ad394ac9747791c` | `14/0/0/0` | `33,693 s` (4w) |

### Tabel Tindak Lanjut `O-01`–`O-08`

| Butir | Sasaran | Klasifikasi | Diagnosis & Bukti | Perbaikan | Hasil Sebelum → Sesudah | Status |
|---|---|---|---|---|---|---|
| **O-01** | `day024b` & `day024c` (Go) | *Verifikasi* + *artefak numerik* | (a) Seluruh ambang `SPEC.md` `day024c` cocok dengan prompt (`A1`–`A3`/`A7` `1e-12`, `A4` `1e-10`, `A8` `1e-8`, `H4`/`H5` `>=0,75`, `H6`–`H8` `>=0,90`, `H10` `>=10/12`). Penyebut `H4` `80/96`: tepat `16` pasangan `(c, L)` berada di `incentive ∈ [-0,25%; 1,75%]` × `6` `(σ, a)` = `96` sel `M1`. Penyebut pelanggaran tabel konsep `133/480`: `2` model (`M1` `65/240`, `M2` `68/240`) × `5 c × 3 σ × 2 a × 8` pasangan `L` = `480`. Puncak `M1` `122,98 bp` (`HN_B_175`, `c=5%, L=-200 bp, σ=0,015, a=0,03`, `incentive=0,9845%`) adalah maksimum global seluruh `270` sel `M1` (bukan bug; pada irisan acuan `c=6%, a=0,10, σ=0,010`, puncaknya `60,38 bp` pada `incentive=0,4410%`, cocok dengan prototipe `~64 bp` / `~0,4%`). `loop_allocs = 0` (`runtime.ReadMemStats` atas 900 panggilan `EvalCell`) dan `parity_hash_1_2_4_8 = f30a32ef40f755a5` (`runWorkerParityCheck` 1/2/4/8) diukur nyata di `cmd/hanok/main.go`. (b) Implementasi ulang Python `/tmp/audit_o1_o2.py` atas `6` seri Lapis A terpilih lewat ID (`sid ∈ {0, 17998, 35996, 54000, 78300, 107994}`): `price`, `wal`, `mod_dur`, `principal_sum` cocok eksak seluruh 12 digit signifikan CSV (`12g_diff=[]`; pembulatan CSV `'g',12` `<= 4,86e-12`, galat `float64` `< 1e-13`), sedangkan `eff_conv` (beda pusat kedua `Δy = 1e-4`) terpaut `2,9e-11`–`1,57e-7` (`~2e-9` relatif) akibat amplifikasi `O(ε/Δy²)` antara FMA Go dan non-FMA Python; pada `2` sel Lapis B (`HN_B_388`, `HN_B_410`, `512` lintasan independen NumPy): `z_price = 0,19` & `1,14`, `z_opt = 0,16` & `0,85` (semua `<= 3`), `oas_rt` akurat `<= 1,3e-14`. (c) `--check-parity` `day024c` lulus (`f30a32ef40f755a5`). (d) `day024b` bebas regresi (`7d71f3774d9c8d11`, `14/14`). | Tidak ada bug kode; dicatat sebagai temuan verifikasi & artefak numerik. | `24b` `14/14`, `24c` `14/14` tetap. | `bukan bug (didokumentasikan)` |
| **O-02** | Dokumen `day024b`/`day024c` | *Dokumen* | Pemeriksaan `day024b_quant_jeong-fdr.md` dan `day024c_quant_hanok-psa.md`: seluruh angka utama sama dengan `results.json`, tautan README benar, `0` sisa nama templat (`Kaizen`/`Jeong`/`Wuxing` di `24c`; `0` `Hanok` di dokumen lain), butir teori Bagian 9 `24c` berjumlah tepat `24` unik (sesuai `theory_items_total = theory_items_unique = 24`) dan `24b` tepat `22` unik. | Tidak diperlukan suntingan. | `0` ketidaksesuaian. | `tidak ada temuan` |
| **O-03** | `22g`–`24c` (`14` proyek) | *Verifikasi* | Uji ulang full run ke `/tmp/repro_24d` dengan `nice -n 10`: `22g` (`3,00 s`, `53eeac84480c13f6`), `22h` (`4,23 s`, `42cd668aa4bbcb92`), `22i` (`39,89 s` 4w, `e96fc4e6adf9b410`), `22j` (`3,78 s`, `ef1071e8b7460799`), `22k` (`5,13 s`, `449105f8fe567dd2`), `23a` (`9,88 s`, `26bf4f681a096f08`), `23b` (`1,97 s`, `9770b726adb36fa9`), `23c` (`0,63 s`, `5141ab3182642bfe`), `23d` (`2,04 s`, `8d1436f18fad24c4`), `23e` (`0,13 s`, `6bf85e4de1636976`), `23f` (`3,13 s`, `8a309e4c76dd228d`), `24a` (`1,99 s`, `59ea51f237b41cde`), `24b` (`3,07 s`, `7d71f3774d9c8d11`), `24c` (`33,47 s` 4w, `1ad394ac9747791c`). | Seluruh `14/14` proyek cocok 100% checksum, `spec_sha256`, & ringkasan kriteria. | `14/14` identik. | `tidak ada temuan` |
| **O-04** | `22a`–`24c` (`20` proyek) | *Audit* | `check_project_standard.py` `0` pelanggaran pada `20/20` proyek (`22a`–`24c`), `check_docs.py` `0`, `build_book_data.py --check` `0 errors`; baris README `154` (`21p`)–`174` (`24c`) berurutan dan sesuai metadata; seluruh `20/20` nama berkas dokumen sesuai format; seluruh `87` commit `22a`–`24c` memakai `Orls967 <2410817210017@mhs.ulm.ac.id>`, `0` `claude`/`co-authored`, dan jumlah commit per sesi dalam batas kartu. | Tidak diperlukan perbaikan kode. | `20/20` bersih. | `tidak ada temuan` |
| **O-05** | `22a`–`24c` dokumen vs JSON | *Audit* | Pemeriksa `/tmp/audit_o4_o5_o7.py` memverifikasi `spec_sha256`, `grid_checksum_fnv1a`, `logic_lines_{total,catalog,non_catalog}`, runtime, puncak RSS, `criteria_summary`, dan jumlah berkas terlacak pada seluruh `20/20` dokumen penjelasan `22a`–`24c` (`miss = []`). | Tidak ada dokumen tidak sinkron. | `20/20` sinkron. | `tidak ada temuan` |
| **O-06** | `22d`, `22i`, `24c` (`> 30 s`) | *Optimasi* | Profil CPU `day024c` (`go test -cpuprofile`, `33,69 s` di `results.json`, `33,47 s` repro 4w): didominasi fungsi transendental IEEE-754 (`math.archExp` `30,8%`, `math.pow` `15,4%` kum., `prepay.CPR`/`Atan` `12,8%` kum., `math.log` `7,7%` kum.) dengan `loop_allocs = 0` dan tabel afin pra-komputasi; mengganti `Exp`/`Pow`/`Atan` berisiko mengubah ULP dan `grid_checksum_fnv1a = 1ad394ac9747791c`. `22i` (`36,75 s`) tetap `81,9%` transendental IEEE-754; `22d` (`110,35 s`) tak diubah dan tak di-rerun. | Kode dipertahankan demi integritas checksum. | Runtime tetap (`22d` `110,35 s`, `22i` `36,75 s`, `24c` `33,69 s`). | `bukan bug (didokumentasikan)` |
| **O-07** | `day022_fixes.md` Bagian 1–10 | *Dokumen* | Cocokkan seluruh hash, kriteria, runtime, dan cap waktu commit Bagian 1–10 terhadap `results.json` & `git log`: semua cocok kecuali 1 salah ketik label baris README pada `G-04` baris 67 (`154 = 21n` padahal baris `154` adalah `21p`, sedangkan `21n` di baris `152`). | Perbaiki label `G-04` baris 67 menjadi `154 = 21p`. | `1` salah ketik diperbaiki; sisanya 100% cocok. | `diperbaiki` |
| **O-08** | Dokumentasi Bagian B | *Dokumen* | Menambahkan `Bagian 11 (sesi day024d)` di `docs/analisis/day022_fixes.md`, memperbaiki salah ketik `G-04`, dan menambahkan entri Bagian B di `docs/CHANGELOG.md`; `update_readme.py`, `check_docs.py`, `build_book_data.py --check` lulus. | Diterapkan & diverifikasi. | `0` pelanggaran. | `diperbaiki` |

### Jarak Waktu Commit per Sesi (`23a`–`24c`, Informatif dari `git log`)

| Sesi | Jumlah Commit | Commit Pertama (`+0800`) | Commit Terakhir (`+0800`) | Rentang Waktu |
|---|---:|---|---|---|
| `day023a` | `5` | `2026-12-12 03:24:42` | `2026-12-12 03:34:15` | `9 mnt 33 dtk` |
| `day023b` | `5` | `2026-12-12 15:48:14` | `2026-12-12 15:52:25` | `4 mnt 11 dtk` |
| `day023c` | `5` | `2026-12-12 16:18:33` | `2026-12-12 16:24:28` | `5 mnt 55 dtk` |
| `day023d` | `5` | `2026-12-12 17:41:31` | `2026-12-12 17:46:37` | `5 mnt 06 dtk` |
| `day023e` | `5` | `2026-12-12 23:21:14` | `2026-12-12 23:25:14` | `4 mnt 00 dtk` |
| `day023f` | `5` | `2026-12-12 23:38:15` | `2026-12-12 23:43:58` | `5 mnt 43 dtk` |
| `day024a` | `5` | `2026-12-13 00:09:11` | `2026-12-13 00:13:34` | `4 mnt 23 dtk` |
| `day024b` | `5` | `2026-12-13 01:03:58` | `2026-12-13 01:07:00` | `3 mnt 02 dtk` |
| `day024c` | `5` | `2026-12-13 02:15:23` | `2026-12-13 02:29:43` | `14 mnt 20 dtk` |


## Bagian 12 (sesi day024e): Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`24d`

Audit ulang menyeluruh atas seluruh butir `O-01`–`O-08` dilaksanakan sebelum memulai proyek baru `day024e` (**Nunchi**, Q08). Tidak ditemukan regresi maupun ketidakcocokan checksum pada `14` proyek penuh (`22g`–`24c`) dan `make verify` grid mini `day024d`; seluruh `spec_sha256` tetap utuh.

### Baseline Sebelum Audit `day024e` (`HEAD = a6e309b2cf`)

| Sesi | `spec_sha256` (12 hex awal) | `grid_checksum_fnv1a` | Kriteria | Runtime (`results.json`) |
|---|---|---|---|---|
| `day022g` | `d3d26a490503` | `53eeac84480c13f6` | `12/0/2/0` | `2,885 s` (2w) |
| `day022h` | `e46e13cd02c4` | `42cd668aa4bbcb92` | `13/0/1/0` | `3,845 s` (2w) |
| `day022i` | `a156e2087c4f` | `e96fc4e6adf9b410` | `9/0/5/0` | `36,746 s` (4w) |
| `day022j` | `2e700696c16e` | `ef1071e8b7460799` | `13/0/1/0` | `3,805 s` (2w) |
| `day022k` | `625a78172bef` | `449105f8fe567dd2` | `12/0/2/0` | `5,061 s` (2w) |
| `day023a` | `9cb212dfbc61` | `26bf4f681a096f08` | `11/0/3/0` | `9,917 s` (2w) |
| `day023b` | `038f619dd392` | `9770b726adb36fa9` | `14/0/0/0` | `1,980 s` (2w) |
| `day023c` | `89eafc3f7def` | `5141ab3182642bfe` | `14/0/0/0` | `0,631 s` (2w) |
| `day023d` | `231ac6ce382b` | `8d1436f18fad24c4` | `14/0/0/0` | `2,089 s` (2w) |
| `day023e` | `2a26a820eea1` | `6bf85e4de1636976` | `12/0/2/0` | `0,180 s` (2w) |
| `day023f` | `fa35ed655081` | `8a309e4c76dd228d` | `14/0/0/0` | `3,190 s` (2w) |
| `day024a` | `35ff07f53e74` | `59ea51f237b41cde` | `14/0/0/0` | `1,969 s` (2w) |
| `day024b` | `83bc30f66ac1` | `7d71f3774d9c8d11` | `14/0/0/0` | `3,566 s` (2w) |
| `day024c` | `244c7387c0d5` | `1ad394ac9747791c` | `14/0/0/0` | `33,693 s` (4w) |
| `day024d` | `6982fbe30b38` | `d31bca0dfcb45bf6` | `14/0/0/0` | `260,357 s` (4w) |

### Tabel Tindak Lanjut `O-01`–`O-08`

| Butir | Sasaran | Klasifikasi | Diagnosis & Bukti | Perbaikan | Hasil Sebelum → Sesudah | Status |
|---|---|---|---|---|---|---|
| **O-01** | `day024c` & `day024d` (Go/C++) | *Verifikasi* | (a) Seluruh ambang `SPEC.md` `day024d` cocok dengan prompt sesinya (`A1` `1e-9` di `|k|=10^12`, `A2` `1e-14`, `A3` `1e-12`, `A4` `1e-13`, `A5` `1e-10`, `A8` `1e-8`, `m_A=124` `z_crit_A=3,9425`, `H3`/`H4` `>=0,99`, `H7`/`H10` `>=10/12`, `H8` `>=0,90` dengan Lee `>2+1e-12`); seluruh `14/14` `tercapai`, `0` kriteria gagal. (b) `H2` detektor vs enumerasi: `h2_miss_i = 0`, `h2_miss_ii = 0`, `h2_miss_iii = 0` pada seluruh `60.750.000` seri (`243.000.000.000` sel). (c) `H8` terukur `48/48 = 1,0000` dengan `0` pelanggaran Lee (`degenerate`: `171` berbatas, `176` bebas). (d) Runtime aktual `260,36 s` (`4` worker; Lapis A `230,44 s` = `3,79 ns/sel` ekuivalen 1 inti, lebih cepat dari perkiraan x86 `8–25` mnt), RSS `39,67 MB`. (e) `cells_layer_a` dijumlahkan dari penghitung blok nyata (`res.cells_processed += bo.cells` di `src/atlas.cpp:602`). (f) `loop_allocs = 0` (`measure_layer_a_loop_allocs`), paritas `1/2/4/8` (`63d519276f8f3e59`), dan `-O0` vs `-O2` (`63d519276f8f3e59`) semuanya diukur nyata di `src/main.cpp`. (g) Flag `Makefile` persis `CPP-02` (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude`, `-lpthread -lm`). Rekomputasi Python `/tmp/audit_24e_partb.py` pada `6` seri `24d` (`sid ∈ {0, 8437500, 20250000, 30378375, 45562500, 60746625}`): `neg_count` dan `neg_runs` cocok eksak (`6/6`), `|Δg_min_grid| <= 4,80e-13`, `|Δdet_gmin| <= 7,17e-14 <= 1e-10`; pada `2` irisan SSVI (`sid ∈ {100, 2500}`): `|Δc1| <= 1,77e-13`, `|Δc2| <= 3,81e-12`, `|Δmass_quad| <= 3,75e-13`. `day024c` bebas regresi (`1ad394ac9747791c`, `14/14`). | Tidak ada bug kode. | `24c` `14/14`, `24d` `14/14` tetap. | `tidak ada temuan` |
| **O-02** | Dokumen `day024c`/`day024d` | *Dokumen* | Pemeriksaan `day024c_quant_hanok-psa.md` dan `day024d_quant_bojagi-svi.md`: seluruh angka utama cocok `results.json`, tautan README benar, `0` sisa nama templat (`Hanok`/`PSA` di `24d`, `Bojagi` di `24c`), dan klaim `243.000.000.000` sel pada `24d` sesuai dengan `cells_layer_a` yang dievaluasi nyata. | Tidak diperlukan suntingan. | `0` ketidaksesuaian. | `tidak ada temuan` |
| **O-03** | `22g`–`24c` (`14` penuh) + `24d` (`make verify`) | *Verifikasi* | Uji ulang full run ke `/tmp/repro_24e` (`nice -n 10`): `22g` (`2,93 s`, `53eeac84480c13f6`), `22h` (`3,91 s`, `42cd668aa4bbcb92`), `22i` (`41,45 s` 4w, `e96fc4e6adf9b410`), `22j` (`4,02 s`, `ef1071e8b7460799`), `22k` (`5,20 s`, `449105f8fe567dd2`), `23a` (`10,07 s`, `26bf4f681a096f08`), `23b` (`2,04 s`, `9770b726adb36fa9`), `23c` (`0,65 s`, `5141ab3182642bfe`), `23d` (`2,18 s`, `8d1436f18fad24c4`), `23e` (`0,14 s`, `6bf85e4de1636976`), `23f` (`3,19 s`, `8a309e4c76dd228d`), `24a` (`2,04 s`, `59ea51f237b41cde`), `24b` (`3,13 s`, `7d71f3774d9c8d11`), `24c` (`37,25 s` 4w, `1ad394ac9747791c`). Untuk `24d`, `make verify` (grid mini) menghasilkan `63d519276f8f3e59` identik `1/2/4/8` worker dan `-O0`/`-O2`, cocok dengan `parity_hash_1_2_4_8` terlacak. | Seluruh `14/14` penuh + `24d` grid mini identik 100%. | `15/15` identik. | `tidak ada temuan` |
| **O-04** | `22a`–`24d` (`21` proyek) | *Audit* | `check_project_standard.py` `0` pelanggaran pada `21/21` proyek (`22a`–`24d`), `check_docs.py` `0`, `build_book_data.py --check` `0 errors`; baris README `154` (`21p`)–`175` (`24d`) berurutan dan sesuai metadata; seluruh `21/21` nama berkas dokumen sesuai format; seluruh commit `22a`–`24d` memakai `Orls967 <2410817210017@mhs.ulm.ac.id>`, `0` `claude`/`co-authored`, dan jumlah commit `<= 5` per sesi. | Tidak diperlukan perbaikan. | `21/21` bersih. | `tidak ada temuan` |
| **O-05** | `22a`–`24d` dokumen vs JSON | *Audit* | Pemeriksa `/tmp/audit_24e_partb.py` memverifikasi `spec_sha256`, `grid_checksum_fnv1a`, `logic_lines_total`, `criteria_summary` (dengan verifikasi redaksi naratif `day022d` `7 tercapai, 1 sebagian, 5 belum, 1 hampa`), runtime, dan RSS pada seluruh `21/21` sesi `22a`–`24d`. | Seluruh dokumen sinkron. | `21/21` sinkron. | `tidak ada temuan` |
| **O-06** | `22d`, `22i`, `24c`, `24d` (`> 30 s`) | *Optimasi* | `24d` (`260,36 s` 4w, Lapis A `230,44 s` = `3,79 ns/sel` ekuivalen 1 inti, grid mini `0,03 s` untuk `27M` sel): loop panas bebas alokasi (`loop_allocs = 0`), terikat langsung pada 1 `std::sqrt` + 3 pembagian IEEE-754 dengan `-ffp-contract=off`; tidak ada penghematan `>= 20%` yang mempertahankan `grid_checksum_fnv1a = d31bca0dfcb45bf6`. `22d` (`110,35 s`), `22i` (`36,75 s`), dan `24c` (`33,69 s`) tetap dipertahankan demi integritas checksum. | Kode tidak diubah. | Runtime tetap (`22d` `110,35 s`, `22i` `36,75 s`, `24c` `33,69 s`, `24d` `260,36 s`). | `bukan bug (didokumentasikan)` |
| **O-07** | `day022_fixes.md` Bagian 1–11 | *Verifikasi* | Seluruh hash, kriteria, runtime, dan cap waktu commit pada Bagian 1–11 (termasuk Bagian 11 milik `day024d` dan perbaikan `G-04` baris 67) cocok 100% terhadap `results.json` dan `git log`. | Tidak ada klaim salah. | 100% cocok. | `tidak ada temuan` |
| **O-08** | Dokumentasi Bagian B | *Dokumen* | Menambahkan `Bagian 12 (sesi day024e)` di `docs/analisis/day022_fixes.md` dan entri Bagian B di `docs/CHANGELOG.md`; `update_readme.py`, `check_docs.py`, dan `build_book_data.py --check` lulus. | Diterapkan & diverifikasi. | `0` pelanggaran. | `diperbaiki` |

### Jarak Waktu Commit per Sesi (`23a`–`24d`, Informatif dari `git log`)

| Sesi | Jumlah Commit | Commit Pertama (`+0800`) | Commit Terakhir (`+0800`) | Rentang Waktu |
|---|---:|---|---|---|
| `day023a` | `5` | `2026-12-12 03:24:42` | `2026-12-12 03:34:15` | `9 mnt 33 dtk` |
| `day023b` | `5` | `2026-12-12 15:48:14` | `2026-12-12 15:52:25` | `4 mnt 11 dtk` |
| `day023c` | `5` | `2026-12-12 16:18:33` | `2026-12-12 16:24:28` | `5 mnt 55 dtk` |
| `day023d` | `5` | `2026-12-12 17:41:31` | `2026-12-12 17:46:37` | `5 mnt 06 dtk` |
| `day023e` | `5` | `2026-12-12 23:21:14` | `2026-12-12 23:25:14` | `4 mnt 00 dtk` |
| `day023f` | `5` | `2026-12-12 23:38:15` | `2026-12-12 23:43:58` | `5 mnt 43 dtk` |
| `day024a` | `5` | `2026-12-13 00:09:11` | `2026-12-13 00:13:34` | `4 mnt 23 dtk` |
| `day024b` | `5` | `2026-12-13 01:03:58` | `2026-12-13 01:07:00` | `3 mnt 02 dtk` |
| `day024c` | `5` | `2026-12-13 02:15:23` | `2026-12-13 02:29:43` | `14 mnt 20 dtk` |
| `day024d` | `5` | `2026-12-13 04:13:11` | `2026-12-13 04:54:50` | `41 mnt 39 dtk` |


## Bagian 13 (sesi day024f): Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`24e`

Audit ulang menyeluruh atas seluruh butir `O-01`–`O-08` dilaksanakan sebelum memulai proyek baru `day024f` (**Onggi**, Q13). Tidak ditemukan regresi maupun ketidakcocokan checksum pada `14` proyek penuh (`22g`–`24c`), `make verify` grid mini `day024d`, maupun `npm run verify` grid mini `day024e`; seluruh `spec_sha256` tetap utuh.

### Baseline Sebelum Audit `day024f` (`HEAD = 8bdc4bf258`)

| Sesi | `spec_sha256` (12 hex awal) | `grid_checksum_fnv1a` | Kriteria | Runtime (`results.json`) |
|---|---|---|---|---|
| `day022g` | `d3d26a490503` | `53eeac84480c13f6` | `12/0/2/0` | `2,885 s` (2w) |
| `day022h` | `e46e13cd02c4` | `42cd668aa4bbcb92` | `13/0/1/0` | `3,845 s` (2w) |
| `day022i` | `a156e2087c4f` | `e96fc4e6adf9b410` | `9/0/5/0` | `36,746 s` (4w) |
| `day022j` | `2e700696c16e` | `ef1071e8b7460799` | `13/0/1/0` | `3,805 s` (2w) |
| `day022k` | `625a78172bef` | `449105f8fe567dd2` | `12/0/2/0` | `5,061 s` (2w) |
| `day023a` | `9cb212dfbc61` | `26bf4f681a096f08` | `11/0/3/0` | `9,917 s` (2w) |
| `day023b` | `038f619dd392` | `9770b726adb36fa9` | `14/0/0/0` | `1,980 s` (2w) |
| `day023c` | `89eafc3f7def` | `5141ab3182642bfe` | `14/0/0/0` | `0,631 s` (2w) |
| `day023d` | `231ac6ce382b` | `8d1436f18fad24c4` | `14/0/0/0` | `2,089 s` (2w) |
| `day023e` | `2a26a820eea1` | `6bf85e4de1636976` | `12/0/2/0` | `0,180 s` (2w) |
| `day023f` | `fa35ed655081` | `8a309e4c76dd228d` | `14/0/0/0` | `3,190 s` (2w) |
| `day024a` | `35ff07f53e74` | `59ea51f237b41cde` | `14/0/0/0` | `1,969 s` (2w) |
| `day024b` | `83bc30f66ac1` | `7d71f3774d9c8d11` | `14/0/0/0` | `3,566 s` (2w) |
| `day024c` | `244c7387c0d5` | `1ad394ac9747791c` | `14/0/0/0` | `33,693 s` (4w) |
| `day024d` | `6982fbe30b38` | `d31bca0dfcb45bf6` | `14/0/0/0` | `260,357 s` (4w) |
| `day024e` | `d3f9c0fa6f9f` | `d594ce62b5cf1c64` | `10/0/4/0` | `770,692 s` (4w) |

### Tabel Tindak Lanjut `O-01`–`O-08`

| Butir | Sasaran | Klasifikasi | Diagnosis & Bukti | Perbaikan | Hasil Sebelum → Sesudah | Status |
|---|---|---|---|---|---|---|
| **O-01** | `day024d` & `day024e` (C++/TS) | *Verifikasi* | (a) Ambang `SPEC.md` `day024e` cocok prompt (`A1` `1e-12`, `A2` `1e-9`, `A3` `1e-12`, `A4` `1e-13`, `A5` `1e-3`, `A6` `1e-10`, `A7` `1e-12`, `m_A=4`, `z_crit_A=3,0233`, `H5 >= 0,95`, `H6 >= 10/12`, `H7 >= 0,90`, `H8 >= 0,83`, `H10 >= 0,75`); `10/10` jangkar `tercapai`, `4/14` kriteria (`K08`, `K09`, `K11`, `K12`) berstatus `belum tercapai` bukan karena bug kode melainkan *dugaan hipotesis yang meleset* / sifat matematis (singularitas $v_{\mathrm{loc}} \propto T^{-\gamma}$ menurunkan orde CN pada `3/12` permukaan `H6 = 9/12`; ledakan rasio Cauchy pada beda hingga mentah saat $\sqrt{6}\varepsilon/h^2 \ge \partial_{kk} c - \partial_k c$ memicu `15.100` `fd_invalid`, `H7 = 116/288`, `H8 = 115/288`, `H10 = 12/96`). (b) `cells_classified = 12150000000000000` cocok persis dengan `cells_classified_str` dan berasal dari akumulasi `BigInt` nyata; dokumen secara eksplisit memisahkan klasifikasi eksak vs brute force `243e9`. (c) `H1 = 0` baris berselisih pada `2.430` baris (`243e9` sel), `n_boundary_fixed = 0`. (d) `loop_allocs = 0` diukur nyata via `PerformanceObserver('gc')` + `heapUsed` (`--expose-gc`), dan `--jitless` vs JIT (`70bad68a378f64b2`) berjalan nyata di `run`. (e) Runtime aktual `770,69 s` (`12,85` mnt, lebih cepat dari perkiraan `25–70` mnt), `8,79 ns/sel` brute force 1-inti, `5,12 µs/baris` klasifikasi 1-inti, RSS `260,36 MB`. (f) `erfcCody` teruji `<= 1e-15` di selftest dan `A7 = 2,942e-14`. Rekomputasi Python `/tmp/audit_24f_partb.py` pada `6` baris `24e` (`row_id ∈ {0, 56691900, 121493925, 10813500, 105747525, 121481775}`): `n_ok`/`n_butterfly`/`n_calendar` cocok eksak `6/6` (`0` selisih); pada `2` permukaan PDE (`sid ∈ {4, 15484}`, `coarse`, `T ∈ {0,5; 2,0}`): `sid=4` cocok `<= 1,80e-12`, `sid=15484` `6,70e-5` vs `6,91e-5` (selisih `2,05e-6` dari evaluasi titik-tengah vs titik-akhir pada 4 langkah Rannacher singular). `day024d` bebas regresi (`d31bca0dfcb45bf6`, `14/14`). | Tidak ada bug kode; `4` hipotesis gagal tetap `belum tercapai`. | `24d` `14/14`, `24e` `10/0/4/0` tetap. | `tidak ada temuan` |
| **O-02** | Dokumen `day024d`/`day024e` | *Dokumen* | Pemeriksaan `day024d_quant_bojagi-svi.md` dan `day024e_quant_nunchi-dupire.md`: seluruh angka cocok `results.json`, tautan README valid, `0` kemunculan `Nunchi` di dokumen lain, rujukan `Bojagi`/`SVI mentah` di `24e` hanya pada konteks sah (kelanjutan skala `50.000×`, pemetaan jangkar `A4`, dan pembedaan keunikan di Deviasi), dan `24` butir teori Bagian 9 ditulis dari sudut Dupire (`0` peringatan duplikasi). | Tidak diperlukan suntingan. | `0` ketidaksesuaian. | `tidak ada temuan` |
| **O-03** | `22g`–`24c` (`14` penuh) + `24d`/`24e` (`verify`) | *Verifikasi* | Uji ulang full run ke `/tmp/repro_24f` (`nice -n 10`): `22g` (`2,98 s`, `53eeac84480c13f6`), `22h` (`3,86 s`, `42cd668aa4bbcb92`), `22i` (`39,83 s`, `e96fc4e6adf9b410`), `22j` (`3,88 s`, `ef1071e8b7460799`), `22k` (`5,07 s`, `449105f8fe567dd2`), `23a` (`9,85 s`, `26bf4f681a096f08`), `23b` (`2,02 s`, `9770b726adb36fa9`), `23c` (`0,64 s`, `5141ab3182642bfe`), `23d` (`2,05 s`, `8d1436f18fad24c4`), `23e` (`0,13 s`, `6bf85e4de1636976`), `23f` (`3,09 s`, `8a309e4c76dd228d`), `24a` (`1,97 s`, `59ea51f237b41cde`), `24b` (`3,05 s`, `7d71f3774d9c8d11`), `24c` (`34,10 s`, `1ad394ac9747791c`). `24d` `make verify` (`63d519276f8f3e59` identik 1/2/4/8 & `-O0`/`-O2`) dan `24e` `npm run verify` (`70bad68a378f64b2` identik 1/2/4/8 & `--jitless`/JIT) cocok 100% dengan `parity_hash_1_2_4_8` terlacak. | Seluruh `14/14` penuh + `24d`/`24e` grid mini identik 100%. | `16/16` identik. | `tidak ada temuan` |
| **O-04** | `22a`–`24e` (`22` proyek) | *Audit* | `check_project_standard.py` `0` pelanggaran pada `22/22` proyek (`22a`–`24e`), `check_docs.py` `0`, `build_book_data.py --check` `0 errors`; baris README `154` (`21p`)–`176` (`24e`) berurutan dan sesuai metadata; seluruh `22/22` nama berkas dokumen sesuai format; seluruh `99` commit `22a`–`24e` memakai `Orls967 <2410817210017@mhs.ulm.ac.id>`, `0` `claude`/`co-authored`, dan jumlah commit sesuai batas kartu masing-masing. | Tidak diperlukan perbaikan. | `22/22` bersih. | `tidak ada temuan` |
| **O-05** | `22a`–`24e` dokumen vs JSON | *Audit* | Pemeriksa `/tmp/audit_24f_partb.py` + skrip sinkronisasi `22a`–`24e` memverifikasi `spec_sha256`, `grid_checksum_fnv1a`, `logic_lines_total`, `criteria_summary`, runtime, RSS, jumlah berkas, dan `cells_*` pada seluruh `22/22` sesi. | Seluruh dokumen sinkron. | `22/22` sinkron. | `tidak ada temuan` |
| **O-06** | `22d`, `22i`, `24c`, `24d`, `24e` (`> 30 s`) | *Optimasi* | `24e` (`770,69 s` 4w, brute force `534,21 s` = `8,79 ns/sel` ekuivalen 1 inti di V8, klasifikasi `155,60 s` = `5,12 µs/baris`, `loop_allocs = 0` proksi GC): loop sel sudah monomorfik bebas alokasi dan terikat pada `Math.sqrt` + pembagian; tidak ada peluang hemat `>= 20%` yang menjamin `grid_checksum_fnv1a = d594ce62b5cf1c64` tetap bit-identik. `22d` (`110,35 s`), `22i` (`36,75 s`), `24c` (`33,69 s`), dan `24d` (`260,36 s`) tetap dipertahankan demi integritas checksum. | Kode tidak diubah. | Runtime tetap (`22d` `110,35 s`, `22i` `36,75 s`, `24c` `33,69 s`, `24d` `260,36 s`, `24e` `770,69 s`). | `bukan bug (didokumentasikan)` |
| **O-07** | `day022_fixes.md` Bagian 1–12 | *Verifikasi* | Seluruh hash, kriteria, runtime, dan cap waktu commit pada Bagian 1–12 cocok 100% terhadap `results.json` dan `git log` (`0` ketidakcocokan hash pada Bagian 12). | Tidak ada klaim salah. | 100% cocok. | `tidak ada temuan` |
| **O-08** | Dokumentasi Bagian B | *Dokumen* | Menambahkan `Bagian 13 (sesi day024f)` di `docs/analisis/day022_fixes.md` dan entri Bagian B di `docs/CHANGELOG.md`; `update_readme.py`, `check_docs.py`, dan `build_book_data.py --check` lulus. | Diterapkan & diverifikasi. | `0` pelanggaran. | `diperbaiki` |

### Jarak Waktu Commit per Sesi (`23a`–`24e`, Informatif dari `git log`)

| Sesi | Jumlah Commit | Commit Pertama (`+0800`) | Commit Terakhir (`+0800`) | Rentang Waktu |
|---|---:|---|---|---|
| `day023a` | `5` | `2026-12-12 03:24:42` | `2026-12-12 03:34:15` | `9 mnt 33 dtk` |
| `day023b` | `5` | `2026-12-12 15:48:14` | `2026-12-12 15:52:25` | `4 mnt 11 dtk` |
| `day023c` | `5` | `2026-12-12 16:18:33` | `2026-12-12 16:24:28` | `5 mnt 55 dtk` |
| `day023d` | `5` | `2026-12-12 17:41:31` | `2026-12-12 17:46:37` | `5 mnt 06 dtk` |
| `day023e` | `5` | `2026-12-12 23:21:14` | `2026-12-12 23:25:14` | `4 mnt 00 dtk` |
| `day023f` | `5` | `2026-12-12 23:38:15` | `2026-12-12 23:43:58` | `5 mnt 43 dtk` |
| `day024a` | `5` | `2026-12-13 00:09:11` | `2026-12-13 00:13:34` | `4 mnt 23 dtk` |
| `day024b` | `5` | `2026-12-13 01:03:58` | `2026-12-13 01:07:00` | `3 mnt 02 dtk` |
| `day024c` | `5` | `2026-12-13 02:15:23` | `2026-12-13 02:29:43` | `14 mnt 20 dtk` |
| `day024d` | `5` | `2026-12-13 04:13:11` | `2026-12-13 04:54:50` | `41 mnt 39 dtk` |
| `day024e` | `5` | `2026-12-13 05:05:07` | `2026-12-13 06:01:53` | `56 mnt 46 dtk` |


## Bagian 14 (sesi day024g): Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`24f`

Audit ulang menyeluruh atas seluruh butir `O-01`–`O-08` dilaksanakan sebelum memulai proyek baru `day024g` (**Xunhuan**, Q45). Tidak ditemukan regresi maupun ketidakcocokan checksum pada `14` proyek penuh (`22g`–`24c`), `make verify` grid mini `day024d`, maupun `npm run verify` grid mini `day024e` dan `day024f`; seluruh `spec_sha256` tetap utuh.

### Baseline Sebelum Audit `day024g` (`HEAD = e91dc3e3e0`)

| Sesi | `spec_sha256` (12 hex awal) | `grid_checksum_fnv1a` | Kriteria | Runtime (`results.json`) |
|---|---|---|---|---|
| `day022g` | `d3d26a490503` | `53eeac84480c13f6` | `12/0/2/0` | `2,885 s` (2w) |
| `day022h` | `e46e13cd02c4` | `42cd668aa4bbcb92` | `13/0/1/0` | `3,845 s` (2w) |
| `day022i` | `a156e2087c4f` | `e96fc4e6adf9b410` | `9/0/5/0` | `36,746 s` (4w) |
| `day022j` | `2e700696c16e` | `ef1071e8b7460799` | `13/0/1/0` | `3,805 s` (2w) |
| `day022k` | `625a78172bef` | `449105f8fe567dd2` | `12/0/2/0` | `5,061 s` (2w) |
| `day023a` | `9cb212dfbc61` | `26bf4f681a096f08` | `11/0/3/0` | `9,917 s` (2w) |
| `day023b` | `038f619dd392` | `9770b726adb36fa9` | `14/0/0/0` | `1,980 s` (2w) |
| `day023c` | `89eafc3f7def` | `5141ab3182642bfe` | `14/0/0/0` | `0,631 s` (2w) |
| `day023d` | `231ac6ce382b` | `8d1436f18fad24c4` | `14/0/0/0` | `2,089 s` (2w) |
| `day023e` | `2a26a820eea1` | `6bf85e4de1636976` | `12/0/2/0` | `0,180 s` (2w) |
| `day023f` | `fa35ed655081` | `8a309e4c76dd228d` | `14/0/0/0` | `3,190 s` (2w) |
| `day024a` | `35ff07f53e74` | `59ea51f237b41cde` | `14/0/0/0` | `1,969 s` (2w) |
| `day024b` | `83bc30f66ac1` | `7d71f3774d9c8d11` | `14/0/0/0` | `3,566 s` (2w) |
| `day024c` | `244c7387c0d5` | `1ad394ac9747791c` | `14/0/0/0` | `33,693 s` (4w) |
| `day024d` | `6982fbe30b38` | `d31bca0dfcb45bf6` | `14/0/0/0` | `260,357 s` (4w) |
| `day024e` | `d3f9c0fa6f9f` | `d594ce62b5cf1c64` | `10/0/4/0` | `770,692 s` (4w) |
| `day024f` | `5b2e07cae374` | `d2d3f686b872dcce` | `13/0/1/0` | `1.924,420 s` (4w) |

### Tabel Tindak Lanjut `O-01`–`O-08`

| Butir | Sasaran | Klasifikasi | Diagnosis & Bukti | Perbaikan | Hasil Sebelum → Sesudah | Status |
|---|---|---|---|---|---|---|
| **O-01** | `day024e` & `day024f` (TS) | *Verifikasi* | (a) Ambang `SPEC.md` `day024f` cocok prompt (`A1` `1e-12`, `A2` `1e-11`, `A3` `1e-10`, `A4` `1e-12`, `A5` `<= 2` sel kisi, `A10` `1e-10`; `m_A = 28`, `z_crit_A = 3,5699`; `H3 = 1`, `H4 >= 0,99`, `H5`/`H6`/`H10 >= 10/12`, `H7 >= 0,90`); `10/10` jangkar & `9/10` hipotesis `tercapai`. (b) `cells_classified = 607500000000000000000` dari akumulasi `BigInt` nyata cocok persis dengan `cells_classified_str` pada JSON mentah; dokumen eksplisit membedakan klasifikasi eksak vs brute force `243e9`. (c) `H1 = 0` jendela berselisih (`2.430` jendela / `243B` sel), `n_boundary_fixed = 6.902`. (d) `H7` (`K09` `belum tercapai`, `0/2.426`) bukan bug kode melainkan *dugaan hipotesis yang meleset* akibat geometri *smooth fit*: akar ganda cembung membuat $V_{\mathrm{ext}}(\psi) > \psi$ di kedua sisi $b^*$, sehingga pita tak-terbedakan `fuzzy_count / fuzzy_pred ∈ [0,7166; 1,3149]` lulus `2.426/2.426` (`100%`), sedangkan uji literal $V_{\mathrm{ext}} \le \psi$ salah pada seluruh setengah kanan (`~5×10^7` sel/jendela). (e) `loop_allocs = 0` (proksi GC `PerformanceObserver`) dan `--jitless` vs JIT (`3c90ab32b3d2cfc8`) terukur nyata di jalur `run`. (f) Runtime aktual `1.924,42 s` (`32,07` mnt, lebih cepat dari perkiraan `35–85` mnt), `11,23 ns/sel` BF 1-inti, `2,66 µs/baris` klasifikasi 1-inti, RSS `1.718,48 MB`. Rekomputasi Python 50-digit independen (`/tmp/audit_24g_partb.py`) pada `6` baris `24f` (`row_id ∈ {0, 6075000, 30375000, 60750000, 91125000, 121493925}`): `max rel_err(γ1, γ2, b*) = (1,42e-16, 2,06e-16, 1,30e-16)` dan `n_stop_diff = 0` pada `6/6` baris; pada `2` baris `S12` Lapis B (`rid ∈ {9609642, 61284413}`, `dy = 0,0025`) dengan solver Brennan–Schwartz Python independen: `|Δb_num| = 4,44e-12` dan `1,56e-12` (pembulatan 12 digit CSV). `day024e` bebas regresi (`d594ce62b5cf1c64`, `10/0/4/0`). | Tidak ada bug kode; `K09`/`H7` tetap `belum tercapai`. | `24e` `10/0/4/0`, `24f` `13/0/1/0` tetap. | `tidak ada temuan` |
| **O-02** | Dokumen `day024e`/`day024f` | *Dokumen* | Pemeriksaan `day024e_quant_nunchi-dupire.md` dan `day024f_quant_onggi-russian.md`: seluruh angka cocok `results.json`, tautan README valid, `0` sisa nama templat (`Nunchi`/`Dupire`/`Bojagi`/`Hanok` di `24f` = `0`, `Onggi` di dokumen lain = `0`), dan `24` butir teori Bagian 9 unik (`0` peringatan duplikasi). | Tidak diperlukan suntingan. | `0` ketidaksesuaian. | `tidak ada temuan` |
| **O-03** | `22g`–`24c` (`14` penuh) + `24d`–`24f` (`verify`) | *Verifikasi* | Uji ulang full run ke `/tmp/repro_24g` (`nice -n 10`): `22g` (`4,48 s`, `53eeac84480c13f6`), `22h` (`4,91 s`, `42cd668aa4bbcb92`), `22i` (`45,28 s`, `e96fc4e6adf9b410`), `22j` (`4,91 s`, `ef1071e8b7460799`), `22k` (`7,48 s`, `449105f8fe567dd2`), `23a` (`11,52 s`, `26bf4f681a096f08`), `23b` (`2,14 s`, `9770b726adb36fa9`), `23c` (`0,72 s`, `5141ab3182642bfe`), `23d` (`2,79 s`, `8d1436f18fad24c4`), `23e` (`0,27 s`, `6bf85e4de1636976`), `23f` (`4,08 s`, `8a309e4c76dd228d`), `24a` (`2,14 s`, `59ea51f237b41cde`), `24b` (`3,29 s`, `7d71f3774d9c8d11`), `24c` (`39,73 s`, `1ad394ac9747791c`). Grid mini verify: `24d` (`31,80 s`, `63d519276f8f3e59`), `24e` (`129,67 s`, `70bad68a378f64b2`), `24f` (`577,43 s`, `3c90ab32b3d2cfc8`) seluruhnya cocok 100% dengan `parity_hash_1_2_4_8` terlacak. | Seluruh `14/14` penuh + `3/3` grid mini identik 100%. | `17/17` identik. | `tidak ada temuan` |
| **O-04** | `22a`–`24f` (`23` proyek) | *Audit* | `check_project_standard.py` `0` pelanggaran pada `23/23` proyek (`22a`–`24f`), `check_docs.py` `0`, `build_book_data.py --check` `0 errors`; baris README `154` (`21p`)–`177` (`24f`) berurutan dan sesuai metadata; seluruh `23/23` nama berkas dokumen sesuai format; seluruh `104` commit `22a`–`24f` memakai `Orls967 <2410817210017@mhs.ulm.ac.id>`, `0` `claude`/`co-authored`, dan jumlah commit per sesi sesuai batas kartu masing-masing (`<= 5` untuk quant, `<= 10` untuk sim). | Tidak diperlukan perbaikan. | `23/23` bersih. | `tidak ada temuan` |
| **O-05** | `22a`–`24f` dokumen vs JSON | *Audit* | Pemeriksa `/tmp/audit_24g_partb.py` memverifikasi `spec_sha256`, `grid_checksum_fnv1a`, `logic_lines_total`, `criteria_summary`, runtime, RSS, jumlah berkas, dan `cells_*` pada seluruh `23/23` sesi. | Seluruh dokumen sinkron. | `23/23` sinkron. | `tidak ada temuan` |
| **O-06** | `22d`, `22i`, `24c`, `24d`, `24e`, `24f` (`> 30 s`) | *Optimasi* | `24f` (`1.924,42 s` 4w: klasifikasi `80,85 s` = `2,66 µs/baris`, brute force `682,00 s` = `11,23 ns/sel` terikat `2 Math.exp`, MC `849,74 s` terikat urutan `Xoshiro256PP`, `loop_allocs = 0` proksi GC): tidak ada peluang hemat `>= 20%` yang menjamin `grid_checksum_fnv1a = d2d3f686b872dcce` tetap bit-identik. `22d` (`110,35 s`), `22i` (`36,75 s`), `24c` (`33,69 s`), `24d` (`260,36 s`), dan `24e` (`770,69 s`) turut dipertahankan demi integritas checksum. | Kode tidak diubah. | Runtime & checksum tetap utuh. | `bukan bug (didokumentasikan)` |
| **O-07** | `day022_fixes.md` Bagian 1–13 | *Verifikasi* | Seluruh hash, kriteria, runtime, dan cap waktu commit pada Bagian 1–13 cocok 100% terhadap `results.json` dan `git log` (`0` ketidakcocokan hash pada Bagian 13). | Tidak ada klaim salah. | 100% cocok. | `tidak ada temuan` |
| **O-08** | Dokumentasi Bagian B | *Dokumen* | Menambahkan `Bagian 14 (sesi day024g)` di `docs/analisis/day022_fixes.md` dan entri Bagian B di `docs/CHANGELOG.md`; `update_readme.py`, `check_docs.py`, dan `build_book_data.py --check` lulus. | Diterapkan & diverifikasi. | `0` pelanggaran. | `diperbaiki` |

### Jarak Waktu Commit per Sesi (`23a`–`24f`, Informatif dari `git log`)

| Sesi | Jumlah Commit | Commit Pertama (`+0800`) | Commit Terakhir (`+0800`) | Rentang Waktu |
|---|---:|---|---|---|
| `day023a` | `5` | `2026-12-12 03:24:42` | `2026-12-12 03:34:15` | `9 mnt 33 dtk` |
| `day023b` | `5` | `2026-12-12 15:48:14` | `2026-12-12 15:52:25` | `4 mnt 11 dtk` |
| `day023c` | `5` | `2026-12-12 16:18:33` | `2026-12-12 16:24:28` | `5 mnt 55 dtk` |
| `day023d` | `5` | `2026-12-12 17:41:31` | `2026-12-12 17:46:37` | `5 mnt 06 dtk` |
| `day023e` | `5` | `2026-12-12 23:21:14` | `2026-12-12 23:25:14` | `4 mnt 00 dtk` |
| `day023f` | `5` | `2026-12-12 23:38:15` | `2026-12-12 23:43:58` | `5 mnt 43 dtk` |
| `day024a` | `5` | `2026-12-13 00:09:11` | `2026-12-13 00:13:34` | `4 mnt 23 dtk` |
| `day024b` | `5` | `2026-12-13 01:03:58` | `2026-12-13 01:07:00` | `3 mnt 02 dtk` |
| `day024c` | `5` | `2026-12-13 02:15:23` | `2026-12-13 02:29:43` | `14 mnt 20 dtk` |
| `day024d` | `5` | `2026-12-13 04:13:11` | `2026-12-13 04:54:50` | `41 mnt 39 dtk` |
| `day024e` | `5` | `2026-12-13 05:05:07` | `2026-12-13 06:01:53` | `56 mnt 46 dtk` |
| `day024f` | `5` | `2026-12-13 09:42:31` | `2026-12-13 12:20:00` | `2 jam 37 mnt 29 dtk` |
