# Penjelasan Proyek `day021p_sim_jiaozi-ts`: Jiaozi — Simulasi Federasi Mata Uang Lokal dan Sirkulasi Token Komunitas Sintetis (TypeScript, Skala `11e15`, Ukuran `day020a`, 165 Tahap)

## 1. Identitas Sesi & Ringkasan Eksekutif

- **Nomor Hari/Sesi**: `day021p` (sesi 154, tanggal WITA `2026-12-10`)
- **Konsep & Nama**: `S46` — **Jiaozi** (`projects/typescript/day021p_jiaozi_ts`)
- **Standar Terkunci (`versi_standar`)**: `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56` (`UMM-01..12`, `SIM-01..17`, `SLB-01..07`, `TS-01..07`)
- **Bahasa & Runtime**: TypeScript `5.8.2` (`@types/node 22.13.10`, `ES2022`, `NodeNext`, `strict: true`, `0` dependensi runtime), Node.js `v24.21.0` (`arm64`, `8` `worker_threads`), skala `11e15` dengan target volume mengikuti `day020a` (`127.020` entri manifest, `23.040` rekaman trace sentinel, `4.833` baris logika produksi non-katalog di `src/` tanpa `tests/`), `15/15` kriteria `tercapai`, `0` pelanggaran `check_project_standard.py`, `0` peringatan `SIM-THEORY-DUP`.
- **Hash Determinisme & Kunci SPEC**:
  - `spec_lock_hash`: `4d0c1fe4beb3b53aeb36cba75060ecb9f60b7416a22f35a17728b59b570f51d4`
  - `det_csv_fnv1a`: `3f60d780ac0a93ed`
  - `run1_hash`: `3f60d780ac0a93ed` (`run2_hash = 3f60d780ac0a93ed`, identik bit-demi-bit)
  - `det_svg_fnv1a`: `833db273c2a29a00`
  - `worker_parity_fnv1a` (`1/2/4/8` worker), `small_csv_fnv1a`, & `small_no_opt_fnv1a` (`node --no-opt`): `ed755094d8d69011`
- **Lingkup Sintetis (BATAS MODEL)**: Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan keluaran adalah asumsi model sintetis untuk menguji interaksi antara kecepatan beredar token, cakupan cadangan, biaya konversi berjenjang, dan histeresis kepercayaan penerima; bukan data keuangan, mata uang, aset kripto, atau panduan moneter dunia nyata.

## 2. Pembeda Domain S46 & Pemeriksaan Duplikasi

- **FAKTA (Duplikasi)**: Pencarian pada `docs/project-explanations/`, `projects/*/*/SPEC.md`, dan `docs/ROADMAP.md` untuk kata kunci `mata uang lokal`, `local currency`, `token komunitas`, `demurrage`, `redemption`, `jiaozi`, `MarketTokens`, `FarmTokens`, `SchoolTokens`, dan `RepairTokens` hanya menemukan penggunaan istilah terbatas pada konteks lain: *redemption gate* dana pasar uang di `day013c_nagare-c`, *demurrage* tambat kapal di `day015a_hanse_c`, serta indeks kekayaan mata uang lokal di `day001a`. Tidak ada sesi sebelumnya yang memodelkan federasi S46 (`MarketTokens`, `FarmTokens`, `SchoolTokens`, `RepairTokens`) beserta tiga kendala saling bergantung: kecepatan beredar vs erosi kepercayaan akibat demurrage, biaya konversi berjenjang peredam penebusan massal vs diskon pemegang kecil, dan histeresis penerimaan pedagang terhadap guncangan kepercayaan.
- **Pembeda vs Tiga Pembanding Wajib**:
  - Terhadap `projects/typescript/day016f_alpage_ts` (bahasa sama, TypeScript): **`92,8%`** baris logika domain-spesifik (`321/4.444` baris normalisasi identik).
  - Terhadap `projects/go/day020a_bottega_go` (sim terbesar): **`97,8%`** baris logika domain-spesifik (`97/4.444`).
  - Terhadap `projects/cpp/day021b_allmend_cpp` (sim klon arketipe): **`97,8%`** baris logika domain-spesifik (`97/4.444`), skema CSV 40 kolom moneter sendiri (bukan 36 kolom), dan ketiga hipotesis berpola trade-off moneter bukan pola tunggu-vs-slot-menganggur.

## 3. Arsitektur Modul TypeScript & Graf Token Eksplisit

