# `day024c` — Hanok: Prepayment PSA 4,86 Juta Sel, OAS Hull–White, Konveksitas Negatif, dan Punuk Biaya Opsi MBS (`Q40`)

## 1. Identitas dan Ringkasan Proyek

- **FAKTA:** Proyek `day024c` (**Hanok**, konsep **Q40**) mengimplementasikan mesin penilaian sekuritas pass-through KPR (*mortgage-backed securities*, MBS) beserta strip *interest-only* (`IO`) dan *principal-only* (`PO`) dalam Go `1.22+` (`go1.27.4`, `arm64`, standard library murni, `0` baris `require` eksternal) dengan tiga lapis eksperimen sintetis (`seed = 2026121340`, `data_source: "synthetic"`, tanpa jaringan):
  - **Lapis A (`4.860.000` sel = `50×` sim terbesar `97.200`, `108.000` seri):** arus kas prepayment PSA deterministik dengan aliran chunk berbatas memori dan nol alokasi heap pada loop sel (`loop_allocs = 0`).
  - **Lapis B (`810` sel × `2.048` lintasan antitetik × `360` bulan × `3` kurva):** simulasi eksak Hull–White satu faktor, model prepayment `M0`/`M1`/`M2`, OAS dan Z-spread lewat Brent, biaya opsi, durasi/konveksitas efektif, dan dekomposisi strip IO/PO.
  - **Lapis C (`12` sel × `3` ukuran `{256, 1.024, 4.096}` × `16` seed):** regresi laju konvergensi Monte Carlo.
- **HASIL:** Seluruh **`14/14` kriteria (`K01`–`K14`) `tercapai`**, **`10/10` jangkar (`A1`–`A10`) `tercapai`**, dan **`10/10` hipotesis (`H1`–`H10`) `tercapai`** (`vacuous_flags = []`). Dua full run identik bit-demi-bit menghasilkan `grid_checksum_fnv1a = 1ad394ac9747791c` (digest Lapis A `26f4c9c4f6ae02a3`, B `67a1151811841d8b`, C `ba25169c6eade099`) dalam `33,693 dtk` (`4` worker, puncak RSS `441,08 MB`, jauh di bawah batas `600 s` dan `2 GiB`).
- **Jawaban Jujur Pertanyaan Tunggal:** (i) Mesin PSA deterministik memenuhi identitas anuitas (`1,368e-13`), identitas par (`1,843e-14` pada `108.000` sel par), konservasi pokok (`2,442e-15`), putar-balik yield (`1,028e-13`), serta monotonitas WAL/durasi/harga dan konveksitas positif dengan **`0` pelanggaran** di seluruh `4.860.000` sel; (ii) di bawah Hull–White dan refinancing S-curve, konveksitas efektif menjadi negatif pada `80/96 = 83,33%` sel `M1` dekat-uang (dan `176/270` seluruh sel `M1` hingga `-590,0`), durasi IO menjadi negatif pada `239/270 = 88,52%` sel `M1` (hingga `-120,19`) dan `202/270` sel `M2` (vs `0/270` pada plasebo `M0`), biaya opsi naik terhadap volatilitas (`179/180 = 99,44%`) dan turun oleh burnout (`251/270 = 92,96%`); (iii) **usulan tabel konsep ("OAS/biaya opsi turun monoton saat suku bunga turun" maupun sebaliknya) tidak benar**: biaya opsi berbentuk **punuk** (*hump-shaped*) dengan puncak di wilayah dekat-uang (`incentive ∈ [-0,25%; +1,25%]`) pada **`60/60 = 100%`** kelompok `M1`/`M2`, sehingga melanggar klaim "tidak turun saat $L$ turun" pada **`133/480` (`27,71%`)** pasangan bertetangga (`124/480` di atas `0,5 bp`) dan melanggar klaim "turun saat $L$ turun" pada **`347/480` (`72,29%`)** pasangan.

## 2. Masalah, Tujuan, dan Pencarian Keunikan

- **ASUMSI:** Pemilik rumah memegang opsi beli (*call option*) atas pokok KPR pada nilai par `1` kapan saja; investor MBS berposisi jual atas opsi pelunasan dipercepat tersebut, sehingga kenaikan harga terbatas saat suku bunga turun (*price compression* / konveksitas negatif) dan durasi strip bunga (`IO`) berbalik negatif ketika pelunasan dipercepat menggerus aliran kupon masa depan.
- **FAKTA (Pencarian Keunikan):** Pencarian `git grep -ilE "\bmbs\b|\bmortgage\b|\bkpr\b|prepay|\bpsa\b|\boas\b|option.adjusted|hull.white|z.spread|negative convexity|konveksitas negatif" -- docs projects` hanya menemukan dua proyek suku bunga Hull–White sebelumnya (`day002i_hull_white` untuk Bermudan swaption pohon trinomial dan `day003e_cva_wrong_way` untuk CVA/Wrong-Way Risk). Tidak ada satu pun proyek terdahulu yang membahas sekuritas pass-through KPR, prepayment PSA, refinancing S-curve, burnout, Z-spread vs OAS, biaya opsi berbentuk punuk, konveksitas negatif, maupun dekomposisi IO/PO. Nama **Hanok** (rumah tradisional Korea) dipasangkan dengan pegangan `psa`.

