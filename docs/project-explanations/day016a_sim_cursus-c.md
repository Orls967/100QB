# Hari 16a (`day016a`) — Cursus: Simulasi Federasi Pos dan Kurir Jarak Terakhir Sintetis (C11, Konsep `S07`, Skala `11e15`)

## 1. Identitas Sesi
- **Kode Sesi**: `day016a` · **No. Sesi**: `109` · **Jenis**: `sim` · **Bahasa**: `C11`
- **Konsep**: `S07` (*Pos dan kurir jarak terakhir*: hub-spoke, jadwal relai, titik serah) · **Nama Proyek**: `Cursus` (`reference.md`)
- **Tanggal (WITA)**: `2026-12-05`
- **Status Akhir**: `14/15 tercapai`, `1/15 belum tercapai` (`C13_CRNAndHypotheses` karena `H1` terfalsifikasi di bawah `hub_eff=0.86` dan `Placebo` paritas blok menyimpang; dilaporkan apa adanya sesuai `UMM-03`), `0 hampa`.
- **Artefak Utama**:
  - Proyek C11: [projects/c/day016a_cursus_c/](../../projects/c/day016a_cursus_c/) (`SPEC.md` terkunci SHA-256 `d09a7be55acf132f003082adc67711afd45dadb14c6c5f7774268dddd8333427`)
  - Keluaran & Arsip: [outputs/day016a/results.json](../../outputs/day016a/results.json), [scenarios_all.csv.gz](../../outputs/day016a/scenarios_all.csv.gz), [svgs_all.tar.gz](../../outputs/day016a/svgs_all.tar.gz), [trace_all_016a.csv.gz](../../outputs/day016a/traces/trace_all_016a.csv.gz)
  - 6 Grafik Ringkasan: [day016a_policies_crn.svg](../../outputs/figures/day016a_policies_crn.svg), [day016a_disturbances.svg](../../outputs/figures/day016a_disturbances.svg), [day016a_ecosystems_30.svg](../../outputs/figures/day016a_ecosystems_30.svg), [day016a_tradeoffs.svg](../../outputs/figures/day016a_tradeoffs.svg), [day016a_schedules.svg](../../outputs/figures/day016a_schedules.svg), [day016a_pol8_interaction.svg](../../outputs/figures/day016a_pol8_interaction.svg)

## 2. Masalah & Tujuan
Memodelkan federasi pengiriman paket sintetis pada jaringan **hub-spoke berarah** dengan **keterlambatan diskret akibat jadwal relai dan titik serah** pada skala terkunci `11e15` (`1.020` entitas, `330` peran, `30` ekosistem, `97.200` skenario, `1.039.380` pasangan berarah per skenario, `630` langkah, `165` tahap).

**Pembeda dari `day008f` (tumpang tindih parsial):**
`day008f` ([day008f_sim_supply-chain-octalingual.md](day008f_sim_supply-chain-octalingual.md)) memodelkan rantai pasok 3 pabrik / 4 gudang / 10 toko dengan 3 kurir (`C0`–`C2`), tarif bertingkat, lead time stokastik, dan kebijakan inventori `(s,S)`. Sebaliknya, `day016a` (`Cursus`, `S07`) memodelkan:
1. Topologi berarah hierarkis 4-tingkat (`ORIGIN -> CONSOLIDATION -> RELAY -> HANDOFF`) dengan evaluasi penuh `1.039.380` pasangan berarah per skenario;
2. Penalti keterlambatan diskret akibat *missed handoff* pada jadwal relai (`arrival_mod > eff_headway * 0.62`) yang menambah siklus tunggu penuh;
3. Empat bentuk distribusi berbeda untuk 4 ekosistem awal terkunci (`Poisson`, `Lognormal`, `Diskret`, `Beta + Diskret`) serta 26 kategori simulasi sintetis tambahan;
4. Ledger integer independen per paket (`parcels_entered == parcels_delivered + parcels_lost_rule + parcels_end_queue`).