Kode produksi dipisahkan ke dalam `18` modul `src/*.ts` (`src/main.ts` sebagai titik masuk) ditambah tepat `1` berkas tes [selftest.test.ts](../../projects/typescript/day021p_jiaozi_ts/tests/selftest.test.ts):

- `rng` ([rng.ts](../../projects/typescript/day021p_jiaozi_ts/src/rng.ts)): `SplitMix64`, `Xoshiro256pp` berbasis pasangan `Uint32` (`Math.imul`, `>>> 0`), distribusi `normal`, `lognormal`, `poisson`, `gamma`, `beta`, `weibull`, `categorical`, `heavyTailJump`, `Fnv1a64` identik C, `fmtInt`, `fmtFixed`, `fmtSci`, dan `pairHashNoise32`.
- `registry` ([registry.ts](../../projects/typescript/day021p_jiaozi_ts/src/registry.ts)): `buildJiaoziRegistry` dan `verifyJiaoziRegistry` membangun `330` peran (`22 × 15`), `30` ekosistem (`MarketTokens`, `FarmTokens`, `SchoolTokens`, `RepairTokens` + 26 komponen S46), `1.020` entitas (`ENT_0000`–`ENT_1019`) dalam `10` klaster deterministik (`CLU_0`–`CLU_9`), serta `routeMatrix` berarah eksplisit (`payment_route`, `clearing_link`, `reserve_link`, `trust_link`, `redemption_link`, `no_process_route`).
- `issuance`, `payments`, `conversion`, `trust` ([issuance.ts](../../projects/typescript/day021p_jiaozi_ts/src/issuance.ts), [payments.ts](../../projects/typescript/day021p_jiaozi_ts/src/payments.ts), [conversion.ts](../../projects/typescript/day021p_jiaozi_ts/src/conversion.ts), [trust.ts](../../projects/typescript/day021p_jiaozi_ts/src/trust.ts)): empat mekanisme inti `issueTokensAgainstReserve`, `settlePaymentsAndVelocity`, `convertAndRedeem`, dan `updateTrustAndAcceptance`.
- `pairs`, `ecosystems`, `model`, `worker`, `runner` ([pairs.ts](../../projects/typescript/day021p_jiaozi_ts/src/pairs.ts), [ecosystems.ts](../../projects/typescript/day021p_jiaozi_ts/src/ecosystems.ts), [model.ts](../../projects/typescript/day021p_jiaozi_ts/src/model.ts), [worker.ts](../../projects/typescript/day021p_jiaozi_ts/src/worker.ts), [runner.ts](../../projects/typescript/day021p_jiaozi_ts/src/runner.ts)): `evaluateAllPairs` berbitmap terkemas `Uint32Array(32513)` (`loop_allocs = 0`), benchmark kontrol `30` ekosistem, simulasi `630` tick, paralelisme `node:worker_threads` transfer `ArrayBuffer`, dan evaluasi interaksi `POL_2 × POL_5`.
- `scenarios`, `audit`, `stats`, `svg`, `stages`, `output`, `main`: grid `97.200` skenario, audit skema/neraca/baris `src/`/fixture/trace, inferensi CRN & 15 kriteria berbasis nilai terukur, 6 jenis SVG (`6.555` berkas), `165` tahap `S001`–`S165`, penulis CSV/sampel/manifest streaming, dan CLI verifikasi penuh.

## 4. Mekanisme Inti, Tiga Neraca Independen & Grid 97.200 Skenario

- **ASUMSI**: Setiap skenario berjalan `630` tick (`3` musim perdagangan sintetis × `210` tick) pada grid faktorial `10` gangguan (`D0`–`D9`) × `9` rezim belanja (`SPD_0`–`SPD_8`) × `5` rezim kepercayaan (`TRU_0`–`TRU_4`) × `4` kapasitas (`CAP_0`–`CAP_3`) × `6` aturan penerbitan (`RULE_0`–`RULE_5`) × `9` kebijakan (`POL_0`–`POL_8`) = `97.200` skenario. Transfer kliring antar-jaringan dicatat sebagai aliran internal tanpa penghitungan ganda sebagai penerbitan atau penebusan.
- **FAKTA (Neraca Nol Residu)**: Ketiga neraca integer independen lulus dengan `ledger_failures = 0` di seluruh `97.200` skenario dan seluruh `30` benchmark ekosistem:
  1. `initial_token_supply_unit + issued_token_unit = redeemed_token_unit + expired_token_unit + final_token_supply_unit`
  2. `initial_reserve_unit + reserve_inflow_unit = reserve_outflow_unit + conversion_fee_retained_unit + final_reserve_unit`
  3. `payment_attempt_unit = accepted_payment_unit + refused_payment_unit + pending_final_unit`