## 3. Spesifikasi Terkunci dan Arsitektur Sistem

- **`spec_sha256`:** `244c7387c0d5b0610d5d66257da33252641189be5b3d6440155ec8d4683204a5` (dikunci sebelum run; tidak diubah).
- **Keluaran Terlacak (`outputs/day024c/`):** `results.json` (`10.649` byte), `psa_summary.csv.gz` (`116.907` byte, `1.620` baris agregat), `psa_sample.csv.gz` (`814.145` byte, `20.000` baris sampel setiap sel ke-`243`), `oas.csv.gz` (`65.365` byte, `810` baris Lapis B), dan `convergence.csv.gz` (`5.553` byte, `576` baris Lapis C). Seluruh arsip dikompres `gzip` `mtime = 0` dan masing-masing jauh di bawah batas `8 MiB`. Dump penuh `4.860.000` baris hanya tersedia opsional lewat `--dump-full /tmp/...` dan tidak dilacak git.

## 4. Uraian Kode dan Modul

Seluruh implementasi berada di `projects/go/day024c_hanok_psa/` (`21` berkas terlacak `<= 60`, `1` fungsi tes):

- `internal/rng/rng.go`: `SplitMix64`, `Xoshiro256PP`, `UnitOpen`, `NormPair` (polar Marsaglia), `mulOnly`/`MulNoFMA` (`//go:noinline` pencegah kontraksi `FMADDD` `arm64`), `InvNormCDF`, `FormatFloat`, dan `AppendFloat` (bebas alokasi).
- `internal/curve/curve.go`: kurva forward dan diskonto Nelson–Siegel tergeser level (`ForwardRate`, `NegLogP0`, `DiscountP0`, `ZeroYield`, `ParSwap10Y`, `InitialMortgageRate`).
- `internal/hullwhite/hullwhite.go`: fungsi tanpa pembatalan `GSmall`, varians terintegrasi `V`, pembebanan afin `B`, transisi Gauss + Cholesky `2×2` eksak (`NewStepParams`, `Step`), pra-komputasi koefisien afin `NewAffineTable`, tabel normal CRN `BuildNormalTable`, bank lintasan per `(a, σ)` `SimulatePathBank`, dan konstruktor kurva `BuildCurvePaths`.
- `internal/annuity/annuity.go`: tabel faktor anuitas `NewTable`, anuitas tertutup `AnnuityPVClosed`, dan profil saldo terjadwal 0-PSA `SchedBalanceCurve` untuk burnout `M2`.
- `internal/psa/psa.go`: tabel `SMM` dan pangkat diskonto `y`, `y ± 1 bp` (`NewTables`), evaluasi sel Lapis A bebas alokasi `EvalCell`, dan inversi yield Newton-Horner pada $\ln P(y)$ (`SolveYieldNewton`).
- `internal/prepay/prepay.go`: model prepayment `M0`, `M1` (S-curve arctan), dan `M2` (burnout) melalui `CPRBaseline`, `CPR`, dan `SMMFromCPR`.
- `internal/mbs/mbs.go`: `PrecomputeOASDisc` dan `EvalCurve` yang menghitung arus kas `PT`, `IO`, `PO`, galat dekomposisi strip per lintasan per bulan, SE antitetik (`1.024` pasangan), dan arus kas statis sepanjang $x \equiv 0$.
- `internal/spread/spread.go`: pemecah akar `Brent` (tol `1e-12`), `PriceFromDCF`, `PriceStatic`, `SolveOAS`, `SolveZSpread`, dan `SpreadSE` (beda pusat `±1 bp`).
- `internal/risk/risk.go`: `EffectiveDurConv` untuk durasi dan konveksitas efektif (`±25 bp` pergeseran $L$).
- `internal/convergence/convergence.go`: `BuildSpecs`, `OLSSlope`, `evalSingleStream`, dan `Run` untuk `12` sel Lapis C.
- `internal/treehash/treehash.go`: `UpdateBytes`, `CombineDigests`, dan `CombineThree` untuk checksum pohon FNV-1a 64-bit yang invarian terhadap jumlah worker dan urutan eksekusi.
- `internal/grid/grid.go`: `BuildLayerASpecs` (`108.000` seri), `RunLayerA` (streaming chunk `1.080` seri, reduksi kanonik terurut ID), `BuildLayerBSpecs` (`810` sel), `RunLayerB`, `RunLayerC`, dan `BuildMiniBundle`/`RunMiniChecksum`.
- `internal/eval/eval.go`: `EvaluateCriterion`, `CheckVacuousDetector`, `MeasureLoopAllocs`, `RunAnchors`, `RunHypotheses`, `BuildCriteria`, dan `CountLogicLines`.
- `internal/ioout/ioout.go`, `cmd/hanok/main.go`, dan `selftest_test.go` (`TestHanokSelftest`).

