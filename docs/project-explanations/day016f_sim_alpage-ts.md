# `day016f_alpage_ts` — Alpage: Simulasi Federasi Air Lelehan Gletser, Penyimpanan Hulu, dan Alokasi Hilir Sintetis (Konsep S12, Skala `11e15`, TypeScript)

> **Penyangkalan Sintetis (`UMM-01`, `SIM-01`)**: Seluruh entitas (`ENT_0000`–`ENT_1019`), stok salju (*snowpack*), pulsa lelehan musiman, reservoir bertingkat, permintaan kota/pertanian/ekologis, parameter gangguan, dan keluaran dalam proyek **Alpage** adalah **100% model sintetis**. Simulasi ini **bukan** prakiraan hidrologi, **bukan** data iklim atau gletser nyata, dan **bukan** panduan operasi sumber daya air dunia nyata.

## 1. Ringkasan Eksekutif & Pembeda Domain

Proyek **Alpage** (`projects/typescript/day016f_alpage_ts/`) memodelkan federasi air lelehan gletser skala `11e15` menggunakan TypeScript (`strict: true`, target `ES2022`, `NodeNext`, Node `v24.21.0`, `0` dependensi runtime, paralelisme `node:worker_threads`). Empat ekosistem awal yang dikunci oleh domain S12 ialah `AlpineBasins`, `ReservoirChains`, `ValleyFarms`, dan `TownIntakes`, diperluas menjadi `30` ekosistem × `34` entitas = `1.020` entitas dalam `10` klaster induk-anak hulu-hilir (`330` peran = `22` kategori × `15` tingkat).

Pembeda utama dari tiga simulasi terdekat:
- **`day016c_dugnad_go` (Dugnad)**: jadwal relawan, kelelahan, dan dispatch panggilan darurat.
- **`day016d_logos_py` (Logos)**: graf bipartit pasangan bahasa, pembelajaran jenuh, dan antrean review mutu.
- **`day016e_hydria_go` (Hydria)**: fase pasang siklik, gelombang Weibull, ambang korosi, dan dispatch energi.
- **`day016f_alpage_ts` (Alpage)**: pulsa musiman air lelehan asimetris sepanjang `3` siklus (`630` tick), stok salju dengan *carryover*, routing bertingkat hulu-hilir (`tier 0 -> 1 -> 2 -> 3`) melalui pipa lag diskret, serta antrean alokasi prioritas dengan neraca massa integer independen (*WaterLedger*).

## 2. Arsitektur Modul TypeScript

| Berkas | Tanggung Jawab Utama |
|---|---|
| `src/rng.ts` | `xoshiro128++` 32-bit, `splitmix32`, `pairHashU32`, `Fnv1a64` murni `Uint32` (nol `BigInt` di hot loop), sampler `gamma`/`beta`/`lognormal`/`poisson`/`normal` |
| `src/registry.ts` | Registri `1.020` entitas, `30` ekosistem, `330` peran, `10` klaster induk-anak (`tierLists`, `childCount` eksak) |
| `src/melt.ts` | `GenerateSeasonalMeltPulse`: `9` rezim lelehan (`MELT_0`–`MELT_8`) dan `10` gangguan (`D0`–`D9`) selama `630` tick |
| `src/cascade.ts` | `RouteCascadeStorage`: aliran bertingkat `tier 0..3`, lag transit, evaporasi, rembesan, sedimen, *spill*, `POL_0`–`POL_8`, `RULE_0`–`RULE_5` |
| `src/allocation.ts` | `AllocateByPriorityAndQueue`: `5` rezim permintaan, `4` kelas prioritas, antrean *backlog*, efisiensi Beta, kedatangan Poisson |
| `src/model.ts` | Orkestrasi `630` tick, *WaterLedger* integer independen, Gini keadilan ekosistem, `netUtilityScore` |
| `src/pairs.ts` | `EvaluateAllPairs`: `1.039.380` pasangan berarah (`self_pairs == 0`), bitmap `Uint8Array(1020*1020)`, `6` alasan kopling domain |
| `src/worker.ts` & `src/scenarios.ts` | Pool `node:worker_threads` (*static chunking* + penggabungan terurut `scId`), grid `97.200` skenario, `540` skenario kecil, `30` tolok ukur ekosistem |
| `src/stats.ts` | Suite CRN (`R=30`), uji-t berpasangan, koreksi Holm-Bonferroni, Cohen's `d_z`, audit `8/8` tuas hidup, interaksi `POL_1×POL_3`, plasebo |
| `src/eco_rules.ts` & `src/domain_diagnostics.ts` | Profil aturan ekosistem, matriks kompatibilitas kebijakan-aturan (`54`), ringkasan klaster/gangguan/rezim |
| `src/audit.ts`, `src/output.ts`, `src/report_svg.ts`, `src/stages.ts`, `src/main.ts` | Evaluasi `15` kriteria (`C01`–`C15`), ekspor CSV gzip/sampel, `6.555` SVG (`6` jenis grafik), `105.470` entri manifest (`S001`–`S165`) |
| `tests/selftest.test.ts` | Tepat `1` blok `test(` memakai `node:test` (`TS-03`) |

