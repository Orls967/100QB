# SPEC — Jiaozi (`day021p_jiaozi_ts`, Konsep `S46`, Skala `11e15`)

> **Cakupan Sintetis (BATAS MODEL)**: Seluruh entitas (`ENT_0000`–`ENT_1019`), peran (`R000`–`R329`), ekosistem (`30` komponen), parameter, distribusi, benchmark, kebijakan (`POL_0`–`POL_8`), dan keluaran dalam proyek **Jiaozi** (`S46`) bersifat **100% sintetis**. Model ini bukan data keuangan, mata uang, aset kripto, atau panduan kebijakan moneter dunia nyata, dan tidak merujuk lembaga, bank, atau layanan sungguhan.
>
> **Kunci Standar**: `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56` (`UMM-01..12`, `SIM-01..17`, `SLB-01..07`, `TS-01..07`). Dokumen ini dikunci sebelum full run pertama; perubahan setelah terkunci dilarang.

## 1. Identitas & Dimensi Terkunci (`11e15`, Ukuran Mengikuti `day020a`)

- **Proyek**: `projects/typescript/day021p_jiaozi_ts` (TypeScript ES2022 `NodeNext`, `strict: true`, Node.js `>= 20`, nol dependensi runtime).
- **Konsep S46**: Mata uang lokal dan sirkulasi token komunitas; kecepatan beredar, konversi, dan kepercayaan.
- **Empat ekosistem awal terkunci**: `MarketTokens`, `FarmTokens`, `SchoolTokens`, `RepairTokens`.
- **26 ekosistem tambahan sintetis**: `TokenMints`, `ReserveVaults`, `MerchantNetworks`, `FarmerCooperatives`, `SchoolCanteens`, `RepairWorkshops`, `ClearingHouses`, `ConversionDesks`, `TrustCouncils`, `AcceptanceRegistries`, `PayrollDesks`, `DemurrageRules`, `WalletOperators`, `QRTerminals`, `FraudWatchers`, `DisputeMediators`, `ExpiryAuditors`, `PriceBoards`, `BarterBoards`, `ExchangeRateKeepers`, `LiquidityPools`, `LedgerAuditors`, `HouseholdWallets`, `SeasonalMarkets`, `LocalGovDesks`, `RedemptionQueues`.
- **Dimensi eksak**:
  - Entitas: `1.020` (`ENT_0000`–`ENT_1019`), tepat `34` entitas per ekosistem, `10` klaster deterministik (`CLU_0`–`CLU_9`).
  - Peran kanonis: `330` (`22` keluarga × `15` jenjang), setiap peran dipakai `>= 3` entitas.
  - Skenario: `97.200` (`10` gangguan × `9` rezim belanja × `5` rezim kepercayaan × `4` kelas kapasitas × `6` aturan penerbitan × `9` kebijakan).
  - Pasangan berarah per skenario: `1.039.380` (`1020 × 1019`), `self_pairs == 0`, `missing_pairs == 0`.
  - Langkah waktu: `630` tick (`3` musim perdagangan sintetis × `210` tick).
  - Tahap: `165` (`S001`–`S165`).
  - Target keluaran (skala `day020a`): `>= 6.555` SVG valid (`>= 6` jenis struktur berbeda, `<= 15.360` byte, semua hash unik), manifest logis `>= 127.020` entri (batas standar `>= 105.470`), trace sentinel target `23.040` rekaman (`360` skenario × `64` snapshot tick), baris logika produksi `src/` non-katalog tanpa `tests/` `>= 3.071` (batas standar `>= 2.775`), butir teori unik `>= 35`.

## 2. Unit Akuntansi & Tiga Neraca Independen (Residu Nol)

Unit diskret bilangan bulat sintetis: `token-unit`, `reserve-unit`, `payment-unit`; waktu dalam `tick` abstrak. Transfer kliring antar-jaringan dicatat sebagai transfer internal (`internalClearingTransfer`) dan tidak dihitung ganda sebagai penerbitan atau penebusan.

1. **Neraca Token**:
   `initial_token_supply_unit + issued_token_unit = redeemed_token_unit + expired_token_unit + final_token_supply_unit`
2. **Neraca Cadangan**:
   `initial_reserve_unit + reserve_inflow_unit = reserve_outflow_unit + conversion_fee_retained_unit + final_reserve_unit`
3. **Neraca Pembayaran**:
   `payment_attempt_unit = accepted_payment_unit + refused_payment_unit + pending_final_unit`

Seluruh komponen dihitung langsung dari fungsi prosesnya masing-masing, tidak pernah sebagai residu; residu ketiga neraca wajib tepat `0` di seluruh `97.200` skenario.

## 3. Mekanisme Inti TypeScript (SIM-14)