## 5. Metode, Alur Kerja, dan Ringkasan Lapis A–C

1. **Lapis A (`4.860.000` sel, `4,240 s`):** Grid basis poin bilangan bulat (`c_bp`, `s_bp`, `y_bp`) memastikan uji par `y_bp == c_bp - s_bp` eksak. Tabel anuitas, `SMM`, dan diskonto dibagi baca-saja ke `4` worker dalam chunk `1.080` seri; hasil direduksi dalam urutan `seriesID` kanonik sehingga rata-rata `psa_summary.csv.gz` dan digest pohon bit-identik untuk `1/2/4/8` worker.

| PSA (`term=360, age=0`) | Kelompok | `n` | Harga Rata-rata `[min, maks]` | WAL Rata-rata | ModDur Rata-rata | Conv Rata-rata |
|---:|---|---:|---|---:|---:|---:|
| `0` | `premium` | `4.300` | `1,4904 [1,0182; 2,9400]` | `21,195` | `11,336` | `197,42` |
| `0` | `par` | `200` | `1,0000 [1,0000; 1,0000]` | `20,306` | `10,125` | `165,76` |
| `0` | `discount` | `4.500` | `0,7151 [0,3192; 0,9824]` | `19,456` | `8,872` | `133,58` |
| `100` | `premium` | `4.300` | `1,3141 [1,0137; 2,1526]` | `12,112` | `7,821` | `103,30` |
| `100` | `par` | `200` | `1,0000 [1,0000; 1,0000]` | `11,753` | `7,024` | `85,25` |
| `100` | `discount` | `4.500` | `0,7882 [0,4655; 0,9866]` | `11,411` | `6,292` | `69,36` |
| `300` | `premium` | `4.300` | `1,1767 [1,0093; 1,5924]` | `5,912` | `4,608` | `36,01` |
| `300` | `discount` | `4.500` | `0,8588 [0,6211; 0,9909]` | `5,742` | `4,074` | `27,63` |
| `600` | `premium` | `4.300` | `1,1105 [1,0065; 1,3522]` | `3,407` | `2,933` | `13,24` |
| `600` | `discount` | `4.500` | `0,9022 [0,7272; 0,9936]` | `3,359` | `2,779` | `11,67` |
| `1100` | `premium` | `4.300` | `1,0729 [1,0046; 1,2261]` | `2,152` | `1,956` | `5,24` |
| `1100` | `discount` | `4.500` | `0,9316 [0,8044; 0,9955]` | `2,136` | `1,922` | `5,02` |

2. **Lapis B (`810` sel, `15,745 s`):** Normal CRN (`1.024` pasangan antitetik × `360` bulan) diindeks `(seed, pair_idx, month)`. Untuk tiap `6` pasangan `(a, σ)`, lintasan `(x, I)` dan $\exp(-B_k x)$ dibangun sekali lalu dipakai bersama oleh seluruh kurva $L$ dan $L \pm 25\,\mathrm{bp}$. Irisan acuan `c = 6%, a = 0,10, σ = 0,010`:

| `L` (bp) | Insentif `c - m0` | `M0` OptCost / Conv / DurIO | `M1` OptCost / Conv / DurIO / DurPO | `M2` OptCost / Conv / DurIO |
|---:|---:|---|---|---|
| `-200` | `+1,98%` | `+0,33 bp` / `+121,3` / `+7,20` | `+0,21 bp` / `+4,7` / `-17,91` / `+2,54` | `-0,64 bp` / `+29,2` / `-5,37` |
| `-150` | `+1,47%` | `+0,33 bp` / `+115,9` / `+7,02` | `+2,67 bp` / `-0,7` / `-41,19` / `+4,83` | `-0,13 bp` / `+24,7` / `-15,40` |
| `-100` | `+0,96%` | `+0,32 bp` / `+110,7` / `+6,86` | `+16,32 bp` / `-30,0` / `-73,16` / `+10,15` | `+6,32 bp` / `+0,6` / `-32,20` |
| `-50` | `+0,44%` | `+0,31 bp` / `+105,8` / `+6,69` | **`+60,38 bp`** / `-268,6` / `-79,38` / `+17,78` | **`+35,97 bp`** / `-209,3` / `-43,20` |
| `0` | `-0,08%` | `+0,31 bp` / `+101,1` / `+6,54` | `+46,87 bp` / `-274,7` / `-49,01` / `+18,95` | `+30,87 bp` / `-215,5` / `-29,42` |
| `+50` | `-0,60%` | `+0,30 bp` / `+96,7` / `+6,38` | `+28,96 bp` / `-190,5` / `-28,36` / `+17,58` | `+19,00 bp` / `-140,1` / `-17,00` |
| `+100` | `-1,13%` | `+0,29 bp` / `+92,4` / `+6,24` | `+16,34 bp` / `-123,1` / `-15,58` / `+15,53` | `+10,49 bp` / `-75,1` / `-8,57` |
| `+150` | `-1,65%` | `+0,29 bp` / `+88,4` / `+6,09` | `+8,63 bp` / `-52,9` / `-7,28` / `+13,31` | `+5,41 bp` / `-16,9` / `-2,98` |
| `+200` | `-2,18%` | `+0,28 bp` / `+84,5` / `+5,95` | `+4,33 bp` / `-1,6` / `-2,22` / `+11,47` | `+2,69 bp` / `+23,4` / `+0,41` |

3. **Ketergantungan Vega & Mean Reversion (`c = 6%, L = -50 bp`, insentif `+0,44%`):** pada `a = 0,03`, biaya opsi `M1` naik dari `+38,70 bp` (`σ = 0,005`) → `+84,24 bp` (`0,010`) → `+118,45 bp` (`0,015`) (`M2`: `+24,37` → `+53,33` → `+78,59 bp`); pada `a = 0,10`, `M1` naik dari `+25,74` → `+60,38` → `+90,86 bp` (`M2`: `+15,50` → `+35,97` → `+55,65 bp`). Puncak global biaya opsi mencapai `+122,98 bp` (`M1`) dan `+79,67 bp` (`M2`).
4. **Lapis C (`12` sel, `10,400 s`):** Kemiringan regresi $\ln \mathrm{sd}_n$ atas $\ln n$ seluruh `12/12` sel berada di `[-0,6086; -0,3478]` (rata-rata `-0,4911`, konsisten dengan teori `-0,5`).

## 6. Jangkar (`A1`–`A10`) dan Hipotesis (`H1`–`H10`)

### Jangkar (`m_A = 50`, `z_crit_A = 3,7190164854556764`)

| ID | Metode (`method`) | `abs_error` | `tolerance` | Status |
|---|---|---:|---:|---|
| `A1` | `independent_method` | `1,368e-13` | `1e-12` | `tercapai` |
| `A2` | `exact` | `1,843e-14` | `1e-12` | `tercapai` |
| `A3` | `exact` | `2,442e-15` | `1e-12` | `tercapai` |
| `A4` | `independent_method` | `1,028e-13` | `1e-10` | `tercapai` |
| `A5` | `independent_method` | `0,9448` | `3,7190` | `tercapai` |
| `A6` | `independent_method` | `1,7524` | `3,7190` | `tercapai` |
| `A7` | `exact` | `3,997e-15` | `1e-12` | `tercapai` |
| `A8` | `exact` | `1,763e-12` | `1e-08` | `tercapai` |
| `A9` | `exact` | `0,5537` | `3,7190` | `tercapai` |
| `A10` | `exact` | `0` | `0` | `tercapai` |

### Hipotesis (`H1`–`H10`)

| ID | Klaim | Terukur | Ambang | Status |
|---|---|---:|---:|---|
| `H1` | `wal` & `mac_dur` tak naik dalam PSA (`108.000` seri) | `0` pelanggaran | `0` | `tercapai` |
| `H2` | Premium tak naik & diskon tak turun dalam PSA | `0` pelanggaran | `0` | `tercapai` |
| `H3` | `mod_dur > 0` & `eff_conv > 0` (`4.860.000` sel) | `0` pelanggaran | `0` | `tercapai` |
| `H4` | `M1` dekat-uang (`[-0,25%; 1,75%]`): `eff_conv_pt < 0` | `0,8333` (`80/96`) | `>= 0,75` | `tercapai` |
| `H5` | `M1`: `eff_dur_io < 0` (`270` sel) | `0,8852` (`239/270`) | `>= 0,75` | `tercapai` |
| `H6` | Punuk biaya opsi `M1`/`M2` di `[-0,25%; 1,25%]` (`60` kelompok) | `1,0000` (`60/60`) | `>= 0,90` | `tercapai` |
| `H7` | Vega `σ = 0,005 → 0,010 → 0,015` (tol `0,5 bp`, `180` deret) | `0,9944` (`179/180`) | `>= 0,90` | `tercapai` |
| `H8` | Burnout `option_cost(M2) <= option_cost(M1) + 0,5 bp` (`270` pasang) | `0,9296` (`251/270`) | `>= 0,90` | `tercapai` |
| `H9` | Plasebo `M0` (`PLB_M0_NOREFI`, `270` sel) | `0` pelanggaran | `0` | `tercapai` |
| `H10` | Konvergensi MC Lapis C (`slope ∈ [-0,70; -0,30]`, `12` sel) | `1,0000` (`12/12`) | `>= 0,83` | `tercapai` |