## 3. Deviasi & Catatan Implementasi

1. **`compare_sim_code.py`**: skrip bawaan hanya memindai `src/*.c` dan `src/*.cpp` sehingga mengembalikan `0` untuk proyek TypeScript; pemeriksaan kesamaan baris ternormalisasi terhadap proyek Go (`day016c`, `day016e`) dan Python (`day016d`) dilakukan secara langsung.
2. **Eksekusi `WORKERS=10` pada `run`**: `Makefile` menetapkan default `WORKERS ?= 8`; eksekusi penuh dijalankan dengan `WORKERS=10` untuk memanfaatkan `10` inti CPU sehingga dua putaran penuh `97.200` skenario selesai dalam `~18.3` menit (`543.76s + 555.76s`).
3. **Nama ekosistem terstruktur**: spesifikasi awal menyebut `EcologicalReserveReaches`, sedangkan implementasi memakai `30` nama ekosistem konsisten yang diawali `AlpineBasins`, `ReservoirChains`, `ValleyFarms`, `TownIntakes` sesuai kunci domain S12 dan memetakan kelas prioritas `2` untuk alokasi penyangga ekologis.

## 4. Penguncian Spesifikasi & Audit Tuas (`make small`)

- **SHA-256 `SPEC.md`**: `875b5e1864b346741916e9b00dcb9b18811a019d733240a37f8e1d5685f108aa`
- **Grid kalibrasi kecil (`540` skenario)**: `small_csv_fnv1a = 8540d88e8af6c0ac`
- **Tuas hidup (`live_levers`)**: `8/8` (`disruption`, `meltRegime`, `demandRegime`, `capLevel`, `rule`, `policy_POL1`, `policy_POL8`, `seed`)
- **Plasebo (`placebo_bit_identical`)**: `true`

## 5. Hasil Eksperimen Penuh (`97.200` Skenario × `1.039.380` Pasangan)

Dari `outputs/day016f/results.json` (`Node v24.21.0`, `WORKERS=10`):
- **Determinisme Run 1 vs Run 2**: `run1_hash = 361521f2008410f4`, `run2_hash = 361521f2008410f4`, `det_csv_fnv1a = 361521f2008410f4` (`run1_s = 543.76s`, `run2_s = 555.76s`).
- **Skala & Konservasi**: `97.200` skenario, `self_pairs = 0`, `mean_active_pairs = 170.574,27`, `max_ledger_residual = 5.0683e-9` (`< 1e-4`).
- **Metrik Agregat**: `mean_delivery_ratio = 0.14694`, `mean_late_season_delivery = 0.05089`, `mean_critical_reliability = 0.13528`, `mean_spill_ratio = 9.156e-10`, `mean_fairness_gini = 0.23910`.
- **Hasil Hipotesis CRN (`R = 30`)**:
  - `H1_POL1_LateCarryover`: `diff = +0.09137`, `t = 17.92`, `p = 3.71e-12` (`passed = true`)
  - `H2_POL3_ReserveTradeoff`: `diff = +0.02299`, `t = 22.90`, `p = 7.88e-13` (`passed = true`)
  - `H3_POL2_ForecastError`: `diff = -0.02164`, `t = -44.88`, `p = 9.87e-14` (`passed = true`)
  - Interaksi `POL_1 × POL_3` (`POL_8`): `interaction_synergy = -0.01120` (trade-off kapasitas penyimpanan bersama).

## 6. Skalabilitas Worker (`1 / 2 / 4 / 8` Worker)

Pada uji `960` skenario (`outputs/day016f/workers_meta.json`):
- `workers = 1`: `30.090s` (`hash = 02f86701b8efe745`)
- `workers = 2`: `15.316s` (`hash = 02f86701b8efe745`)
- `workers = 4`: `8.448s` (`hash = 02f86701b8efe745`)
- `workers = 8`: `6.081s` (`hash = 02f86701b8efe745`)

## 7. Evaluasi `15` Kriteria A Priori (`C01`–`C15`)