1. `issueTokensAgainstReserve` (`src/issuance.ts`): menerbitkan token terhadap brankas cadangan menurut 6 rumus aturan penerbitan (`RULE_0`–`RULE_5`), plafon cadangan penuh (`POL_2`/`POL_8`), batas terkait kepercayaan (`POL_5`), suntikan upah token (`POL_6`/`D7`), dan pembekuan cadangan (`D2`).
2. `settlePaymentsAndVelocity` (`src/payments.ts`): memproses kedatangan transaksi Poisson × ukuran tiket Lognormal, penerimaan pedagang Beta & kliring lintas jaringan (`POL_4`), percepatan belanja & peluruhan demurrage (`POL_1`/`RULE_2`), akses terminal QR (`POL_7`), tundaan kliring Gamma tanpa offset konstan hampa, dan kecepatan beredar terukur dari volume transaksi nyata.
3. `convertAndRedeem` (`src/conversion.ts`): mengeksekusi penebusan ke mata uang nasional, lonjakan panen/krisis (`D3`/`D9`), tarif konversi berjenjang (`POL_3`/`POL_8`: meredam antrean borongan sekaligus menaikkan diskon efektif pemegang kecil), lonjakan biaya (`D8`), dan pemisahan eksak `reserveOutflow + conversionFeeRetained === redeemedTokens`.
4. `updateTrustAndAcceptance` (`src/trust.ts`): memperbarui indeks kepercayaan menurut rasio cakupan cadangan, rasio penolakan pembayaran & gagal tebus, tarikan demurrage (`POL_1`), serta lompatan berekor berat (`TRU_3`/`D1`/`D9`); penerimaan pedagang mengikuti kepercayaan dengan histeresis asimetris (keluar cepat saat `< 0,68`, pulih lambat saat `> 0,76`).
5. `evaluateAllPairs` (`src/pairs.ts`): mengevaluasi seluruh `1.039.380` pasangan berarah menggunakan bitmap terkemas `Uint32Array(32513)` pra-alokasi (`loop_allocs === 0`), pasangan tanpa jalur tetap dievaluasi dengan label `no_process_route`, derau deterministik 32-bit `Math.imul`, kontrol negatif lubang (`hole 42->777`, `missing_pairs === 1`), dan uji sensitivitas atribut pasangan.

## 4. Grid Faktorial, Distribusi & Kebijakan

- **PRNG**: `SplitMix64` → `xoshiro256++` berbasis pasangan `Uint32` (`Math.imul`, `>>> 0`, nol `BigInt` di hot-loop, nol `Math.random`). Seed CRN diturunkan dari sel non-kebijakan `crnCellId = floor(scenarioId / 9)` agar `POL_0`–`POL_8` menerima urutan undian acak identik.
- **Distribusi per proses**: Poisson (jumlah transaksi & laju tebus), Lognormal (nilai transaksi & derau penerbitan), Beta (penerimaan pedagang & akses QR), Weibull (kecenderungan simpan/hoarding & masa hidup token), Gamma (tundaan penyelesaian kliring), Kategorikal (pangsa pemegang kecil `0,28/0,42/0,56/0,70`), dan lompatan Pareto berekor berat (guncangan kepercayaan).
- **9 Rezim Belanja (`SPD_0`–`SPD_8`)**: rendah stabil (`0,78`), sedang stabil (`1,00`), puncak pasar mingguan (periode 7 tick), puncak panen (gelombang musiman), musim tahun ajaran (`sPos < 35`), berekor kanan (`exp(0,24 Z)`), pola semester (`cos(2φ)`), pergeseran tren menaik, dan berkorelasi klaster.
- **5 Rezim Kepercayaan (`TRU_0`–`TRU_4`)**: stabil tinggi, terkikis perlahan, musiman, lompatan berekor berat (`pJump = 0,055`), dan kehilangan kepercayaan berkorelasi klaster.
- **4 Kelas Kapasitas (`CAP_0`–`CAP_3`)**: `initialSupply` `{18000, 26000, 36000, 48000}` token-unit, `initialReserve` `{16200, 24700, 36000, 50400}` reserve-unit, `maxIssuePerTick` `{420, 600, 820, 1080}`, `clearingCapacity` `{520, 740, 980, 1280}`, `redemptionDeskCap` `{340, 490, 660, 880}`.
- **6 Aturan Penerbitan (`RULE_0`–`RULE_5`)**: `FullReserve`, `FractionalReserve`, `DemurrageDecay`, `WorkBackedIssue`, `TieredConversion`, `TrustLinkedCap`.
- **10 Gangguan (`D0`–`D9`)**: `D0_Nominal`, `D1_TrustShock` (40 tick/musim), `D2_ReserveFreeze` (35 tick/musim, beku 34%), `D3_HarvestCashCrunch` (210 tick musim ke-2, lonjakan tebus 2,35×), `D4_MerchantExit` (40 tick/musim, keluar 38%), `D5_FakeTokenWave` (30 tick/musim, tolak +22%), `D6_FloodCut` (30 tick/musim, kliring -45%), `D7_PayrollInjection` (30 tick/musim, upah 1,75×), `D8_ConversionFeeSpike` (210 tick, +240 bps), `D9_CompoundTrustHarvest` (gabungan D1+D3).
- **9 Kebijakan (`POL_0`–`POL_8`)**: `POL_0` kontrol; `POL_1` demurrage; `POL_2` cadangan penuh tambahan; `POL_3` biaya konversi berjenjang; `POL_4` kliring antar-jaringan; `POL_5` batas penerbitan terkait kepercayaan; `POL_6` upah sebagian token; `POL_7` terminal QR & dompet seluler; `POL_8` paket `POL_2 + POL_3` beranggaran bersama.