## 7. Status Pencapaian (`K01`–`K14`)

| ID | Status | Terukur (`measured`) | Ambang (`threshold`) |
|---|---|---|---|
| `K01` | `tercapai` | `A=4860000(series=108000),B=810,C=12,mult=50x,non_finite=0,bounds_viol=0,max_gz=814145B` | `A=4860000,B=810,C=12,mult=50x,non_finite=0,max_gz<=8MiB` |
| `K02` | `tercapai` | `A1=1.368e-13,A2=1.843e-14` | `A1<=1.00e-12,A2<=1.00e-12` |
| `K03` | `tercapai` | `A3=2.442e-15,A4=1.028e-13` | `A3<=1.00e-12,A4<=1.00e-10` |
| `K04` | `tercapai` | `A5=9.448e-01,A6=1.752e+00` | `A5<=3.72e+00,A6<=3.72e+00` |
| `K05` | `tercapai` | `A7=3.997e-15,A8=1.763e-12` | `A7<=1.00e-12,A8<=1.00e-08` |
| `K06` | `tercapai` | `A9=5.537e-01,A10=0.000e+00` | `A9<=3.72e+00,A10<=0.00e+00` |
| `K07` | `tercapai` | `H1=0,H2=0,H3=0` | `H1=0,H2=0,H3=0` |
| `K08` | `tercapai` | `H4=0.8333,H5=0.8852` | `H4>=0.75,H5>=0.75` |
| `K09` | `tercapai` | `H6=1.0000,H7=0.9944,H8=0.9296` | `H6>=0.90,H7>=0.90,H8>=0.90` |
| `K10` | `tercapai` | `H9_viol=0` | `H9_viol=0` |
| `K11` | `tercapai` | `H10=1.0000(slopes=[-0.609,-0.348])` | `H10>=0.83(>=10/12)` |
| `K12` | `tercapai` | `fail_a=false,fail_b=false,fail_c=false,fail_d=false,concept_viol=133/480` | `main_claim_failed=false` |
| `K13` | `tercapai` | `probes=3/3,min_se_spread=6.6605e-07,flags=0` | `probes=3/3,min_se_spread>=1e-12` |
| `K14` | `tercapai` | `parity_1248=true(f30a32ef40f755a5),spec_sha256=244c7387c0d5,loop_allocs=0,elapsed=33.69s,rss=441.08MB` | `parity=true,spec_locked,loop_allocs=0,elapsed<=600s,rss<=2048MB` |

## 8. Jika Belum Tercapai, Determinisme, dan Uji Usulan Tabel Konsep

- **FAKTA (Kriteria Gagal):** `0` kriteria `belum tercapai`, `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`. Namun secara substantif, **usulan monotonitas tabel konsep `Q40` tidak terdukung**: dari `480` pasangan $L$ bertetangga (`M1`/`M2`), biaya opsi melanggar "tidak turun saat $L$ turun" pada `133/480` (`27,71%`) pasangan dan melanggar "turun saat $L$ turun" pada `347/480` (`72,29%`) pasangan karena sifat punuk nilai waktu opsi (*time value* maksimum saat opsi *at-the-money*, menyusut baik di *deep-OTM* maupun *deep-ITM*).
- **Determinisme & Paritas:** Dua full run identik menghasilkan `grid_checksum_fnv1a = 1ad394ac9747791c` serta SHA-256 bit-identik pada seluruh `4` arsip `.csv.gz` (`psa_summary`: `f48da169a78f7817`, `psa_sample`: `7b3cc23a9728423e`, `oas`: `6f7105b9bc20d72a`, `convergence`: `f86d8efebd838db1`). `--check-parity` menghasilkan `f30a32ef40f755a5` identik untuk `workers ∈ {1, 2, 4, 8}`. `go vet ./...`, `go test -race ./...`, dan salinan `/tmp/hanok_copy` seluruhnya lulus; `loop_allocs = 0` diverifikasi baik dengan `testing.AllocsPerRun` maupun `runtime.MemStats`.