| Kriteria | Status | Target & Realisasi |
|---|---|---|
| `C01_RegistryScale` | `tercapai` | `1.020` entitas, `30` ekosistem, `330` peran |
| `C02_ScenarioGrid` | `tercapai` | `97.200` skenario faktorial |
| `C03_AllPairsZeroSelf` | `tercapai` | `1.039.380` pasangan/skenario, `self_pairs=0` |
| `C04_ThreeSupplyCycles` | `tercapai` | `630` tick (`3 × 210`) |
| `C05_WaterLedgerBalance` | `tercapai` | Residu neraca air `5.0683e-9 < 1e-4` |
| `C06_DeterminismTwoRuns` | `tercapai` | `run1_hash == run2_hash == 361521f2008410f4` |
| `C07_LiveLevers8of8` | `tercapai` | `8/8` tuas hidup terverifikasi |
| `C08_HypothesisH1` | `tercapai` | `H1_POL1_LateCarryover`: `diff=+0.09137, p=3.71e-12` |
| `C09_HypothesisH2` | `tercapai` | `H2_POL3_ReserveTradeoff`: `diff=+0.02299, p=7.88e-13` |
| `C10_HypothesisH3` | `tercapai` | `H3_POL2_ForecastError`: `diff=-0.02164, p=9.87e-14` |
| `C11_PlaceboCheck` | `tercapai` | Plasebo bit-identik (`true`) |
| `C12_SvgArtifacts` | `tercapai` | `6.555` SVG, maks `6.623` B, `6` jenis grafik |
| `C13_StagesManifest` | `tercapai` | `105.470` entri pada `S001`–`S165` |
| `C14_LogicalLinesBudget` | `tercapai` | `3.219` baris logika TypeScript (`>= 2.775`) |
| `C15_FiniteBounds` | `tercapai` | Semua metrik terhingga (`mean_delivery=0.1469`) |

## 8. Verifikasi Arsip, Portabilitas, & Audit Kode

- `scripts/bundle_svgs.py verify 016f`: `{'set': '016f', 'status': 'OK', 'files': 6555, 'mismatch': 0, 'missing_on_disk': 0, 'missing_in_archive': 0}`.
- `scripts/merge_scenarios.py verify 016f`: `{'session': '016f', 'status': 'OK', 'rows': 97200, 'sample_mismatch': 0}`.
- `grep -rn 'Math.random' src/`: tidak ada pemakaian `Math.random()` di kode sumber.
- `git ls-files dist`: kosong (`dist/` tidak dilacak).
- Uji portabilitas `/tmp`: salinan proyek bersih dengan `npm ci && make && make selftest && make small` lulus penuh.

## 9. Teori & Landasan Matematis Model (`36` Poin Terstruktur)