## 5. Audit All-Pairs, Determinisme & Portabilitas TypeScript

- **FAKTA**: `evaluateAllPairs` mengevaluasi tepat `1.039.380` pasangan berarah per skenario (`total_directed_pairs_all_scenarios = 101.027.736.000` dihitung memakai `BigInt` di luar hot-loop), dengan `missing_pairs = 0`, `self_pairs = 0`, `pair_failures = 0`, `loop_allocs = 0`, kontrol negatif lubang (`hole 42->777`, `missing_pairs = 1`) lulus, dan uji sensitivitas atribut pasangan lulus.
- **FAKTA**: `npx tsc --noEmit` bersih dengan `"strict": true`; `grep -rnE "Math\.random" src` kosong; `git ls-files projects/typescript/day021p_jiaozi_ts/dist` kosong; `make selftest` (`1` pemanggilan `test(` `node:test`) lulus dalam `254` ms; salinan mandiri di `/tmp` lulus `npm ci && make && make selftest && make small` dengan hash identik `ed755094d8d69011`; dan eksekusi `node --no-opt` menghasilkan hash `small_no_opt_fnv1a = ed755094d8d69011` yang identik bit-demi-bit dengan mode default dan paritas `1/2/4/8` worker.

## 6. Hasil CRN 9 Kebijakan, Hipotesis Trade-Off, Interaksi & Plasebo

- **HASIL (`outputs/day021p/results.json`)**: Seluruh `8/8` tuas intervensi (`POL_1`–`POL_8`) aktif mengubah metrik terhadap `POL_0`, tanpa satu pun nilai ringkasan kebijakan yang identik dengan sesi sim lain.
  - **`H1_POL1_DemurrageVelocityTrust`** (`tercapai`, pada `D1_TrustShock`, `N = 240` pasang CRN): `POL_1` menaikkan `token_velocity_ratio` sebesar `+36,69%` (`SE = 0,001819`, `t = +57,52`, `d = +3,71`) sekaligus menurunkan `trust_index_ratio` sebesar `-12,60%` (`SE = 0,006125`, `t = -7,51`, `d = -0,48`), non-hampa (`vacuous = false`).
  - **`H2_POL3_TieredRunSmallHolder`** (`tercapai`, pada `D3_HarvestCashCrunch`, `N = 240` pasang CRN): `POL_3` menurunkan `redemption_run_peak_unit` sebesar `-26,35%` (`SE = 59,892`, `t = -9,64`, `d = -0,62`) sekaligus menaikkan `small_holder_discount_ratio` sebesar `+22,64%` (`SE = 0,000630`, `t = +13,15`, `d = +0,85`), non-hampa (`vacuous = false`).
  - **`H3_POL4_ClearingAcceptanceLag`** (`tercapai`, seluruh gangguan, `N = 240` pasang CRN): `POL_4` menaikkan `cross_network_acceptance_ratio` sebesar `+24,36%` (`SE = 0,000673`, `t = +219,14`, `d = +14,15`) sekaligus menaikkan `settlement_lag_tick` sebesar `+76,11%` (`SE = 0,043225`, `t = +28,22`, `d = +1,82`), non-hampa (`vacuous = false`).
  - **Interaksi `POL_2 × POL_5`** (`40` sel sentinel CRN atas `issued_token_unit`): rata-rata kontrol `128.737,38`, efek `POL_2 = -24.869,48`, efek `POL_5 = -77.536,25`, efek gabungan `-55.744,63`, suku interaksi `+46.661,10` (**`sub_additive_substitution`**) karena plafon cadangan penuh dan batas penerbitan terkait kepercayaan saling menyubstitusi pada batas penerbitan yang sama.
  - **Kontrol Negatif Plasebo**: jalur label-nol identik bit-demi-bit dengan `POL_0` (`zeroLabelMaxAbsDiff = 0`), dan pemisahan acak label kontrol tidak signifikan (`mean_diff = +0,004346`, `t = +0,231`, `significant = false`).
  - **Audit Anti-Hampa**: `constant_columns = 0`, `vacuous_flags = []`, dan probe 3-pemicu detektor hampa (`se_below_floor`, `|t| > 1e3`, `|d| > 50`) lulus (`3/3`).