## 5. Hipotesis A Priori, Interaksi, Plasebo & Ambang Anti-Hampa

Uji CRN berpasangan atas `N = 240` blok representatif per hipotesis, dengan koreksi Bonferroni `m = 6` uji dua-sisi ($z_{\text{Bonf}} = \Phi^{-1}(1 - 0,05/12) = 2,638257$ dihitung penuh via aproksimasi Acklam di `normalInvCdf`) dipadukan lantai minimum `3 SE` (`z_min = 3,0`). Lantai anti-hampa (SIM-08): `SE >= 1e-6`, `|t| <= 1e3`, `|d| <= 50`.

1. **`H1_POL1_DemurrageVelocityTrust`** (pada `D1_TrustShock`): `POL_1` menaikkan `token_velocity_ratio` minimal `+10%` (`t >= 3,0`) sekaligus menurunkan `trust_index_ratio` minimal `-3%` (`t <= -3,0`) dibanding `POL_0`. *Falsifier*: salah satu arah, ambang persen, atau signifikansi gagal, atau uji berstatus `hampa`.
2. **`H2_POL3_TieredRunSmallHolder`** (pada `D3_HarvestCashCrunch`): `POL_3` menurunkan `redemption_run_peak_unit` minimal `-8%` (`t <= -3,0`) sekaligus menaikkan `small_holder_discount_ratio` minimal `+4%` (`t >= 3,0`) dibanding `POL_0`. *Falsifier*: salah satu syarat gagal atau `hampa`.
3. **`H3_POL4_ClearingAcceptanceLag`** (seluruh gangguan): `POL_4` menaikkan `cross_network_acceptance_ratio` minimal `+6%` (`t >= 3,0`) sekaligus menaikkan `settlement_lag_tick` minimal `+4%` (`t >= 3,0`) dibanding `POL_0`. *Falsifier*: salah satu syarat gagal atau `hampa`.
4. **Interaksi `POL_2 × POL_5`**: diukur pada `40` sel sentinel CRN (identik benih) terhadap `issued_token_unit` untuk mengklasifikasikan substitusi sub-aditif atau komplementaritas super-aditif.
5. **Kontrol Negatif Plasebo**: jalur label-nol identik bit-demi-bit dengan `POL_0` (`maxAbsDiff === 0`), dan pemisahan acak label kontrol tidak signifikan (`|t| < 3,0`).

## 6. Lima Belas Kriteria A Priori (`C01`–`C15`)

- `C01_ExactDimensions`: `ent=1020, role=330, eco=30, tick=630, stg=165, sc=97200`.
- `C02_RoleCoverage`: `unused=0, min_role>=3`.
- `C03_AllPairsBitmap`: `pair_fail=0, self=0, hole=true, sens=true, allocs=0`.
- `C04_ReferenceTrace`: `trace_valid=true` (tick monoton naik, target `23.040` rekaman).
- `C05_IndependentLedgers`: `ledger_fail=0` pada ketiga neraca.
- `C06_FiniteBounds`: `non_finite=0, oob=0`.
- `C07_HandFixtures`: `5/5` fixture domain dijalankan nyata & `ledger_fail=0`.
- `C08_EcosystemDistinctness`: `distinct=30/30` ekosistem pada benchmark kontrol.
- `C09_DeterminismParity`: `run1_hash === run2_hash === det_csv_fnv1a` & paritas worker `1/2/4/8`.
- `C10_OutputScaleTargets`: `rows=97200, svg>=6555, types>=6, maxB<=15360, uniq=svg`; `tercapai` bila `manifest>=127020`, `sebagian` bila `105470..127019`, `belum tercapai` bila `<105470`.
- `C11_NoConstantMetrics`: `constant_columns=0` (kolom bukti audit dikecualikan eksplisit).
- `C12_AntiVacuousAudit`: `vacuous_flags=0` & probe 3-pemicu detektor hampa lulus (`hampa` bila ada flag).
- `C13_CRNHypothesesAndPlacebo`: `8/8` tuas hidup, `3/3` hipotesis trade-off non-hampa, interaksi `POL_2×POL_5` terukur, plasebo bit-identik & tidak signifikan.
- `C14_ArchiveAndSpecLock`: kode keluar `merge_scenarios.py verify 021p` & `bundle_svgs.py verify 021p` lulus bit-demi-bit dan `spec_lock_hash` 64-hex cocok.
- `C15_PortabilityAndLogicLines`: `node --no-opt` paritas `small` identik, `tsc --noEmit` bersih, `dist/` tak terlacak, berkas `<=60`, butir teori unik `>=35`, baris logika `src/` non-katalog tanpa `tests/` (`tercapai` `>=3071`, `sebagian` `2775..3070`, `belum tercapai` `<2775`).
