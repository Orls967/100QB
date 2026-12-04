# SPEC.md — Dugnad (`day016c_dugnad_go`, Konsep S09, Skala 11e15)

## 1. Ruang Lingkup & Penyangkalan Sintetis

Proyek **Dugnad** (`day016c_dugnad_go`) adalah simulasi federasi brigade relawan darurat **100% sintetis** dalam bahasa Go 1.22+. Seluruh entitas, peran, klaster, jadwal sukarela, tingkat kelelahan, waktu aktivasi, panggilan darurat, benchmark, dan keluaran adalah **ASUMSI model sintetis**; ini **bukan** sistem dispatch nyata, **bukan** data lapangan, **bukan** ambang fisiologis, dan **bukan** panduan keselamatan atau nasihat operasional dunia nyata.

### Pembeda dari Tiga Sim Terbaru
- `projects/cpp/day016b_stoa_cpp`: antrean pinjam-antar perpustakaan, ketersediaan salinan fisik, keausan buku, dan drift katalog.
- `projects/c/day016a_cursus_c`: pengiriman hub-spoke, jadwal relai, dan titik serah terlewat.
- `projects/c/day015f_kleroterion_c`: alokasi bipartit berbobot, waktu iskemia sintetis, dan jarak.
- **`day016c_dugnad_go` (Dugnad)**: fokus pada **jadwal sukarela relawan, akumulasi dan pemulihan kelelahan sintetis seiring penugasan dan jeda istirahat, serta persaingan beberapa panggilan darurat simultan atas tim dan perlengkapan berkapasitas terbatas pada graf berarah bertingkat**.

## 2. Skala `11e15` (Terkunci oleh SIM-10)

| Besaran | Nilai Terkunci |
|---|---:|
| Entitas | `1.020` (`ENT_0000`–`ENT_1019`) |
| Peran kanonis | `330` (`22` keluarga × `15` peran, tiap peran `>= 3` entitas) |
| Ekosistem | `30` (`34` entitas per ekosistem) |
| Skenario faktorial | `97.200` (`10 × 9 × 5 × 4 × 6 × 9`) |
| Pasangan berarah per skenario | `1.039.380` (`1020 × 1019`, `self_pairs == 0`) |
| Langkah waktu | `630` (tick/menit simulasi) |
| Tahap | `165` (`S001`–`S165`, kelompok A–H) |
| Kriteria a priori | `15` (`C01`–`C15`) |
| SVG | `>= 6.555` berkas valid XML, `<= 15.360` byte, `>= 6` jenis grafik |
| Manifest logis | `>= 105.470` entri |
| Baris logika Go | `>= 2.775` (dilaporkan terpisah dari `total_lines`) |

## 3. Mekanisme Inti dan Nama Fungsi Go Nyata (SIM-14)

1. **Kedatangan Panggilan Simultan & Distribusi Ekosistem** — `ComputeCallArrivals` (`internal/dispatch/dispatch.go`):
   - `FireBrigades` (`E01`): *compound Poisson* sintetis dengan laju dasar $\lambda_0$ dan ukuran batch diskret $B \in \{1,2,3,4\}$ berbobot geometris ($p_B = 0.55$).
   - `FloodTeams` (`E02`): *Markov-modulated Poisson* sintetis 2-state ($S_{\text{tenang}}, S_{\text{lonjakan}}$) dengan matriks transisi $P_{01}, P_{10}$ yang bergantung pada rezim kedatangan.
   - `RescueBoats` (`E03`): waktu aktivasi dan perjalanan graf berdistribusi *Lognormal*($\mu_{\ln}, \sigma_{\ln}$) dengan nilai tengah sintetis $\approx 6.5$–$14.0$ tick.
   - `FirstAidPosts` (`E04`): waktu layanan per tugas berdistribusi *Gamma*($k, \theta$) dengan bentuk $k=2.5$ dan skala $\theta$ bergantung beban.
   - Ekosistem `E05`–`E30` (komponen model sintetis tambahan, bukan daftar resmi sumber S09): masing-masing memakai kombinasi parameterisasi kedatangan, kapasitas perlengkapan, sensitivitas kelelahan, dan bobot bantuan antarklaster yang berbeda.