## 7. Ringkasan 15 Kriteria & Metrik Skala `day020a`

- **HASIL**: `15/15` kriteria berstatus `tercapai` (`C01`–`C15`), `0` `sebagian`, `0` `belum tercapai`, `0` `hampa`, seluruhnya dihitung dari pengukuran nyata pada `make verify` tanpa literal boolean.

| Kriteria | Status | Nilai Terukur | Ambang SPEC |
|---|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=1020 role=330 eco=30 tick=630 stg=165 sc=97200` | `ent=1020 role=330 eco=30 tick=630 stg=165 sc=97200` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3` | `unused=0 min_role>=3` |
| `C03_AllPairsBitmap` | `tercapai` | `pair_fail=0 self=0 hole=true sens=true allocs=0` | `pair_fail=0 self=0 hole=true sens=true allocs=0` |
| `C04_ReferenceTrace` | `tercapai` | `trace_valid=true records=23040` | `trace_valid=true records>=11880 (target 23040)` |
| `C05_IndependentLedgers` | `tercapai` | `ledger_fail=0` | `ledger_fail=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=5/5 ledger_fail=0` | `fixtures=5/5 ledger_fail=0` |
| `C08_EcosystemDistinctness` | `tercapai` | `distinct=30/30` | `distinct=30/30` |
| `C09_DeterminismParity` | `tercapai` | `run_eq=true parity_1_2_4_8=true` | `run1==run2 and parity_1_2_4_8=true` |
| `C10_OutputScaleTargets` | `tercapai` | `rows=97200 svg=6555 types=6 maxB=3526 uniq=6555 man=127020` | `rows=97200 svg>=6555 types>=6 maxB<=15360 man>=127020` |
| `C11_NoConstantMetrics` | `tercapai` | `constant_columns=0` | `constant_columns=0` |
| `C12_AntiVacuousAudit` | `tercapai` | `vacuous_flags=0 probe_ok=true` | `vacuous_flags=0 probe_ok=true` |
| `C13_CRNHypothesesAndPlacebo` | `tercapai` | `live=8/8 hyp=3/3 inter=sub_additive_substitution placebo_bit=true placebo_sig=false` | `live=8/8 hyp=3/3 placebo_bit=true placebo_sig=false` |
| `C14_ArchiveAndSpecLock` | `tercapai` | `merge_verify=true bundle_verify=true spec_len=64` | `merge_verify=true bundle_verify=true spec_len=64` |
| `C15_PortabilityAndLogicLines` | `tercapai` | `no_opt=true tsc=true dist_clean=true files=27 non_cat=4833 theory=36` | `no_opt=true tsc=true dist_clean=true files<=60 non_cat>=3071 theory>=35` |

- **Hitungan Baris TypeScript (`src/` saja, tanpa `tests/`)**: `logic_lines_total = 4.862`, `logic_lines_catalog = 29`, `logic_lines_non_catalog = 4.833` (`>= 3.071`), `total_lines = 5.641`.
- **Arsip & Visualisasi**: `scenarios_all.csv.gz` (`8,3 MB`, `97.200` baris, `40` kolom domain), `svgs_all.tar.gz` (`735 KB`, `6.555` SVG, `6` tipe struktur: `chord_arc`, `trust_hysteresis`, `redemption_heatmap`, `clearing_ribbon`, `discount_bars`, `recovery_fan`, ukuran `663`–`3.526` byte, median `979` byte, `6.555` hash unik), `traces/trace_sentinel_021p.csv.gz` (`321 KB`, `23.040` rekaman), `manifest_entries = 127.020` (`>= 127.020`). Contoh SVG terlacak: [fig_0000_t0.svg](../../outputs/day021p/svgs/fig_0000_t0.svg), [fig_0001_t1.svg](../../outputs/day021p/svgs/fig_0001_t1.svg), [fig_0002_t2.svg](../../outputs/day021p/svgs/fig_0002_t2.svg), [fig_0003_t3.svg](../../outputs/day021p/svgs/fig_0003_t3.svg), [fig_0004_t4.svg](../../outputs/day021p/svgs/fig_0004_t4.svg), dan [fig_0005_t5.svg](../../outputs/day021p/svgs/fig_0005_t5.svg).

## 8. Benchmark 30 Ekosistem & Kinerja Runtime