## 9. Landasan Teori Sekuritas Pass-Through KPR dan OAS (`Q40`, `24` Butir Unik)

1. **Amortisasi KPR Berjadwal Konstan (`annuity.Factor`):** Setiap bulan $i$, pembayaran terjadwal $\mathrm{pay}_i = B_{i-1} r / (1 - (1+r)^{-(n-i+1)})$ menyeimbangkan kupon kotor $B_{i-1}r$ dan pengurangan pokok $\mathrm{sched}_i$ hingga saldo tepat nol di bulan $n$.
2. **Kurva Ramp Prepayment PSA (`psa.SMMDirect`):** Model *Public Securities Association* menaikkan laju pelunasan tahunan $\mathrm{CPR}_i$ secara linier selama `30` bulan pertama menuju `6% × PSA/100` lalu datar, yang mencerminkan pematangan pool KPR (*seasoning*).
3. **Konversi CPR ke Single Monthly Mortality (`prepay.SMMFromCPR`):** Laju pelunasan bulanan $\mathrm{SMM} = 1 - (1 - \mathrm{CPR})^{1/12}$ memastikan probabilitas sintas pokok bulanan majemuk tepat sama dengan $1 - \mathrm{CPR}$ dalam setahun.
4. **Identitas Harga Par Pass-Through (`psa.EvalCell`):** Ketika yield investor $y$ sama dengan kupon bersih $c - s$, arus kas $\mathrm{CF}_i = B_{i-1}y_m + (B_{i-1} - B_i)$ membentuk deret teleskopik sehingga $P(c - s) = 1$ untuk sembarang jadwal PSA, umur, dan jangka.
5. **Konservasi Pokok dan Weighted Average Life (`psa.EvalCell`):** Karena setiap pengurangan saldo adalah $\mathrm{sched}_i + \mathrm{pre}_i$ dengan $B_n = 0$, jumlah pokok tepat `1` dan $\mathrm{WAL} = \sum (i/12)(\mathrm{sched}_i + \mathrm{pre}_i)$ menyusut monoton terhadap kenaikan kecepatan PSA.
6. **Inversi Yield via Newton pada Log-Harga (`psa.SolveYieldNewton`):** Memecahkan $\ln P(y) - \ln P_{\mathrm{target}} = 0$ dengan skema Horner melinierkan kurva harga-yield (turunan $-\mathrm{ModDur}$) sehingga konvergen kuadratik dalam `4`–`6` iterasi di seluruh `4.860.000` sel tanpa `math.Pow`.
7. **Konveksitas Positif Arus Kas Deterministik (`psa.EvalCell`):** Tanpa opsi yang bergantung suku bunga, $P''(y) = \sum \frac{i(i+1)}{144}\mathrm{CF}_i(1+y/12)^{-i-2} > 0$, sehingga seluruh `4.860.000` sel Lapis A berkonveksitas positif ketat.
8. **Kurva Awal Nelson–Siegel Tergeser Level (`curve.NegLogP0`):** Integrasi eksak kurva forward $f(0,t;L) = \beta_0 + L + \beta_1 e^{-t/\tau} + \beta_2(t/\tau)e^{-t/\tau}$ menghasilkan harga obligasi nol $P(0,t;L)$ tertutup untuk pergeseran paralel $\pm 25\,\mathrm{bp}$ maupun grid $L \in [-200; +200]\,\mathrm{bp}$.
9. **Proses Short-Rate Hull–White Satu Faktor (`hullwhite.NewAffineTable`):** Dekomposisi $r(t) = x(t) + \varphi(t)$ dengan $dx = -a x\,dt + \sigma\,dW$ menyesuaikan kurva awal $P(0,t;L)$ secara eksak melalui fungsi kalibrasi $\varphi(t) = f(0,t) + \frac{\sigma^2}{2a^2}(1 - e^{-at})^2$.
10. **Varians Terintegrasi OU Bebas Pembatalan (`hullwhite.GSmall`):** Evaluasi deret Taylor $k=3\dots 14$ untuk $g(u) = u - 2(1-e^{-u}) + \frac{1}{2}(1-e^{-2u})$ pada $u < 0{,}05$ menjaga ketelitian `float64` penuh pada $a = 0{,}03, \Delta = 1/12$ tempat pengurangan naif kehilangan 6–7 digit.
11. **Simulasi Eksak Bersama $(x_{t+\Delta}, \Delta I_t)$ (`hullwhite.NewStepParams`, `hullwhite.Step`):** Faktorisasi Cholesky $2\times 2$ atas kovarians analitik Gauss menghasilkan lintasan bebas bias diskretisasi waktu sehingga diskonto $D(T)$ memenuhi sifat martingale $\mathbb{E}[D(T)] = P(0,T)$ hingga `T = 30` tahun.
12. **Harga Obligasi Afin Hull–White (`hullwhite.BondPriceAt`, `hullwhite.BuildCurvePaths`):** Bentuk tertutup $P(t, T) = A(t, T)\exp(-B(t, T)x(t))$ memisahkan bagian deterministik $A_k(t; L)$ dari peubah negara $x(t)$, memungkinkan pra-komputasi lintas lintasan dan level kurva.
13. **Suku KPR Berbasis Par Swap 10 Tahun (`curve.ParSwap10Y`):** Suku bunga refinancing $m(t) = \frac{1 - P(t, t+10)}{\sum_{k=1}^{10} P(t, t+k)} + 1{,}5\%$ mereduksi persis ke suku datar majemuk tahunan pada kurva datar dan menggerakkan insentif $c - m(t_{i-1})$ tanpa *look-ahead*.
14. **Fungsi Respons Refinancing S-Curve (`prepay.CPR`):** Model `M1` memakai kurva $\arctan(400(c - m(t_{i-1}) - 0{,}005))$ yang memetakan insentif refinancing ke lonjakan CPR hingga `55%` (dibatasi `99%`), mencerminkan ambang biaya transaksi `50 bp` dan saturasi pelunasan.
15. **Mekanisme Burnout Rasio Saldo (`prepay.CPR`, `annuity.SchedBalanceCurve`):** Model `M2` mengalikan suku refinancing dengan rasio $B_{i-1}/B_{i-1}^{\mathrm{terjadwal}} \in [0,1]$, memodelkan kelelahan pool saat peminjam paling responsif sudah keluar lebih awal sehingga melemahkan biaya opsi dan konveksitas negatif.
16. **Dekomposisi Strip IO dan PO (`mbs.EvalCurve`):** Memisahkan arus kas bunga investor $\mathrm{CF}_{IO} = B_{i-1}(c-s)/12$ dan pokok $\mathrm{CF}_{PO} = \mathrm{sched}_i + \mathrm{pre}_i$ menjamin identitas eksak $\mathrm{CF}_{IO} + \mathrm{CF}_{PO} = \mathrm{CF}_{PT}$ serta $P_{IO} + P_{PO} = P_{PT}$ di setiap lintasan dan sel.
17. **Durasi Negatif Strip Interest-Only (`risk.EffectiveDurConv`):** Saat suku bunga turun di bawah kupon, percepatan refinancing memutus saldo pokok dan memusnahkan kupon masa depan lebih cepat daripada efek penurunan tingkat diskonto, membalik durasi `IO` menjadi sangat negatif (hingga `-120,19` pada `M1`).
18. **Option-Adjusted Spread dan Dekomposisi Rata-rata DCF (`spread.SolveOAS`):** Karena $e^{-\mathrm{OAS}\cdot t_i}$ bebas lintasan, harga MBS pada sebarang OAS sama dengan $\sum \overline{\mathrm{DCF}}_i e^{-\mathrm{OAS}\cdot t_i}$, memungkinkan penyelesaian Brent `1e-12` tanpa mensimulasikan ulang lintasan.
19. **Zero-Volatility Spread dan Biaya Opsi (`spread.SolveZSpread`):** Z-spread mendiskontokan arus kas statis di sepanjang lintasan $x \equiv 0$ dengan $P(0, t_i)e^{-zt_i}$ hingga menyamai harga pasar; selisih `option_cost = Z - OAS` mengukur premi opsi pelunasan yang diserahkan investor kepada peminjam.
20. **Punuk Biaya Opsi dan Vega Positif (`eval.RunHypotheses`):** Seperti opsi beli berdasar obligasi, nilai waktu opsi prepayment memuncak saat insentif dekat nol (`[-0,25%; +1,25%]`), menyusut di *deep-OTM* dan *deep-ITM*, serta membesar saat volatilitas suku bunga $\sigma$ naik atau *mean reversion* $a$ turun.
21. **Konveksitas Efektif Negatif dengan Common Random Numbers (`risk.EffectiveDurConv`, `hullwhite.BuildNormalTable`):** Pergeseran paralel $L \pm 25\,\mathrm{bp}$ menggunakan tabel normal identik `(seed, pair_idx, month)` meredam derau beda kedua sehingga kompresi harga dekat-uang menghasilkan konveksitas negatif yang stabil (`-590,0` hingga `-1,6` pada `M1`).
22. **Variat Antitetik dan Galat Baku Spread (`mbs.EvalCurve`, `spread.SpreadSE`):** Memasangkan lintasan $(Z, -Z)$ dan menghitung varians atas `1.024` rata-rata pasangan menghasilkan `se_price` tak bias; metode delta $\mathrm{se}_{\mathrm{spread}} = \mathrm{se}_{\mathrm{price}} / |\partial P/\partial \mathrm{OAS}|$ memberi ambang uji plasebo `M0`.
23. **Laju Konvergensi Monte Carlo $O(n^{-1/2})$ (`convergence.Run`, `convergence.OLSSlope`):** Regresi log-log simpangan baku harga lintas `16` seed independen pada $n \in \{256, 1.024, 4.096\}$ memverifikasi kemiringan teoretis `-0,5` di seluruh `12` sel Lapis C (rata-rata `-0,4911`).
24. **Checksum Pohon FNV-1a dan Penjaga Non-FMA (`treehash.CombineDigests`, `rng.MulNoFMA`):** Menggabungkan digest `64-bit` big-endian per seri/sel secara hierarkis menjamin paritas bit lintas `1/2/4/8` worker dan plasebo urutan, sementara isolasi `mulOnly` `//go:noinline` mencegah kontraksi `FMADDD` pada `arm64`.