2. **Pembaruan Kelelahan & Pemulihan** — `UpdateFatigueAndRecovery` (`internal/fatigue/fatigue.go`):
   - Saat tim/entitas bertugas aktif: $F_{t+1} = \min(1.0, F_t + \alpha_{\text{load}} \cdot (1 + 0.25 \cdot \text{concurrency\_ratio}))$.
   - Saat jeda istirahat atau di luar shift (*off-shift*): $F_{t+1} = \max(0.0, F_t \cdot (1 - \beta_{\text{rec}}) - \delta_{\text{rest}})$.
3. **Ketersediaan Efektif Tim** — `ComputeEffectiveAvailability` (`internal/fatigue/fatigue.go`):
   - Bergantung pada status shift $S_{\text{shift}}(t)$, ambang kelelahan sintetis $F_{\max}$ ($F_t < F_{\max}$), serta rasio komposisi relawan aktif $(1 - 0.55 F_t) \cdot \text{cap\_scale}$.
4. **Resolusi Dispatch Graf Bertingkat** — `ResolveSimultaneousDispatch` (`internal/dispatch/dispatch.go`):
   - Graf berarah bertingkat: `LocalPost` (tier 0) $\to$ `CoordNode` (tier 1) $\to$ `InterClusterAid` (tier 2) pada 10 klaster sintetis.
   - Panggilan simultan bersaing memperebutkan tim dan perlengkapan terbatas berdasarkan skor rute, keterhubungan graf, jadwal, dan kapasitas tersisa.
5. **Evaluasi All-Pairs Berarah** — `EvaluateAllPairs` (`internal/pairs/pairs.go`):
   - Mengevaluasi seluruh `1.039.380` pasangan `(i, j)`, `i != j`, menggunakan bitmap `1020²` bit pra-alokasi per worker.
   - Setiap pasangan diklasifikasikan secara eksplisit dengan alasan: `wrong_role`, `not_connected`, `off_shift`, `fatigue_unavailable`, `capacity_conflict`, atau `assigned_candidate`.

## 4. Unit Akuntansi dan Ledger Integer Independen

1. **Ledger Tugas-Panggilan Sintetis** (`internal/scenarios/scenarios.go`):
   $$\text{tasks\_opened} = \text{tasks\_completed} + \text{tasks\_rejected\_by\_model} + \text{tasks\_cancelled\_by\_model} + \text{tasks\_queued\_end}$$
   Seluruh 5 besaran dihitung secara independen pada setiap tick dan akhir horizon; tidak ada satu komponen pun yang diturunkan sebagai sisa aritmetis. Tugas multi-tim (`multi_team_tasks`) dicatat terpisah dari jumlah tugas agar tidak dihitung ganda.
2. **Ledger Menit-Relawan Sintetis** (`internal/fatigue/fatigue.go`):
   $$\text{vol\_min\_total} = \text{vol\_min\_assigned} + \text{vol\_min\_rest} + \text{vol\_min\_idle} + \text{vol\_min\_unavailable}$$
   Setiap entitas pada setiap tick (1 tick = 1 menit simulasi sintetis) menambah tepat satu penghitung status berdasarkan evaluasi aturan model.

## 5. Grid Faktorial (`97.200` Skenario)

1. **10 Profil Gangguan Sintetis (`D0`–`D9`)** (asumsi sintetis):
   - `D0_Nominal`: tanpa gangguan ekstra (mag=1.0, dur=0, klaster=0).
   - `D1_LocalShortBurst`: burst lokal singkat (mag=2.2× pada klaster 0–1, dur=45 tick, pulih cepat).
   - `D2_ProlongedModerate`: panggilan sedang berkepanjangan (mag=1.45×, dur=240 tick, klaster 0–4).
   - `D3_CrossClusterBurst`: burst serentak lintas klaster (mag=2.4×, dur=90 tick, semua 10 klaster).
   - `D4_ShiftHandoverAbsence`: absensi pada pergantian shift (kapasitas efektif -35% tiap jendela pergantian, dur=180 tick).
   - `D5_RouteDisruption`: gangguan rute graf (penalti waktu perjalanan +6.5 tick, putus 30% tautan antarklaster, dur=150 tick).
   - `D6_CommDisruption`: gangguan komunikasi simpul koordinasi (tunda koordinasi +4.0 tick & peluang salah arah +0.18, dur=120 tick).
   - `D7_EquipmentShortage`: perlengkapan terbatas (kapasitas perlengkapan ×0.60, dur=210 tick).
   - `D8_WaterTeamDrop`: kapasitas tim perairan sintetis turun (`RescueBoats`/`FloodTeams` ×0.50, dur=180 tick).
   - `D9_HighBaselineFatigueCombo`: kelelahan bawaan tinggi ($F_0 = 0.42$) + burst gabungan (mag=1.7×, dur=160 tick).