- **FAKTA**: Seluruh `30` ekosistem lulus uji tolok ukur kontrol dengan sidik jari metrik yang berbeda secara substantif (`distinct = 30/30`, seluruh neraca residu `0`), dipimpin empat ekosistem inti terkunci `MarketTokens`, `FarmTokens`, `SchoolTokens`, dan `RepairTokens`.
- **FAKTA (Benchmark & Full Run)**: Uji 5× skenario tunggal mencatat median `7,68 ms` (`MAD = 0,32 ms`, ekstrapolasi `93,3 dtk` pada 8 worker). Full run 1 tuntas dalam `77,98` dtk sim (`78,88` dtk total, puncak RSS `220,6 MB`); full run 2 tuntas dalam `80,49` dtk sim (`81,36` dtk total, puncak RSS `255,3 MB`) pada `Node v24.21.0` (`arm64`, `8` worker) — kurang dari sepersepuluh batas `15` menit.

## 9. Landasan Teori & Mekanisme Kode (36 Butir Unik)

1. **Aritmetika Perkalian Limb 32-Bit Bebas BigInt**: `mul64` di `src/rng.ts` memecah operand 64-bit ke empat blok 16-bit dengan `Math.imul` agar seeder moneter berjalan cepat pada mesin V8.
2. **Penebaran Benih Mata Uang Lokal SplitMix64**: `SplitMix64.nextInto` mengacak koordinat sel CRN Jiaozi menjadi empat kata keadaan non-nol untuk mencegah korelasi antar-rezim belanja.
3. **Aliran Acak Token Xoshiro256++ Privat Pekerja**: `Xoshiro256pp.nextU64Into` memajukan rotasi 23-bit dan 45-bit secara lokal pada setiap thread simulasi tanpa kontensi kunci.
4. **Konversi IEEE-754 Presisi 53-Bit Seragam**: `Xoshiro256pp.nextFloat` menggabungkan 21 bit bawah dan 32 bit atas ke interval `[0, 1)` guna menggerakkan undian pembayaran dan tebusan.
5. **Pencacah Hash FNV-1a 64-Bit Paritas C**: `Fnv1a64.updateBytes` mengalikan basis offset dengan bilangan prima FNV lewat carry limb 16-bit sehingga cocok eksak dengan implementasi BigInt referensi.
6. **Pemformat CSV Moneter Kebal Lokal & NaN**: `fmtInt` dan `fmtFixed` menolak nilai tak berhingga (`NaN`/`Infinity`) sebelum mencetak metrik token ke aliran keluaran.
7. **Distribusi Nilai Tiket Transaksi Lognormal**: `Xoshiro256pp.lognormal` memodelkan sebaran ukuran belanja pasar dan koperasi yang miring ke kanan.
8. **Laju Kedatangan Pembayaran Harian Poisson**: `Xoshiro256pp.poisson` membangkitkan frekuensi transaksi per tick sesuai kelas kapasitas jaringan `CAP_0`–`CAP_3`.
9. **Tundaan Penyelesaian Kliring Berdistribusi Gamma**: `Xoshiro256pp.gamma` memodelkan lama pemrosesan kliring antar-jaringan yang mengembang saat antrean menumpuk.
10. **Peluang Penerimaan Pedagang Beta**: `Xoshiro256pp.beta` membangkitkan heterogenitas kesediaan menerima token pada kios pasar, kantin, dan bengkel.
11. **Kecenderungan Simpan Token Berdistribusi Weibull**: `Xoshiro256pp.weibull` mengukur fraksi penimbunan (`token_hoard_ratio`) serta peluruhan saldo yang tidak dibelanjakan.
12. **Pangsa Pemegang Kecil Kategorikal**: `Xoshiro256pp.categorical` memilih proporsi permintaan penebusan dari dompet rumah tangga kecil terhadap penebusan borongan.
13. **Lompatan Guncangan Kepercayaan Berekor Berat**: `Xoshiro256pp.heavyTailJump` menyuntikkan penurunan kepercayaan ekstrem berpola Pareto pada rezim `TRU_3` dan krisis `D1`/`D9`.
14. **Konstruksi 330 Jabatan Tata Kelola Token**: `buildJiaoziRegistry` menyusun 22 rumpun tugas moneter lokal kali 15 jenjang kewenangan beserta aksi operasional unik di `src/registry.ts`.
15. **Topologi Berarah Tujuh Sektor Sirkulasi**: `classifyProcessRoute` memetakan hubungan eksplisit antara pencetak, brankas cadangan, kliring, meja konversi, dewan kepercayaan, pedagang, dan dompet.
16. **Verifikasi Keterisian Jabatan & Klaster Moneter**: `verifyJiaoziRegistry` memastikan seluruh 330 peran diduduki minimal tiga entitas dan tiap 30 ekosistem berisi tepat 34 entitas.
17. **Pengelompokan Sel CRN Sembilan Kebijakan**: `decodeScenario` mengikat `crnCellId = floor(scenarioId / 9)` agar `POL_0`–`POL_8` mengalami guncangan belanja dan krisis identik.
18. **Enam Fungsi Penerbitan Berbeda Bentuk**: `computeRuleTargetIssuance` membedakan logika pencetakan penuh, cadangan fraksional, kompensasi demurrage, kredit kerja siklik, throttle cadangan kuadratik, dan gerbang kepercayaan pangkat 1,8.
19. **Plafon Cadangan Penuh & Cadangan Menganggur (`POL_2`)**: `issueTokensAgainstReserve` membatasi penerbitan baru di bawah ambang cakupan 118% sambil menambah setoran cadangan penyangga.
20. **Batas Penerbitan Terkait Indeks Kepercayaan (`POL_5`)**: `issueTokensAgainstReserve` mengerem pencetakan token saat kepercayaan jatuh di bawah 0,90 sehingga menahan kejatuhan rasio cadangan.
21. **Suntikan Upah Token & Beban Konversi (`POL_6`)**: `issueTokensAgainstReserve` bersama `convertAndRedeem` menaikkan perputaran belanja upah sekaligus meningkatkan aliran penebusan kembali ke mata uang nasional.
22. **Akselerasi Belanja & Peluruhan Demurrage (`POL_1`)**: `settlePaymentsAndVelocity` menurunkan rasio timbunan dan meningkatkan perputaran token sembari mencatat penarikan token kedaluwarsa secara independen.
23. **Pemisahan Transfer Kliring Internal**: `settlePaymentsAndVelocity` mencatat `internalClearingTransfer` terpisah dari `issued_token_unit` dan `redeemed_token_unit` agar pergerakan antar-jaringan tidak dihitung ganda.
24. **Tundaan Kliring Berbasis Beban Tanpa Offset Hampa (`POL_4`)**: `settlePaymentsAndVelocity` mengaitkan tambahan jeda penyelesaian pada rasio antrean dan beban kliring dikali peubah acak Gamma.
25. **Tarif Konversi Berjenjang & Diskon Pemegang Kecil (`POL_3`)**: `convertAndRedeem` menerapkan denda penebusan borongan peredam antrean massal sambil menaikkan beban diskon minimum bagi pemegang kecil.
26. **Partisi Eksak Arus Keluar Cadangan dan Retensi Biaya**: `convertAndRedeem` membagi nilai penebusan ke `reserveOutflow` dan `conversionFeeRetained` sehingga neraca cadangan selalu berselisih nol.
27. **Histeresis Asimetris Penerimaan Pedagang**: `updateTrustAndAcceptance` menggerakkan keluarnya pedagang lebih cepat (laju 0,22 di bawah 0,68) dibanding pemulihan penerimaan (laju 0,075 di atas 0,76).
28. **Pelacakan Durasi Pemulihan Pascaguncangan**: `runSingleScenario` mengukur panjang episode penurunan indeks kepercayaan terhadap jangkar awal untuk menghitung `median_recovery_tick`.
29. **Audit Kontrol 30 Ekosistem Independen**: `evaluateEcosystemBenchmarks` menjalankan simulasi kontrol 90-tick per ekosistem untuk memverifikasi keunikan profil 30 komponen S46 dan nol residu neraca.
30. **Bitmap Pasangan Terkemas 130 KiB Nol-Alokasi**: `evaluateAllPairs` memvalidasi `1.039.380` interaksi berarah dalam `Uint32Array(32513)` tanpa alokasi heap dan memeriksa popcount SWAR.
31. **Pengujian Lubang Negatif & Sensitivitas Atribut Pasangan**: `verifyAllPairsControls` menyisipkan lubang tunggal `(42 -> 777)` untuk memastikan `missing_pairs = 1` dan menguji respons perubahan likuiditas entitas.
32. **Transfer Zero-Copy Antar-Utas `worker_threads`**: `src/worker.ts` dan `runParallelScenarios` memindahkan `ArrayBuffer` hasil potongan statis lalu merangkai baris dalam urutan menaik nomor skenario.
33. **Invers Normal Akurasi Penuh Metode Acklam**: `normalInvCdf` di `src/stats.ts` menghitung nilai kritis Bonferroni dua-sisi tanpa pembulatan manual untuk inferensi CRN berpasangan.
34. **Uji Interaksi Sub-Aditif `POL_2 × POL_5`**: `evaluatePol2Pol5Interaction` mengeksekusi kuartet `(POL_0, POL_2, POL_5, POL_2+POL_5)` pada 40 sel sentinel berbenih identik.
35. **Audit Mandiri Detektor Anti-Hampa Tiga Pemicu**: `probeVacuousDetector` menguji pemicu lantai `SE < 1e-6`, `|t| > 1e3`, dan `|d| > 50` serta sampel normal agar C12 diverifikasi nyata.
36. **Enam Ragam Diagram Moneter SVG Berhash Unik**: `generateAllSvgs` menghasilkan `6.555` berkas terbagi atas diagram busur sirkulasi, pita histeresis kepercayaan, matriks panas penebusan, pita kliring Bezier, batang diskon berjenjang, dan kipas kuantil pemulihan.

