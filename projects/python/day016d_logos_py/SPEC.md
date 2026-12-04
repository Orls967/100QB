# SPEC.md — Logos (`day016d_logos_py`, Konsep S10, Skala 11e15r)

## 1. Ruang Lingkup & Penyangkalan Sintetis

Proyek **Logos** (`day016d_logos_py`) adalah simulasi federasi kapasitas bahasa, pelatihan kompetensi jenuh, dan antrean tinjauan mutu **100% sintetis** dalam Python 3.11+ dan NumPy. Seluruh permintaan (`request-unit`), kapasitas, skor mutu, pelatihan (`training-unit`), entitas, peran, ekosistem, dan hasil adalah **ASUMSI model sintetis**; **bukan** kalibrasi empiris, **bukan** standar mutu terjemahan/juru bahasa nyata, dan **bukan** nasihat operasional.

### Pembeda dari Tiga Sim Terbaru
- `projects/go/day016c_dugnad_go` (Dugnad): jadwal sukarela, akumulasi/pemulihan kelelahan, dan dispatch panggilan bersamaan.
- `projects/cpp/day016b_stoa_cpp` (Stoa): antrean pinjam-antar perpustakaan, salinan fisik, keausan, dan drift katalog.
- `projects/c/day016a_cursus_c` (Cursus): pengiriman hub-spoke, jadwal relai, dan titik serah terlewat.
- **`projects/python/day016d_logos_py` (Logos)**: graf bipartit berarah permintaan-bahasa $\leftrightarrow$ kompetensi pasangan bahasa penerjemah/juru bahasa sintetis, pembelajaran jenuh per pasangan bahasa, serta antrean review buta berkapasitas terbatas yang mengubah mutu dan latensi.

## 2. Skala `11e15r` (Terkunci oleh SIM-16)

| Besaran | Nilai Terkunci |
|---|---:|
| Entitas | `1.020` (`ENT_0000`–`ENT_1019`) |
| Peran kanonis | `330` (`22` keluarga × `15` peran, tiap peran `>= 3` entitas) |
| Ekosistem | `30` (`34` entitas per ekosistem) |
| Skenario faktorial | `9.720` (`10 × 6 × 3 × 2 × 3 × 9`) |
| Pasangan berarah per skenario | `1.039.380` (`1020 × 1019`, `self_pairs == 0`) |
| Langkah waktu | `630` tick abstrak |
| Tahap | `165` (`S001`–`S165`, kelompok A–H) |
| Kriteria a priori | `15` (`C01`–`C15`) |
| SVG | `>= 6.555` berkas valid XML, `<= 15.360` byte, `>= 6` jenis grafik |
| Manifest logis | `>= 19.440` entri |
| Baris logika Python | `>= 2.775` (dilaporkan terpisah dari `total_lines`) |

## 3. Mekanisme Inti & Nama Fungsi Python Nyata (SIM-14)

1. **`BuildDirectedLanguagePairGraph`** (`logos/model.py`):
   - Membangun graf bipartit berarah dari permintaan pasangan bahasa $(l_{\text{src}} \to l_{\text{dst}})$ ke kandidat entitas dengan kecocokan pasangan bahasa, kompetensi Beta-terbatas $c \in [0.05, 0.99]$, dan kapasitas tersisa. Kecocokan berasal dari atribut bahasa/kompetensi, bukan pasangan acak berbasis hash.
2. **`UpdateSaturatingCompetency`** (`logos/capability.py`):
   - Pembaruan kompetensi jenuh per pasangan bahasa: $\Delta c = \eta \cdot \text{training\_effort} \cdot (1 - c)$, dengan $\eta$ asumsi rekayasa sintetis (`0.08`–`0.22`). Pelatihan mengurangi kapasitas layanan efektif pada tick berjalan (`cap_loss = training_effort * cap_penalty`) dan dampak kompetensi berlaku pada tick berikutnya.
3. **`ProcessBlindReviewQueue`** (`logos/quality_queue.py`):
   - Keluaran dengan mutu awal di bawah ambang mutu sintetis $\tau_q$ (atau terkena aturan review berisiko) masuk antrean tinjauan buta berkapasitas terbatas. Review menurunkan probabilitas cacat tersisa (*post-review defect*) sambil menambah beban reviewer dan latensi (`review_wait_p95_tick`).
4. **`EvaluateAllPairsVectorized`** (`logos/pairs.py`):
   - Evaluasi vektor NumPy atas seluruh `1.039.380` pasangan berarah `(i, j)`, `i != j`, memakai bitmap `uint8` `1020×1020` pra-alokasi per worker, dengan alasan eksplisit untuk pasangan non-kandidat (`wrong_language_pair`, `low_competency`, `in_training_window`, `review_queue_full`, `capacity_conflict`, atau `matched_candidate`).

## 4. Unit Akuntansi & Dua Ledger Integer Independen

- **Unit**: `1 request-unit`, `1 tick`, `1 training-unit`.
- **Ledger Permintaan** (`logos/model.py`):
  $$\text{requests\_opened} = \text{requests\_completed} + \text{requests\_model\_rejected} + \text{requests\_model\_cancelled} + \text{requests\_backlog\_end}$$
- **Ledger Review** (`logos/quality_queue.py`):
  $$\text{reviews\_flagged} = \text{reviews\_completed} + \text{reviews\_unresolved} + \text{reviews\_expired}$$
Seluruh komponen dihitung secara independen tanpa residu aritmetis.

## 5. Grid Faktorial (`9.720` Skenario) & Kebijakan