2. **9 Rezim Akumulasi/Pemulihan Kelelahan (`F0`–`F8`)**: pasangan $(\alpha_{\text{load}}, \beta_{\text{rec}})$ dari $(0.012, 0.045)$ hingga $(0.048, 0.015)$.
3. **5 Rezim Kedatangan/Panggilan Serentak (`A0`–`A4`)**: pengali laju kedatangan $\{0.75, 0.95, 1.15, 1.38, 1.65\}$ dan probabilitas transisi lonjakan Markov $P_{01} \in \{0.04, 0.08, 0.13, 0.19, 0.26\}$.
4. **4 Tingkat Kapasitas (`CAP0`–`CAP3`)**: pengali kapasitas tim/perlengkapan $\{0.68, 0.88, 1.08, 1.32\}$.
5. **6 Aturan Dispatch/Shift (`R0`–`R5`)**: `R0_FIFO`, `R1_NearestCluster`, `R2_LowestFatigue`, `R3_SeverityFirst`, `R4_BalancedRotation`, `R5_AdaptiveTier`.
6. **9 Kebijakan (`POL_0`–`POL_8`)**:
   - `POL_0_Control`: kontrol dasar.
   - `POL_1_LocalFirstDispatch`: utamakan dispatch lokal sebelum eskalasi (`local_bias = +0.35`, `local_activation_mult = 0.72`).
   - `POL_2_FatigueRecoveryThreshold`: ambang jeda/pemulihan lebih ketat (`fatigue_cap = 0.62` vs `0.82`, `rest_bonus = 1.45×`).
   - `POL_3_CrossClusterReserve`: cadangan bantuan antarklaster aktif (`intercluster_cap_boost = +0.30`, `intercluster_travel_pen = +3.8` tick).
   - `POL_4_StaggeredShift`: jadwal shift bergilir untuk mengurangi kekosongan bersamaan (`handover_gap_mult = 0.40`).
   - `POL_5_CrossSkilledLimited`: tim lintas-keterampilan sintetis dengan kapasitas terbatas (`cross_skill_bonus = +0.25`, `skill_cap_mult = 0.90`).
   - `POL_6_PriorityCallQueue`: antrean prioritas berdasarkan kategori urgensi panggilan sintetis.
   - `POL_7_SplitTeamConcurrent`: penugasan tim-terpisah untuk menangani beberapa panggilan bersamaan (`split_concurrency_bonus = +0.40`, efisiensi per unit `0.86`).
   - `POL_8_BalancedPackage`: paket `POL_2` + `POL_3` dengan batas kapasitas bersama eksplisit (`shared_cap_ceiling = 1.12`, `fatigue_cap = 0.68`, `intercluster_cap_boost = +0.18`).

## 6. Hipotesis, Trade-off, Interaksi, dan Plasebo (Terkunci Sebelum Full Run)