## 3. Fungsi & Struktur Modul
Proyek C11 di [projects/c/day016a_cursus_c/](../../projects/c/day016a_cursus_c/) terdiri dari 13 berkas sumber (`2.777` baris logika C, `3.092` total baris C):
- `rng.c/.h`: `SplitMix64` seeder + `xoshiro256++`, FNV-1a 64-bit, sampler `Normal`, `Poisson`, `Lognormal`, `Beta`, dan `Discrete`.
- `registry.c/.h`: `330` peran kanonis (`22` keluarga × `15`), `1.020` entitas (`34` per ekosistem), ekspor `registry_roles_330.csv` dan `registry_entities_1020.csv`.
- `eco_rules.c/.h`: aturan 30 ekosistem (`E00_UrbanHubs`–`E29_LedgerCheckpoints`) dan benchmark kontrol.
- `pairs.c/.h`: graf hub-spoke (`dist_su`, `adj`, `leg_cap`), evaluasi semua-pasangan `1.039.380` dengan bitmap & popcount, kontrol lubang, serta uji sensitivitas ruas.
- `model.c/.h`: mesin simulasi 630 langkah, kedatangan paket AR(1) + musiman ($P=90$), 10 profil gangguan (`D0`–`D9`), 9 kebijakan (`POL_0`–`POL_8`), dan 4 fixture hitung tangan.
- `scenarios.c/.h`: eksekusi paralel `pthread` (`1/2/4/8` worker) dan penulisan `scenarios_all.csv` + `samples/sc_00000..00059.csv`.
- `stages.c/.h`, `stats.c/.h`, `audit.c/.h`, `output.c/.h`, `report_svg.c`, `validation.c/.h`, `main.c`, dan `tests/selftest.c` (`1` fungsi `main(void)`).

## 4. Uraian Alur Kerja Kode
1. `make selftest` memverifikasi PRNG, registry `330/1020/30`, benchmark ekosistem, bitmap all-pairs (`1.039.380`), kontrol lubang (`missing=1`), sensitivitas ruas, 4 fixture hitung tangan, konservasi ledger (`unbalanced=0`), paritas worker `1==4`, dan `loop_allocs=0`.
2. `make small` menguji seluruh 9 kebijakan pada 360 skenario dengan `-O2` dan `-O0` (hash identik `bed83311ca9f5b30`).
3. `make workers` memverifikasi paritas hash `bee8749fbe22e82d` untuk `1/2/4/8` worker.
4. `make run` dijalankan 2 kali penuh (`97.200` skenario), menulis CSV, 60 sampel, trace referensi, `165` tahap (`S001`–`S165`), `6.555` SVG, dan 6 grafik ringkasan.
5. `make verify` membundel dan memverifikasi `svgs_all.tar.gz` dan `scenarios_all.csv.gz` bit-demi-bit sebelum menulis `results.json`.

## 5. Metode & Parameter Terkunci
- **Grid Faktorial**: `10` gangguan × `9` jadwal relai (`1.5..8.0` jam sim) × `5` permintaan (`0.75..1.45`, AR(1) `0.45..0.80`) × `4` kapasitas (`0.75..1.50`) × `6` aturan rute × `9` kebijakan = `97.200` skenario.
- **Distribusi 4 Ekosistem Awal (ASUMSI model sintetis)**:
  - `E00_UrbanHubs`: Poisson ($\lambda=6.50$).
  - `E01_RuralRoutes`: Lognormal ($\mu_{\log}=1.45, \sigma_{\log}=0.38$).
  - `E02_IslandLinks`: Diskret ($\{2.0, 4.0, 6.0, 9.0\}$, $p=\{0.25, 0.35, 0.25, 0.15\}$).
  - `E03_ParcelLockers`: Beta ($\alpha=3.40, \beta=1.90$) untuk hunian & Diskret ($\{1.0, 3.0, 6.0, 12.0\}$) untuk waktu pengambilan.
- **CRN & Uji Statistik**: `N=40` replikat berpasangan, lantai `SE >= 1e-6`, batas anti-vacuous `|t| <= 1e3`, `|d| <= 50`.