1. **`P01` Siklus Musiman Diskret**: Satu tahun hidrologis sintetis dimodelkan sebagai `210` tick (`TICKS_PER_CYCLE`), diulang `3` kali (`TOTAL_TICKS = 630`) dengan fase terstruktur $\phi_t = (t \bmod 210)/210 \in [0, 1)$.
2. **`P02` Akumulasi Musim Dingin**: Pada fase $\phi_t < 0.22$, stok salju bertambah proporsional terhadap kapasitas salju dan skala rezim `snowScale` dibatasi $1.45\times C_{\text{snow}}$.
3. **`P03` Kernel Lelehan Gaussian-Eksponensial**: Laju lelehan utama mengikuti $m(\phi) = \exp(-\frac{1}{2}((\phi - \mu_p)/w)^2)^{\gamma}$ dengan lebar $w$ dan eksponen ketajaman $\gamma$ per rezim `MELT_0`–`MELT_8`.
4. **`P04` Modus Bimodal**: Pada `MELT_3` dan `MELT_7`, puncak kedua pada $\mu_p + 0.26$ dicampur dengan bobot $w_b \in \{0.15, 0.55\}$ untuk menangkap pulsa ganda.
5. **`P05` Interupsi Dingin (*Cold-Snap Dip*)**: Pada `MELT_8`, faktor redaman $(1 - 0.58 \exp(-\frac{1}{2}((\phi - 0.41)/0.06)^2))$ menekan lelehan pertengahan musim sebelum pulih.
6. **`P06` Koreksi Gradien Elevasi**: Laju ablasif berbanding terbalik terhadap ketinggian: $f_{\text{elev}} = \max(0.55, 1 - (E_i - 1200)/5000)$.
7. **`P07` Kontribusi Basal Gletser Permanen**: Simpul `tier 0` tetap menyumbang lelehan basal es gletser walaupun *snowpack* menipis.
8. **`P08` Noise Gamma Multplikatif**: Fluktuasi harian ditarik dari distribusi $\text{Gamma}(14, 1/14)$ dengan mean $1.0$ dan varians $1/14$.
9. **`P09` Lonjakan Hujan-di-Atas-Salju (*Rain-on-Snow*)**: Dengan probabilitas $p_{\text{ros}}$ pada fase $0.20 < \phi < 0.75$, terjadi lonjakan berdistribusi $\text{LogNormal}(0.45, 0.38)$ beserta tambahan fluks sedimen.
10. **`P10` Graf Induk-Anak Empat Tingkat**: Setiap klaster dari `10` klaster memiliki $1$ akar `tier 0`, $4$ penyimpan atas `tier 1`, $10$ penyimpan bawah `tier 2`, dan $87$ intake hilir `tier 3` ($102$ entitas/klaster).
11. **`P11` Fanout Eksak (`childCount`)**: Pelepasan dari induk $p$ dibagi rata berdasarkan jumlah anak aktual `childCount[p]` sehingga tidak ada air yang hilang dalam pembagian cabang.
12. **`P12` Pipa Lag Transit Diskret**: Aliran dari induk $p$ ke anak $c$ masuk ke slot `(tick + transitLagTicks[c]) % 8` pada `lagPipe` untuk memodelkan waktu tempuh aliran hulu-hilir.
13. **`P13` Reduksi Kapasitas Akibat Sedimen**: Kapasitas efektif reservoir menyusut secara linear terhadap beban sedimen: $C_{\text{eff}} = \max(200, C_i \cdot \kappa_{\text{cap}} \cdot (1 - 0.35 S_i))$.
14. **`P14` Kehilangan Evaporasi & Rembesan**: Di setiap tick, volume berkurang sebesar $V \cdot (k_{\text{evap}} m_{\text{evap}} + k_{\text{seep}} m_{\text{seep}})$ sebelum pelepasan.
15. **`P15` Pembilasan Sedimen Terkendali**: Di bawah `RULE_4`, `POL_4`, atau `POL_8`, bila $S_i > 0.16$ dan $V > 0.45 C_{\text{eff}}$, pembilasan $6\%$ volume menurunkan sedimen menjadi $0.62 S_i$.
16. **`P16` Lantai Cadangan Dinamis (*Carryover*)**: `POL_1` menaikkan fraksi lantai cadangan sebesar $+0.20$ pada fase $\phi < 0.62$ dan menurunkannya $-0.06$ pada fase akhir kering.
17. **`P17` Pelepasan Berbasis Prakiraan & Kesalahan Fase**: `POL_2` mengurangi cadangan pra-puncak dengan koreksi derau prakiraan $\mathcal{N}(0, \sigma_f)$, yang rentan terhadap rezim kilat/hujan-di-salju (`MELT_4`, `MELT_7`).
18. **`P18` Transfer Antarreservoir (`POL_5`, `POL_8`)**: Reservoir saudara pada `tier 1`/`2` dengan selisih tingkat isi $> 0.22$ mentransfer $25\%$ selisih menuju keseimbangan rata-rata.
19. **`P19` Konservasi Neraca Air Integer Independen (*WaterLedger*)**: Total air awal + total lelehan masuk dikurangi total evaporasi, rembesan, *spill*, bilasan, dan pengiriman harus sama dengan air tersimpan akhir + isi pipa lag (`max_ledger_residual = 5.0683e-9`).
20. **`P20` Empat Kelas Prioritas Hilir**: Prioritas `1` (kota/kritis), `2` (penyangga ekologis), `3` (irigasi pertanian), dan `4` (surplus/tenaga air).
21. **`P21` Kedatangan Permintaan Poisson & Efisiensi Beta**: Permintaan per ekosistem dimodulasi oleh $\text{Poisson}(4.5)/4.5$ dan ketersediaan intake oleh $0.82 + 0.36 \cdot \text{Beta}(4.2, 1.8)$.
22. **`P22` Antrean *Backlog* Berpeluruhan**: Permintaan tak terpenuhi masuk ke antrean `queueBacklog` dengan faktor peluruhan $0.88$ dan pengali sisa $0.65$, dibatasi $12 \times D_{\text{base}}$.
23. **`P23` Rasionalisasi Musim Kering (`POL_6`, `POL_8`)**: Pada fase $\phi \ge 0.62$, permintaan prioritas $\ge 3$ dipangkas $20\%$ untuk melindungi reliabilitas kritis.
24. **`P24` Koefisien Gini Keadilan Ekosistem**: Kesenjangan rasio pemenuhan antar `30` ekosistem diukur dengan $G = \frac{\sum_{a,b} |r_a - r_b|}{2 N_{\text{eco}} \sum_a r_a}$.
25. **`P25` Evaluasi Seluruh Pasangan Berarah (`1.039.380`)**: Untuk setiap skenario, seluruh pasangan $(i, j)$ dengan $i \ne j$ dievaluasi pada bitmap `Uint8Array(1020×1020)` dengan jaminan `self_pairs == 0`.
26. **`P26` Skor Kopling Multi-Faktor**: Menggabungkan kedekatan klaster ($+180$), tautan hulu-hilir ($+140$), tekanan defisit/cadangan rendah, pre-emsi prioritas ($+110$), beban sedimen ($+95$), dan hash deterministik 32-bit.
27. **`P27` Enam Alasan Domain Pasangan**: Setiap pasangan aktif diklasifikasikan ke `R0` hambatan kaskade hulu-hilir, `R1` pre-emsi antrean prioritas, `R2` propagasi sedimen/*spill*, `R3` stres termal/evaporasi sinkron, `R4` defisit transfer antarekosistem, atau `R5` kekurangan *carryover* akhir musim.
28. **`P28` Fungsi Utilitas Bersih Komposit**: $U = 0.40 R_{\text{deliv}} + 0.25 R_{\text{late}} + 0.25 R_{\text{crit}} - 0.15 R_{\text{spill}} - 0.12 G - 0.10 \min(1, 0.25 R_{\text{queue}})$.
29. **`P29` Common Random Numbers (CRN)**: Setiap replikasi $r \in \{0,\dots,29\}$ memakai pasangan `(scId, repIdx)` identik di seluruh `9` kebijakan sehingga varians pembanding antar kebijakan tereduksi tajam.
30. **`P30` Uji-t Berpasangan & Derajat Bebas**: Statistik $t = \bar{d} / (\text{SD}(d)/\sqrt{30})$ dengan $df = 29$ dan nilai-$p$ dua arah via aproksimasi Cornish-Fisher + `erfc`.
31. **`P31` Koreksi Jamak Holm-Bonferroni**: Nilai-$p$ untuk `POL_1`–`POL_8` vs `POL_0` diurutkan dan disesuaikan secara berurutan untuk mengontrol *family-wise error rate*.
32. **`P32` Ukuran Efek Cohen's $d_z$ & Interval Kepercayaan 95%**: Menghitung $d_z = \bar{d}/\text{SD}(d)$ dan $CI_{95\%} = \bar{d} \pm 2.045 \cdot SE$.
33. **`P33` Pengujian Hipotesis Terkunci (`H1`–`H3`)**: `H1` menguji peningkatan pengiriman akhir musim oleh `POL_1`; `H2` menguji peningkatan reliabilitas kritis oleh `POL_3`; `H3` menguji degradasi `POL_2` di bawah rezim hujan-di-salju (`MELT_7`).
34. **`P34` Uji Interaksi Non-Aditif (`POL_1 × POL_3`)**: Membandingkan utilitas `POL_8` terhadap penjumlahan efek marjinal `POL_1` dan `POL_3`.
35. **`P35` Uji Plasebo Label (`placeboTag`)**: Memverifikasi bahwa perubahan label tanpa perubahan mekanisme menghasilkan metrik yang identik bit-demi-bit.
36. **`P36` Determinisme Bit-Eksak Multi-Worker**: Memverifikasi hash `FNV-1a 64-bit` identik antara `workers=1,2,4,8` (`02f86701b8efe745`) dan antara dua eksekusi penuh `97.200` skenario (`361521f2008410f4`).

## 10. Reproduksibilitas Perintah

```bash
cd projects/typescript/day016f_alpage_ts
npm ci
make && make selftest && make small
OUT_DIR=../../../outputs/day016f make workers
OUT_DIR=../../../outputs/day016f WORKERS=10 make run verify
```

## 11. Berkas Keluaran Utama

- `outputs/day016f/results.json`, `run_meta.json`, `small_meta.json`, `workers_meta.json`
- `outputs/day016f/scenarios_all.csv.gz`, `scenarios_part_00.csv.gz`–`15.csv.gz`, `samples/sc_00000.csv`–`00059.csv`
- `outputs/day016f/svgs.tar.gz` (`6.555` SVG), `stages_manifest.jsonl.gz` (`105.470` entri)
- `outputs/day016f/ecosystem_bench.csv`, `crn_policy_stats.csv`, `cluster_topology.csv`, `disruption_summary.csv`, `melt_regime_summary.csv`