## 10. Kesimpulan, Batasan Model, dan Deviasi

- **BATAS MODEL:** Simulasi memakai Hull–White satu faktor (tidak menangkap perubahan kemiringan/pelintiran kurva dua faktor), prepayment tanpa risiko kredit/gagal bayar (*default*), dan Z-spread statis dievaluasi pada lintasan $x(t) \equiv 0$ dalam rumus afin Hull–White ($P(t, t+k) = A_k(t; L)$) sesuai pembacaan harfiah spesifikasi.
- **Deviasi:**
  1. **Z-spread lintasan `x ≡ 0`:** Spesifikasi prompt menuliskan "arus kas statis sepanjang lintasan `x ≡ 0`", yang dikunci di `SPEC.md` sebagai $P(t, t+k) = A_k(t; L)$ (suku koreksi konveksitas $\frac{1}{2}[V(t,T)-V(0,T)+V(0,t)]$ tetap pada $x=0$, menghasilkan puncak `~60 bp` untuk `M1` dan `~36 bp` untuk `M2` pada irisan acuan, selaras dengan prototipe prompt `~64 bp` / `~38 bp`). Perbandingan alternatif terhadap kurva forward murni ($\sigma = 0$) juga diverifikasi di `/tmp` dan menghasilkan pola punuk serta vega positif yang identik.
  2. **Isolasi non-FMA `arm64`:** Pada Go `1.27.4` `arm64`, `p := a*b; return p + c` dalam satu fungsi `//go:noinline` tetap dikontraksi menjadi `FMADDD` oleh compiler (tertangkap uji `(1+2^-27)*(1-2^-27) - 1 == 0`); pemisahan perkalian ke fungsi `mulOnly` `//go:noinline` memecahkan kontraksi secara terverifikasi.
  3. **Pencarian keunikan:** `rg` tidak tersedia di `PATH`, sehingga pencarian dijalankan memakai `git grep -ilE` dengan pola identik; dua proyek Hull–White lama (`day002i`, `day003e`) terkonfirmasi tidak memuat MBS/PSA/OAS/IO-PO.