## 6. Target & Ambang A Priori
1. Skala tepat `1020/330/30/630/165/97200/1039380`.
2. `0` kegagalan pasangan & ledger; kontrol lubang `missing=1`; `constant_columns=0`; `loop_allocs=0`.
3. `>= 6.555` SVG valid (`<= 15.360` B), `>= 6` jenis grafik, `>= 105.470` entri manifest, `>= 2.775` baris logika C.
4. Determinisme penuh `run1 == run2` dan `workers 1/2/4/8`.
5. Tiga hipotesis (`H1`, `H2`, `H3`) + `Placebo` + uji interaksi `POL_8`.

## 7. Status Pencapaian Berbasis Bukti (`C01`–`C15`)

| Kriteria | Status | Bukti Terukur (`outputs/day016a/results.json`) |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=1020 role=330 eco=30 steps=630 stages=165 sc=97200` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3 eco_min=34 dup=0` |
| `C03_AllPairsBitmap` | `tercapai` | `fail=0 hole=1 sens=1` (`observed=1039380`, `self=1020`) |
| `C04_ReferenceTrace` | `tercapai` | `trace_valid=true` (`trace_all_016a.csv.gz`, 16 KB) |
| `C05_ParcelLedger` | `tercapai` | `unbalanced=0` di seluruh `97.200` skenario |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=1` (4 fixture hitung tangan lulus) |
| `C08_EcosystemDistinct` | `tercapai` | `distinct_eco=23/30` (`>= 20/30`) |
| `C09_DeterminismParity` | `tercapai` | `run1=9266656f2908ed25`, `run2=9266656f2908ed25`, `worker=bee8749fbe22e82d` |
| `C10_OutputVolumes` | `tercapai` | `svgs=6555 uniq=6555 max_b=6948 manifest=106530` |
| `C11_NoConstantColumns` | `tercapai` | `const_cols=0` (`24` kolom CSV) |
| `C12_AntiVacuous` | `tercapai` | `vacuous=0`, `SE >= 1e-6`, `|t| <= 1e3`, `|d| <= 50` |
| `C13_CRNAndHypotheses` | `belum tercapai` | `h1=0(t=1.90)` terfalsifikasi; `h2=1(t=30.24)`; `h3=1(t=-39.47)`; `plac=0(t=6.70)` |
| `C14_ArchiveAndSchema` | `tercapai` | `archive_verified=true`, `spec_lock_hash` cocok |
| `C15_ScopePortabilityDocs` | `tercapai` | `logical=2777 total=3092 loop_allocs=0` |

![Kebijakan CRN](../../outputs/figures/day016a_policies_crn.svg)
![Profil Gangguan](../../outputs/figures/day016a_disturbances.svg)
![Benchmark 30 Ekosistem](../../outputs/figures/day016a_ecosystems_30.svg)
![Trade-Off Kebijakan](../../outputs/figures/day016a_tradeoffs.svg)
![Jadwal Relai](../../outputs/figures/day016a_schedules.svg)
![Interaksi POL_8](../../outputs/figures/day016a_pol8_interaction.svg)

## 8. Pemisahan Fakta, Asumsi, Hasil, dan Batas Model
- **FAKTA**: Seluruh `97.200` skenario dan `1.039.380` pasangan/skenario berjalan deterministik tanpa alokasi hot-loop (`run1=40,8570 s`, `run2=39,7299 s`, `rss=22,22 MB`, hash `9266656f2908ed25`).
- **ASUMSI**: Seluruh distribusi parameter (`Poisson`, `Lognormal`, `Diskret`, `Beta`), proses AR(1) musiman, kapasitas, jarak `su`, 10 gangguan, dan 26 kategori ekosistem tambahan adalah asumsi model sintetis.
- **HASIL**: `POL_6_HandoffLockerExpand` mencatat ketepatan waktu tertinggi (`46,8615%`, `+8,0068%`, `t=17,51`), `POL_2` mencapai `43,6473%` (`H3` tercapai, `t=-39,47`), `POL_5` menaikkan ketepatan waktu terganggu (`H2` tercapai, `t=30,24`), `POL_1` meningkatkan ketepatan waktu (`42,0113%`) namun menaikkan sedikit *missed handoff* rata-rata (`t=1,90`) akibat penurunan kapasitas efektif hub (`hub_eff=0,86`) dan menurunkan *throughput* (`6,55 -> 6,15`), sehingga `H1` terfalsifikasi. Pada `POL_8`, interaksi ketepatan waktu hampir aditif (`delta=+0,2651%`, `t=0,62`), sedangkan pada *missed handoff* bersifat sinergis (`delta=-5,2425`, `t=-7,14`).
- **BATAS MODEL**: Replikat `rep = block % 40` memetakan indeks genap/ganjil pada strata jadwal berbeda sehingga `Placebo` paritas blok menghasilkan `t=6,70` (`belum tercapai`); pemodelan tidak merepresentasikan operasi pos nyata.

## 9. Landasan Teori (36 Butir)
1. **Topologi Hub-Spoke Hierarkis** — Pengelompokan aliran melalui hub konsolidasi dan titik relai mengurangi jumlah koridor langsung sambil memusatkan antrean.
2. **Penjadwalan Relai Diskret** — Keberangkatan berperiode tetap $T_{\text{rel}}$ mengubah keterlambatan kontinu menjadi loncatan tunggu diskret saat batas keberangkatan terlewat.
3. **Penalti Missed Handoff** — Kegagalan memenuhi jendela relai memaksa paket menunggu siklus keberangkatan berikutnya.
4. **Dekomposisi Waktu Pengiriman** — Total waktu akhir merupakan penjumlahan waktu tempuh ruas, waktu antrean hub, waktu layanan titik serah, dan waktu tunggu relai.
5. **Kapasitas Terbatas di Titik Serah** — Pembatasan laju layanan per langkah memicu penumpukan antrean dan aturan kehilangan saat kapasitas terlampaui.
6. **Evaluasi All-Pairs Berarah** — Penilaian penuh seluruh $N(N-1)$ pasangan entitas memastikan cakupan graf diukur dari data nyata, bukan konstanta.
7. **Gerbang Alasan Pasangan** — Klasifikasi eksplisit (`wrong_stage`, `no_route`, `capacity_full`, `missed_handoff`, `candidate_routed`) menjaga auditabilitas jalur tidak layak.
8. **Kontrol Lubang Bitmap** — Penghapusan satu bit pasangan uji membuktikan detektor bitmap menangkap tepat `missing_pairs = 1`.
9. **Sensitivitas Topologi Ruas** — Pemutusan satu sisi antar-hub mengubah jumlah pasangan layak dan membuktikan ketergantungan pada graf.
10. **Konservasi Ledger Paket Integer** — Persamaan `entered == delivered + lost_rule + end_queue` menjamin tidak ada paket yang hilang tanpa pencatatan.
11. **Distribusi Kedatangan Poisson** — Pemodelan cacah kedatangan batch per langkah pada `UrbanHubs` dengan parameter laju $\lambda$.
12. **Distribusi Durasi Lognormal** — Pemodelan waktu tempuh miring kanan pada `RuralRoutes` yang selalu bernilai positif.
13. **Jadwal Keberangkatan Diskret** — Pemodelan waktu relai pada `IslandLinks` sebagai himpunan slot keberangkatan terbatas.
14. **Distribusi Hunian Beta** — Pemodelan fraksi keterisian loker pada `ParcelLockers` dalam selang $[0,1]$.
15. **Waktu Pengambilan Diskret** — Pemodelan jeda pengambilan penerima pada loker dengan bobot probabilitas bertingkat.
16. **Proses Permintaan AR(1) Musiman** — Penggabungan komponen sinusoidal periode $P=90$ dengan autokorelasi $\phi$ dan inovasi Gaussian.
17. **Profil Gangguan Berdiferensiasi** — Sepuluh skenario gangguan dibedakan menurut amplitudo, durasi, cakupan klaster, dan kurva pemulihan.
18. **Trade-Off Frekuensi Relai vs Kapasitas Hub** — Peningkatan frekuensi keberangkatan menekan waktu tunggu jadwal tetapi membebani kapasitas penanganan hub (`POL_1`).
19. **Trade-Off Prioritas Tenggat vs Disparitas** — Prioritas paket mendesak memperbaiki ketepatan waktu agregat sambil memperlebar kesenjangan klaster jauh (`POL_2`).
20. **Trade-Off Kapasitas Cadangan vs Operasi Normal** — Pencadangan kapasitas untuk gangguan menurunkan kapasitas efektif pada kondisi normal (`POL_3`).
21. **Konsolidasi Batch Pra-Relai** — Penambahan waktu tinggal di hub meningkatkan efisiensi muatan ruas (`POL_4`).
22. **Pengalihan Rute Jalur Cadangan** — Penggunaan koridor alternatif meredam dampak penutupan ruas saat gangguan (`POL_5`).
23. **Ekspansi Titik Serah dan Loker** — Peningkatan kapasitas serah akhir mengurangi hambatan antrean hilir (`POL_6`).
24. **Penjadwalan Adaptif Berbasis Antrean** — Penyesuaian laju antrean berdasarkan estimasi beban aktif mengurangi akumulasi paket-jam (`POL_7`).
25. **Uji Interaksi Non-Aditivitas** — Kontras $(POL\_8 - POL\_0) - [(POL\_1 - POL\_0) + (POL\_3 - POL\_0)]$ membedakan sinergi dari efek aditif murni.
26. **Common Random Numbers (CRN)** — Pemakaian benih identik lintas kebijakan pada skenario yang sama menekan varians pembanding.
27. **Uji-t Berpasangan Replikat** — Penilaian signifikansi efek antar-kebijakan menggunakan selisih berpasangan pada 40 replikat.
28. **Lantai Galat Baku Anti-Vacuous** — Pembatasan $\text{SE} \ge 10^{-6}$ mencegah statistik $t$ semu pada varian nol.
29. **Deteksi Kolom Konstan** — Audit rentang minimum-maksimum seluruh metrik memastikan tidak ada keluaran degenerat.
30. **Placebo Tanpa Perubahan Parameter** — Uji kontrol negatif membantu mendeteksi ketidakseimbangan desain replikat bila $|t| \ge 3$.
31. **Generator PRNG SplitMix64 + xoshiro256++** — Pemisahan seeder dan generator utama menjamin aliran acak deterministik berperiode panjang.
32. **Determinisme Multi-Thread** — Pembagian indeks skenario deterministik per worker menghasilkan hash identik untuk 1, 2, 4, dan 8 thread.
33. **Kontrak Nol Alokasi Hot-Loop** — Penggunaan penyangga pra-alokasi menghilangkan overhead dan fragmentasi memori di dalam loop skenario.
34. **Penonaktifan Kontraksi FMA** — Flag `-ffp-contract=off` menjaga kesetaraan bit antara kompilasi `-O0` dan `-O2`.
35. **Hashing FNV-1a 64-Bit** — Sidik jari deterministik baris CSV dan berkas SVG memastikan reproduktibilitas lintas eksekusi.
36. **Verifikasi Arsip Deterministik** — Pengemasan `gzip -n` dan `tar` ber-`mtime=0` memungkinkan verifikasi bit-demi-bit setelah penyimpanan.

## 10. Kesimpulan
Implementasi C11 `Cursus` (`day016a`) memenuhi seluruh batas skala `11e15`, determinisme dual-run dan worker `1/2/4/8`, konservasi ledger `0`, evaluasi `1.039.380` pasangan/skenario, dan verifikasi arsip (`14/15 tercapai`, `C13` `belum tercapai` dilaporkan jujur).

## 11. Jejak Bukti
- Kode & SPEC: [projects/c/day016a_cursus_c/](../../projects/c/day016a_cursus_c/)
- Hasil & Arsip: [outputs/day016a/results.json](../../outputs/day016a/results.json)