- **Lantai statistik**: `SE >= 1e-6`, `|t| >= 3.0` untuk klaim bermakna, status `hampa` jika `|t| > 1e3` atau `|d| > 50`. Replikasi CRN sentinel: $R = 30$ benih independen per kebijakan pada sub-grid seimbang dengan derau stokastik nyata antar-replikasi.
- **Hipotesis 1 (`H1_POL3_BurstBacklog`)**: `POL_3` menurunkan rasio tugas-panggilan masih mengantre (`queued_ratio = tasks_queued_end / tasks_opened`, satuan rasio) dibanding `POL_0` pada kondisi burst (`diff <= -0.0002`, `t <= -3.0`). *Falsifier*: `POL_3` tidak menurunkan `queued_ratio` atau `t > -3.0`.
- **Hipotesis 2 (`H2_POL2_FatigueTradeoff`)**: `POL_2` menurunkan rasio menit-relawan tidak tersedia karena kelelahan (`fatigue_unavail_ratio = vol_min_unavailable / vol_min_total`, satuan rasio) dibanding `POL_0` (`diff <= -0.010`, `t <= -3.0`), dengan **trade-off non-monoton**: menaikkan waktu aktivasi median (`activation_median_tick`, `diff >= +0.25`, `t >= 3.0`) karena jeda pemulihan lebih sering. *Falsifier*: `fatigue_unavail_ratio` tidak turun atau `activation_median_tick` justru turun signifikan.
- **Hipotesis 3 (`H3_POL1_LocalTradeoff`)**: `POL_1` menurunkan waktu aktivasi median lokal (`activation_median_tick`, satuan tick) dibanding `POL_0` (`diff <= -1.50`, `t <= -3.0`), dengan **trade-off non-monoton**: menaikkan `fatigue_unavail_ratio` (`diff >= +0.0015`, `t >= 3.0`). *Falsifier*: `activation_median_tick` tidak turun atau `fatigue_unavail_ratio` tidak naik.
- **Uji Interaksi (`POL_8 = POL_2 + POL_3`)**: membandingkan efek `POL_8 - POL_0` terhadap ekspektasi aditif `(POL_2 - POL_0) + (POL_3 - POL_0)` pada `completion_ratio` dan `queued_ratio` (ambang deviasi interaksi `|delta_int| >= 2 * SE_int`); melaporkan sinergi, saling meniadakan, atau belum meyakinkan.
- **Plasebo (`SIM-13`)**: mengacak label kebijakan menggunakan aliran PRNG dan urutan konsumsi yang identik dengan `POL_0` kontrol; selftest memverifikasi kesamaan metrik bit-demi-bit pada jalur label-nol.

## 7. Lima Belas Kriteria A Priori (`C01`–`C15`)

1. `C01_ExactDimensions`: 1.020 entitas, 330 peran, 30 ekosistem, 630 langkah, 165 tahap, 97.200 skenario.
2. `C02_RoleCoverage`: seluruh 330 peran dipakai `>= 3` entitas, jobdesk unik, 1 peran & 1 ekosistem per entitas.
3. `C03_AllPairsBitmap`: `observed_pairs=1039380`, `missing_pairs=0`, `self_pairs=0` pada semua skenario; kontrol lubang (`missing=1`) & sensitivitas pasangan lulus.
4. `C04_ReferenceTrace`: trace referensi dan sentinel valid serta dapat diaudit.
5. `C05_IndependentLedgers`: ledger tugas-panggilan dan menit-relawan seimbang (`residual == 0`).
6. `C06_FiniteBounds`: seluruh metrik finite dan dalam batas model.
7. `C07_HandFixtures`: fixture hitung tangan jadwal, kelelahan, pemulihan, panggilan simultan, dan dispatch cocok.
8. `C08_EcosystemDistinct`: benchmark kontrol 30 ekosistem berbeda secara substantif (`>= 20/30`).
9. `C09_DeterminismParity`: dua full run dan worker `1/2/4/8` menghasilkan hash FNV-1a identik.
10. `C10_OutputVolumes`: `97.200` baris CSV, `>= 6.555` SVG valid XML `<= 15.360` byte (`>= 6` jenis), `>= 105.470` entri manifest logis.
11. `C11_NoConstantColumns`: `constant_columns == 0` pada kolom metrik.
12. `C12_AntiVacuous`: `vacuous_flags` kosong atau seluruhnya dijelaskan; `SE >= 1e-6`, `|t| <= 1e3`, `|d| <= 50`.
13. `C13_CRNAndHypotheses`: CRN 9 kebijakan, 3 hipotesis tunggal, 2 trade-off non-monoton, interaksi `POL_8`, dan plasebo.
14. `C14_ArchiveAndSchema`: arsip `.csv.gz` dan `.tar.gz` terverifikasi bit-per-bit, skema valid, `spec_lock_hash` cocok.
15. `C15_ScopePortabilityDocs`: batas sintetis, portabilitas Go (`go vet`, `-race`, `-gcflags=all=-N -l`, `/tmp`), `<= 60` berkas proyek, `>= 2.775` baris logika Go, `>= 35` butir teori.