## 11. Referensi dan Jejak Bukti

- **Referensi Teori:** Fabozzi, F. J. (2006), *The Handbook of Mortgage-Backed Securities*; Brigo, D. & Mercurio, F. (2006), *Interest Rate Models — Theory and Practice* (Bab 3: Hull–White 1F & simulasi eksak); Glasserman, P. (2004), *Monte Carlo Methods in Financial Engineering* (CRN & variat antitetik); Nelson, C. R. & Siegel, A. F. (1987), *Parsimonious Modeling of Yield Curves*.
- **Artefak Lokal:**
  - Proyek (`21` berkas terlacak, `logic_lines_total = 3.472`, `catalog = 130`, `non_catalog = 3.342`): [README proyek](../../projects/go/day024c_hanok_psa/README.md), [SPEC terkunci](../../projects/go/day024c_hanok_psa/SPEC.md), `projects/go/day024c_hanok_psa/{go.mod,.gitignore,meta.json,selftest_test.go,cmd/hanok/main.go,internal/{rng,curve,hullwhite,annuity,psa,prepay,mbs,spread,risk,convergence,treehash,grid,eval,ioout}/*.go}`.
  - Keluaran terverifikasi: `outputs/day024c/{results.json,psa_summary.csv.gz,psa_sample.csv.gz,oas.csv.gz,convergence.csv.gz}`.