## 10. Deviasi & Catatan Kepatuhan

1. **Pergantian Konsep Awal (`S41` → `S46`)**: Rencana awal `S41` ditolak `scripts/preflight.py` karena *false positive* pencocokan substring `s41` pada nama direktori hash build Rust (`projects/rust/day017a_polder_rs/target/...`); sesuai prompt pembaruan pengguna, sesi dijalankan penuh dengan konsep **`S46` (`Jiaozi`)** tanpa mengubah standar maupun skrip praflight.
2. **Skrip `scripts/compare_sim_code.py`**: Skrip bawaan hanya memindai `src/*.c` dan `src/*.cpp` sehingga mencetak `0.0%` untuk TypeScript (`day021p_jiaozi_ts`); pengukuran keragaman dilakukan dengan normalisasi baris logika yang setara atas `*.ts`/`*.go`/`*.cpp` (`92,8%` terhadap `day016f_alpage_ts`, `97,8%` terhadap `day020a_bottega_go`, `97,8%` terhadap `day021b_allmend_cpp`).
3. **Verifikasi Keunikan F-04 (Anti-Klon Arketipe)**: Skema CSV `day021p` memakai `40` kolom domain moneter S46 (bukan `36` kolom), seluruh `3` hipotesis menguji trade-off moneter (*demurrage* vs kepercayaan, tarif berjenjang vs diskon pemegang kecil, kliring lintas jaringan vs tundaan penyelesaian), `0` peringatan `SIM-THEORY-DUP` lintas seluruh dokumen penjelasan sim, dan tidak ada angka ringkasan kebijakan yang identik dengan sesi sim lain.
4. **Portabilitas `node --no-opt`**: Node `v24.21.0` mendukung penuh bendera `--no-opt`, sehingga pemeriksaan paritas `small` default vs `--no-opt` dijalankan secara nyata di dalam `make verify` (`ed755094d8d69011 === ed755094d8d69011`) dan tidak perlu mundur ke `--jitless` maupun menurunkan status `C15` ke `selftest_only`.
5. **Batas Commit & Berkas**: `RULES.md` menyebut 30–50 commit sedangkan kartu sesi `day021p` membatasi `<= 15` commit dan `<= 60` berkas terlacak di folder proyek (`27` berkas terlacak); standar sesi `day021p` dipatuhi penuh.

## 11. Penutupan & Verifikasi Akhir

Seluruh pengujian dan gerbang mutu (`npm ci`, `npx tsc --noEmit`, `make`, `make selftest`, `make small`, 5× benchmark skenario tunggal, 2× `make run WORKERS=8`, `make workers`, `make verify`, uji salinan mandiri `/tmp`, paritas `node --no-opt`, `merge_scenarios.py verify 021p`, `bundle_svgs.py verify 021p`, `check_project_standard.py`, `check_docs.py`, `build_book_data.py --check`, dan `pytest -q`) lulus penuh dengan `0` pelanggaran dan `0` peringatan `SIM-THEORY-DUP` tanpa menyentuh `docs/ROADMAP.md` maupun berkas kerja pengguna lainnya.