1. **10 Profil Gangguan (`D0`–`D9`)** (asumsi rekayasa sintetis):
   - `D0_Nominal`: tanpa gangguan (amp=1.0, dur=0).
   - `D1_SinglePairBurst`: burst singkat satu pasangan bahasa (amp=2.4×, dur=40 tick, cakupan=1 pasangan).
   - `D2_RarePairWave`: lonjakan pasangan berekor langka (amp=2.1×, dur=110 tick, pasangan langka).
   - `D3_SustainedIntake`: permintaan tinggi berkepanjangan (amp=1.45×, dur=260 tick, global).
   - `D4_ReviewerOutage`: kapasitas reviewer turun 50% (dur=150 tick, pemulihan bertahap).
   - `D5_TrainingWindowLoss`: sesi pelatihan hilang (training gain ×0.15, dur=140 tick).
   - `D6_ScheduleOverlap`: ketidaktersediaan serentak (kapasitas layanan -32%, dur=160 tick).
   - `D7_ComplexitySpike`: kompleksitas dokumen naik perlahan & menyebar (dur=240 tick, ramp 0→+0.35).
   - `D8_RoutingLatency`: komunikasi node tertunda (+3.5 tick latensi routing, dur=130 tick).
   - `D9_CompoundQueueShock`: burst permintaan (1.9×) + kapasitas reviewer turun (0.55×, dur=140 tick).
2. **6 Rezim Pelatihan Kompetensi (`TR_0`–`TR_5`)**: usaha training `{0.00, 0.10, 0.22, 0.30, 0.45, 0.65}` dengan penyusutan kapasitas kini proporsional & kejenuhan pada `TR_5`.
3. **3 Pola Permintaan (`DEM_0`–`DEM_2`)**: `DEM_0_Balanced`, `DEM_1_TruncatedZipfPareto` (ekor pasangan langka), `DEM_2_DeterministicBurst` (rotasi burst deterministik).
4. **2 Level Kapasitas (`CAP_0`–`CAP_1`)**: `CAP_0_Tight` (`0.78×`), `CAP_1_Loose` (`1.22×`).
5. **3 Aturan Matching/Review (`RULE_0`–`RULE_2`)**: `RULE_0_FIFO`, `RULE_1_HighestCompetency`, `RULE_2_CapacityBoundedEscalation`.
6. **9 Kebijakan (`POL_0`–`POL_8`)**:
   - `POL_0_Control`: kontrol dasar.
   - `POL_1_TargetedRareTraining`: pelatihan tertarget pasangan berkompetensi rendah/langka.
   - `POL_2_BlindRiskReview`: review buta pada kasus berisiko.
   - `POL_3_FlexibleCrossPairPool`: pool fleksibel lintas pasangan di atas ambang kompetensi.
   - `POL_4_SpecialistFirst`: spesialis paling kompeten dahulu.
   - `POL_5_DocumentBatching`: batching dokumen per pasangan.
   - `POL_6_TerminologyMemory`: memori istilah sintetis untuk pengulangan.
   - `POL_7_ReviewerReserve`: cadangan reviewer untuk lonjakan.
   - `POL_8_BalancedPackage`: paket `POL_1 + POL_2` dengan batas bersama kapasitas training & review.

## 6. Hipotesis, Trade-off, Interaksi, & Plasebo (Terkunci Sebelum Full Run)

- **Lantai statistik**: `SE >= 1e-6`, `|t| >= 3.0`, status `hampa` bila `|t| > 1e3` atau `|d| > 50`, `R = 30` replikasi CRN.
- **`H1_POL1_RarePairTraining`**: pada subset `DEM_1`, `POL_1` menaikkan `first_pass_quality_rate` vs `POL_0` `>= 0.005` (`t >= 3`); *falsifier*: kenaikan `< 0.005` atau `t < 3`. Trade-off throughput (`requests_completed_per_tick`) dicatat.
- **`H2_POL2_ReviewLatencyTradeoff`**: `POL_2` menurunkan `postreview_defect_rate` vs `POL_0` `>= 0.005` (`t <= -3`) dan menaikkan `review_wait_p95_tick` `>= 1.0` tick (`t >= 3`); *falsifier*: salah satu arah/ambang gagal.
- **`H3_POL5_BatchThroughputTradeoff`**: untuk permintaan dokumen berulang, `POL_5` menaikkan `requests_completed_per_tick` vs `POL_0` `>= 0.02` (`t >= 3`) dan memperburuk `request_wait_median_tick` `>= 1.0` tick (`t >= 3`); *falsifier*: salah satu arah/ambang gagal.
- **Interaksi `POL_8 = POL_1 + POL_2`**: menguji `(POL_8 - POL_0) - ((POL_1 - POL_0) + (POL_2 - POL_0))` pada mutu pasangan langka (`first_pass_quality_rate` & `postreview_defect_rate`) dengan ambang `|t_int| >= 2.0` untuk sinergi vs saling mengurangi akibat batas kapasitas bersama.
- **Plasebo (`SIM-13`)**: memakai aliran PRNG `PCG64` dan urutan konsumsi identik dengan `POL_0`; selftest memverifikasi kesamaan metrik bit-demi-bit pada jalur label-nol.

## 7. Lima Belas Kriteria A Priori (`C01`–`C15`)

1. `C01_ExactDimensions` · 2. `C02_RoleCoverage` · 3. `C03_AllPairsBitmap` · 4. `C04_ReferenceTrace` · 5. `C05_IndependentLedgers` · 6. `C06_FiniteBounds` · 7. `C07_HandFixtures` · 8. `C08_EcosystemDistinct` · 9. `C09_DeterminismParity` · 10. `C10_OutputVolumes` · 11. `C11_NoConstantColumns` · 12. `C12_AntiVacuous` · 13. `C13_CRNAndHypotheses` · 14. `C14_ArchiveAndSchema` · 15. `C15_ScopePortabilityDocs`.
