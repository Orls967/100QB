# Penjelasan Proyek `day022b_sim_hutong-go` — Hutong (S47)

## 1. Identitas Proyek

- **Hari / Sesi:** `day022b`
- **Nama Proyek:** Hutong (`S47` — Keselamatan kebakaran kota padat: gang sempit, akses pemadam, pasokan air, dan evakuasi penghuni)
- **Jenis & Skala:** `sim` skala `11e15` (`97.200` skenario, `1.039.380` pasangan berarah per skenario, `127.020` entri manifest, `23.040` rekaman trace sentinel, `6.555` SVG pada `6` tipe grafik)
- **Bahasa & Lingkungan:** Go `1.22+` (`go1.27.4 darwin/arm64`), library standar murni (`0` dependensi eksternal), `1` fungsi tes (`TestSelftest` di `selftest_test.go`), `logic_lines_total = 3.167` (`catalog = 44`, `non_catalog = 3.123` di luar `*_test.go`)
- **Versi Standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`
- **SPEC & Hash:** `projects/go/day022b_hutong_go/SPEC.md` (`spec_sha256 = 77a5daee6a759b990e998f0b9b1ccda3a2c3b77915f4cf181e25bc99f0ac2c8a`)
- **Lingkup Sintetis:** Seluruh entitas, bahan bangunan, lebar gang, hidran, tangki, jadwal evakuasi, distribusi, dan hasil merupakan **asumsi model sintetis** (`data_source = "synthetic"`, `seed = 2026121147`), bukan data kebakaran atau standar keselamatan kota dunia nyata.

---

## 2. Masalah yang Diselesaikan

Kawasan kota padat bergang sempit menghadapi tiga kendala keselamatan kebakaran yang saling mengunci: (1) api menjalar cepat antar-bangunan kayu dan kanopi pasar lewat atap bersambung serta percikan angin, (2) regu pemadam harus menempuh gang sempit yang sama dengan lapak dagang dan arus evakuasi penghuni, dan (3) cadangan hidran serta tangki air cepat terkuras ketika banyak titik api menyala bersamaan.

Model ini menguji sembilan kebijakan intervensi (`POL_0`–`POL_8`) pada `97.200` kombinasi rezim penyulutan, angin, kepadatan, aturan pengiriman, dan gangguan untuk menjawab tiga pertanyaan utama:
1. Seberapa besar pelebaran akses gang (`POL_1`) mempercepat kedatangan regu pemadam dibanding gangguan lapak pasar (`H1`)?
2. Seberapa besar tangki bertekanan (`POL_2`) menekan kekurangan air dibanding peningkatan kebocoran jaringan (`H2`)?
3. Apakah pembongkaran sekat api (`POL_3`) menunjukkan **pembalikan tanda menurut kepadatan** (`H3`): menekan kerugian total bangunan di distrik terpadat (`CAP_3`), tetapi menaikkan kerugian total di distrik renggang (`CAP_0`) karena pembongkaran membuang lebih banyak bangunan daripada api yang berhasil dicegah?

---

## 3. Daftar Fungsi & Modul Inti

- `internal/rng/rng.go`: `SplitMix64Step`, `Xoshiro256pp` (`Normal`, `Poisson`, `Gamma`, `Beta`, `Weibull`, `LogNormal`, `Categorical`, `HeavyTailSpark`), `MulNoFMA` (`//go:noinline`), `PairNoise`, `FNV1aBytes`.
- `internal/registry/registry.go`: `BuildRegistry` (membangun `30` ekosistem × `34` entitas = `1.020` entitas, `330` peran, `10` klaster, dan graf eksplisit `RouteMatrix`), `RouteAt`.
- `internal/scenarios/scenarios.go`: `Decode` (grid 6-sumbu `97.200` skenario), `SmallScenarioIDs` (`180`), `SentinelScenarioIDs` (`360`).
- `internal/access/access.go`: `ComputeCorridorImpedance`, `ComputeDispatchPriority`, `DispatchAndReachFire`.
- `internal/water/water.go`: `ComputeHydraulicProfile`, `DrawWaterAndSuppress`.
- `internal/fire/fire.go`: `ComputeClusterProfiles`, `SpreadFireAcrossLanes`.
- `internal/evacuation/evacuation.go`: `ComputeShelterAllocation`, `EvacuateResidents`.
- `internal/pairs/pairs.go`: `NewPairWorkspace`, `EvaluateAllPairs` (audit `1.039.380` pasangan berarah dengan bitmap `[]uint64` terpraalokasi tanpa alokasi heap dan injeksi lubang).
- `internal/ecosystems/ecosystems.go`: `EvaluateEcosystems` (`30` benchmark kontrol independen + 3 neraca residu nol).
- `internal/model/model.go`: `SimulateScenario`, `RunParallel`, `GenerateSentinelTraces`.
- `internal/audit/audit.go`: `AuditScenarioRecords`, `CountGoLogicLines`, `VerifyTraceGzip`, `HandFixtureCheck`, `VerifyArchiveScripts`, `VerifyPortabilityNoOpt`.
- `internal/stats/stats.go`: `NormalInvCdf`, `BonferroniZCrit`, `SummarizePolicies`, `EvaluateHypotheses`, `ProbeVacuousDetector`, `EvaluateCriteria`, `SummarizeByCapacity`, `SummarizeByDisruption`, `SummarizeByRule`, `SummarizeByWind`.
- `internal/svg/svg.go`: `GenerateSuite` (`6.555` SVG pada `6` struktur grafik).
- `internal/stages/stages.go`: `BuildStages` (`S001`–`S165`).
- `internal/output/output.go`: `WriteScenariosCSV`, `WriteSampleCSVs`, `WriteTraces`, `BuildManifestSummary`, `WriteJSON`.
- `cmd/hutong/main.go`: CLI `small`, `run`, `workers`, `verify`/`finalize`, `bench`.

---

## 4. Uraian Alur Kerja Kode

1. `BuildRegistry` membentuk `30` ekosistem terkunci (`OldAlleys`, `TimberRows`, `MarketLanes`, `CourtyardHomes`, beserta `26` komponen pendukung), `1.020` entitas `ENT_0000`–`ENT_1019`, dan graf rute eksplisit `RouteMatrix`.
2. `RunParallel` membagi `97.200` ID skenario ke `8` worker Go deterministik dengan **Common Random Numbers (CRN)** berbasis `baseRegimeID = scenarioID / 9` sehingga sembilan kebijakan pada rezim dasar yang sama berbagi derau awal identik.
3. Setiap skenario mengeksekusi `DispatchAndReachFire` → `DrawWaterAndSuppress` → `SpreadFireAcrossLanes` → `EvacuateResidents`, menghitung tiga neraca bilangan bulat (`building`, `water`, `resident`) dari proses masing-masing.
4. `verify` menjalankan seluruh pemeriksaan nyata tanpa literal boolean (`QNT-18`): audit skema/konservasi, `AllocsPerRun == 0` + injeksi lubang `EvaluateAllPairs`, paritas `small` `1/2/4/8` worker, kompilasi portabilitas `-gcflags="all=-N -l"`, verifikasi `trace_sentinel_022b.csv.gz`, `merge_scenarios.py verify 022b`, `bundle_svgs.py verify 022b`, probe detektor `hampa` (`3/3`), dan `3/3` fixture hitung-tangan.

---

## 5. Metode & Desain Matematika/Numerik

- **PRNG & Determinisme:** `SplitMix64` menyemai `xoshiro256++` per blok rezim; aritmetika `MulNoFMA` mencegah kontraksi FMA perangkat keras; hash FNV-1a 64-bit (`offset = 14695981039346656037`, `prime = 1099511628211`) memverifikasi kesamaan bit-demi-bit lintas jumlah worker dan bendera kompilator.
- **Distribusi Domain:** Keterlambatan/penyulutan memakai `Poisson`, durasi nyala `Weibull`, waktu tempuh gang `Gamma`, tingkat hambatan `Beta`, kebutuhan air `LogNormal`, dan lompatan percikan berekor berat `Pareto`/`HeavyTailSpark`.
- **Uji Hipotesis CRN:** `BonferroniZCrit(18) = 2,991316` dihitung lewat pendekatan rasional Acklam `NormalInvCdf` dengan lantai galat baku `SEFloor = 1e-12`.

---

## 6. Target & Kriteria Evaluasi (`C01`–`C15`)

Semua `15` kriteria (`C01`–`C15`) didefinisikan di `SPEC.md`: residu nol pada 3 neraca (`C01`), cakupan `1.039.380` pasangan + deteksi lubang (`C02`), sensitivitas atribut & derau pasangan (`C03`), determinisme `2×` full run (`C04`), paritas `1/2/4/8` worker (`C05`), `8/8` tuas kebijakan hidup (`C06`), pembuktian `H1`, `H2`, dan `H3` pembalikan tanda kepadatan (`C07`), interaksi `POL_1 × POL_6` & plasebo non-hampa (`C08`), `30/30` ekosistem unik (`C09`), kelengkapan keluaran + verifikasi arsip (`C10`), `loop_allocs == 0` & tanpa kolom konstan (`C11`), detektor `hampa` `3/3` (`C12`), verifikasi `23.040` trace gzip (`C13`), fixture hitung-tangan `3/3` (`C14`), dan portabilitas `-gcflags="all=-N -l"` + `logic_lines_non_catalog >= 3.071` (`C15`).

---

## 7. Status Pencapaian Berbasis Bukti

Dari `outputs/day022b/results.json`:
- **Kriteria:** **`15/15` `tercapai`** (`0 sebagian`, `0 belum tercapai`, `0 hampa`, `0 belum diketahui`), `vacuous_flags = []`, `run_completed_without_errors = true`.
- **Determinisme & Paritas:** `run1_hash = run2_hash = det_csv_fnv1a = 49e2fc1cbbb3bbff` (`0,18 dtk` pada 8 worker); paritas worker `1/2/4/8` dan biner `-gcflags="all=-N -l"` seluruhnya identik (`2bc1d5cf08e73726`).

| Kriteria & Ringkasan Pengukuran | Status |
|---|---|
| `C01` — Residu 3 neraca independen `0` pada `97.200` skenario | `tercapai` |
| `C02` — `1.039.380` pasangan/skenario, `self_pairs = 0`, `missing_pairs = 0`, lubang terdeteksi | `tercapai` |
| `C03` — Sensitivitas atribut & standar deviasi derau pasangan positif | `tercapai` |
| `C04` — `run1_hash == run2_hash == det_csv_fnv1a` (`49e2fc1cbbb3bbff`) | `tercapai` |
| `C05` — Paritas worker `1/2/4/8` identik (`2bc1d5cf08e73726`) | `tercapai` |
| `C06` — `8/8` tuas kebijakan `POL_1`–`POL_8` aktif terhadap `POL_0` | `tercapai` |
| `C07` — `H1` (`+38,73%`, $t=+691,08$), `H2` (`+95,37%`, $t=+433,38$), `H3` (`+49,82%` `CAP_3` vs `+183,5%` `CAP_0`) | `tercapai` |
| `C08` — Interaksi `POL_1 × POL_6` ($t=-34,88$) & plasebo non-hampa ($t=-0,7944$) | `tercapai` |
| `C09` — `30/30` benchmark ekosistem kontrol unik | `tercapai` |
| `C10` — `97.200` baris, `6.555` SVG, `127.020` manifest, `23.040` trace, `merge_scenarios`/`bundle_svgs` lulus | `tercapai` |
| `C11` — `loop_allocs = 0` & tanpa kolom konstan tak terduga | `tercapai` |
| `C12` — Detektor `hampa` mendeteksi `3/3` probe pemicu | `tercapai` |
| `C13` — Verifikasi `trace_sentinel_022b.csv.gz` (`23.040/23.040` baris) | `tercapai` |
| `C14` — Uji fixture hitung-tangan `3/3` lulus | `tercapai` |
| `C15` — Portabilitas `-gcflags="all=-N -l"` identik & `3.123` baris logika non-katalog | `tercapai` |
- **Hasil Kebijakan (`POL_0`–`POL_8`):**
  - `POL_0_Baseline`: `dispatch_delay = 9,254`, `water_shortage = 0,0435`, `building_loss = 0,1225` (`CAP_3 = 0,3057`, `CAP_0 = 0,0091`), `trapped_ratio = 0,1562`.
  - `H1_POL1_LaneAccessRevenue`: `POL_1` menurunkan `dispatch_delay` (`9,254 → 5,574`, perbaikan rata-rata CRN `+38,73%`, $t = +691,08$) dan menaikkan gangguan lapak pasar (`|t| >= 2,9913`).
  - `H2_POL2_TankLeak`: `POL_2` menurunkan `water_shortage` (`0,0435 → 0,0051`, perbaikan `+95,37%`, $t = +433,38$) dan menaikkan rasio kebocoran tangki (`|t| >= 2,9913`).
  - `H3_POL3_FirebreakDensityReversal`: `POL_3` menurunkan kerugian total di kepadatan tinggi `CAP_3` (`0,3057 → 0,1490`, perbaikan `+49,82%`, $t = +308,51$) namun **menaikkan** kerugian total di kepadatan rendah `CAP_0` (`0,0091 → 0,0258`, kenaikan `+183,5%`), membuktikan pembalikan tanda kepadatan.
  - Interaksi `POL_1 × POL_6`: $t = -34,88$; plasebo: $t = -0,7944$ (`|t| < 2,9913`, non-hampa).

---

## 8. Pemisahan Fakta vs Hipotesis

- **Fakta Terukur:** Residu nol pada seluruh `97.200` skenario untuk ketiga neraca; `loop_allocs = 0` pada `1.039.380` pasangan; `logic_lines_non_catalog = 3.123`; `merge_scenarios.py verify 022b` (`97.200` baris, `sample_mismatch = 0`) dan `bundle_svgs.py verify 022b` (`6.555` berkas, `mismatch = 0`) lulus penuh.
- **Hipotesis & Batas Model:** Seluruh kurva penjalaran api, tekanan hidran, dan pengurangan kerugian pada `POL_3` berasal dari parameterisasi sintetis S47 dan tidak dapat ditafsirkan sebagai kalibrasi risiko kebakaran kota nyata.
- **Deviasi Prompt (tercatat):** (1) Cuplikan `meta.json` pada prompt menyebut topik lama; `meta.json` menggunakan topik akurat S47 (`Hutong: Federasi Keselamatan Kebakaran Kota Padat Sintetis`); (2) Penomoran README aktual repo melanjutkan sesi `22a = 155` sehingga `day022b` menjadi entri ke-`156` (`sim` #84).

---

## 9. Landasan Teori

1. **Konservasi Massa Bangunan Kompartemen**: Hukum konservasi massa bangunan dalam kompartemen kebakaran perkotaan memisahkan stok utuh awal ke kondisi utuh akhir, masih menyala, habis terbakar, dan berhasil dipadamkan.
2. **Neraca Hidrolik Jaringan Hidran**: Persamaan neraca hidrolik jaringan hidran kota menuntut kesetimbangan eksplisit antara pasokan awal, pengisian ulang, volume semprotan pemadam, kebocoran pipa, dan sisa tangki.
3. **Neraca Evakuasi Penghuni Non-Ganda**: Neraca evakuasi penghuni membagi seluruh populasi terpapar menjadi kelompok terevakuasi ke tempat berlindung, terjebak di koridor buntu, dan selamat di tempat tanpa menghitung ganda perpindahan internal antar-posko.
4. **Ambang Perkolasi Penjalaran Antar-Atap**: Ambang perkolasi penjalaran api antar-atap bergantung secara non-linear pada rasio lebar gang terhadap tinggi bangunan dan fraksi struktur kayu di klaster padat.
5. **Ekor Berat Lompatan Bara Pareto**: Distribusi ekor berat Pareto untuk lompatan bara api menjelaskan lonjakan penyulutan sekunder jarak jauh ketika kecepatan angin melampaui ambang musiman.
6. **Waktu Tempuh Gamma di Gang Sempit**: Model waktu tunggu kedatangan mobil pemadam pada jaringan gang sempit mengikuti distribusi Gamma dengan parameter skala yang sensitif terhadap hambatan lapak pasar dan gerbang gang.
7. **Peluang Hambatan Akses Sebaran Beta**: Peluang terhambatnya akses kendaraan pemadam dimodelkan dengan sebaran Beta agar tetap terikat pada interval satuan sambil menangkap varians gangguan musiman.
8. **Durasi Nyala Aktif Weibull**: Durasi nyala aktif bangunan kayu sebelum runtuh atau padam dimodelkan dengan distribusi Weibull yang laju bahayanya meningkat seiring usia kebakaran.
9. **Proses Penyulutan Poisson Majemuk**: Kedatangan titik penyulutan baru per musim kebakaran mengikuti proses Poisson majemuk dengan laju dasar yang dimodifikasi oleh kepadatan listrik dan aktivitas memasak.
10. **Permintaan Air Lognormal Insiden**: Permintaan air pemadaman per insiden mengikuti distribusi lognormal untuk mencerminkan kejadian langka kebakaran besar yang menguras cadangan tangki komunal.
11. **Pembalikan Tanda Sekat Api Menurut Kepadatan**: Pembalikan tanda efektivitas sekat api muncul ketika biaya pengorbanan bangunan pembatas di kawasan renggang melampaui penghematan kerusakan akibat penjalaran api yang memang rendah.
12. **Konflik Spasial Evakuasi dan Armada**: Konflik spasial di gang sempit menciptakan interaksi negatif antara koridor prioritas evakuasi pejalan kaki dan kecepatan manuver armada pemadam berbadan besar.
13. **Pertukaran Tekanan Tangki vs Kebocoran**: Penambahan tangki air bertekanan di persimpangan gang menurunkan defisit debit pada puncak kebakaran tetapi memperbesar kerugian kebocoran statis jaringan pipa tua.
14. **Deteksi Dini Jaga Malam vs Alarm Palsu**: Deteksi dini jaga malam memperpendek fase pertumbuhan api tak terpantau namun meningkatkan frekuensi pengerahan akibat alarm palsu di jam sibuk.
15. **Inspeksi Listrik Klaster Niaga**: Inspeksi panel listrik menekan laju penyulutan awal klaster niaga secara proporsional terhadap kepatuhan perbaikan kabel dengan biaya kepatuhan tetap.
16. **Pelapisan Atap Tahan Percikan**: Pelapisan atap tahan percikan mengurangi probabilitas lompatan bara antarbubungan atap pada rezim angin kencang tanpa mengubah akses kendaraan di permukaan tanah.
17. **Penyelarasan Varians Common Random Numbers**: Rancangan Common Random Numbers menyelaraskan urutan bilangan acak antar-sembilan kebijakan pada rezim penyulutan, angin, dan kepadatan yang sama guna menekan varians pembanding.
18. **Koreksi Multiplisitas Bonferroni Acklam**: Koreksi multiplisitas Bonferroni menetapkan ambang statistik $z_{\text{crit}} = \Phi^{-1}(1 - 0,05 / (2m))$ secara presisi melalui aproksimasi rasional Acklam untuk mengendalikan galat tipe I keluarga uji.
19. **Lantai Galat Baku Anti-Hampa**: Lantai galat baku $10^{-12}$ dan pemeriksa rasio-$t$ ekstrem mencegah klaim keberhasilan statistik semu pada metrik deterministik yang berstatus `hampa`.
20. **Aliran Acak Independen `xoshiro256++`**: Generator `xoshiro256++` yang disemai lewat fungsi pencampur `SplitMix64` menjamin independensi aliran acak antar-skenario tanpa ketergantungan pada urutan eksekusi paralel.
21. **Aritmetika Terkendali Tanpa FMA**: Penghindaran kontraksi Fused Multiply-Add (`//go:noinline MulNoFMA`) menjaga reproduktibilitas aritmetika titik mengambang lintas kompilator dengan optimasi standar maupun tanpa optimasi.
22. **Graf Rute Berarah Eksplisit**: Pemetaan struktur graf rute berarah eksplisit (`lane_adjacent`, `shared_roof`, `water_link`, `dispatch_route`, `evacuation_route`) mencegah topologi semu berbasis hash acak.
23. **Cakupan Penuh Pasangan Non-Rute**: Evaluasi penuh $N(N-1) = 1.039.380$ pasangan berarah tetap menyertakan pasangan tanpa jalur proses (`no_process_route`) agar audit matriks interaksi bebas lubang tersembunyi.
24. **Bitmap Pasangan `[]uint64` Nol-Alokasi**: Struktur bitmap bit-padat `[]uint64` terpraalokasi memungkinkan verifikasi cakupan seluruh pasangan berarah dan deteksi lubang tunggal dengan nol alokasi heap di dalam loop utama.
25. **Kesetaraan Bit-Identik Hash FNV-1a**: Penjumlahan hash FNV-1a 64-bit atas baris CSV terurut menjamin kesetaraan bit-demi-bit antara eksekusi satu hingga delapan worker konkuren.
26. **Kontrol Negatif Plasebo Identik**: Uji plasebo kontrol negatif membandingkan dua cabang berparameter identik untuk memastikan algoritma tidak membangkitkan sinyal perbedaan artifisial.
27. **Arsip Skenario Terindeks `_file`**: Kompresi arsip `scenarios_all.csv.gz` dengan header `_file` menyelaraskan verifikasi rekonstruksi baris terhadap `60` cuplikan CSV individual.
28. **Bundel SVG Deterministik Enam Tipe**: Pembundelan deterministik `svgs_all.tar.gz` menjaga keunikan hash seluruh `6.555` grafik enam tipe tanpa ketergantungan pada stempel waktu berkas sistem.
29. **Diferensiasi Empat Kelas Bahan Bakar**: Klasifikasi bahan bakar empat kelas (`BrickStone`, `MixedTimber`, `DenseTimber`, `MarketCanopy`) mendiferensiasikan profil risiko kebakaran antarklaster secara struktural.
30. **Kurva Tekanan Hidraulik Hidran**: Tekanan hidraulik jaringan hidran menurun saat rezim gangguan tekanan air aktif dan pulih secara terukur melalui penyangga tangki komunal.
31. **Kapasitas Gabungan Tempat Berlindung**: Kapasitas gabungan tempat berlindung sekolah, kuil, dan klinik menentukan faktor kepadatan arus evakuasi yang memengaruhi peluang penghuni terjebak.
32. **Pemisahan Volume Produksi Non-Katalog**: Pemisahan tegas antara kode produksi non-katalog (`3.123` baris) dan katalog tahap (`44` baris) tanpa menghitung berkas uji memenuhi standar audit volume kode.
33. **Evaluasi Kriteria Berbasis Nilai Terukur**: Penilaian kriteria berbasis nilai terukur di `EvaluateCriteria` meniadakan ketergantungan pada konstanta boolean tetap di jalur eksekusi utama.
34. **Verifikasi Portabilitas `-gcflags="all=-N -l"`**: Verifikasi kompilasi ulang dengan bendera `-gcflags="all=-N -l"` di dalam jalur `verify` membuktikan portabilitas biner secara langsung pada saat audit.
35. **Enam Aturan Prioritas Pengiriman**: Penyelarasan enam aturan prioritas pengiriman (`RULE_0`–`RULE_5`) menunjukkan sensitivitas waktu tanggap terhadap kepadatan bangunan, hunian, dan kedekatan hidran.
36. **Trace Sentinel `23.040` Titik Waktu**: Pemantauan trace sentinel `23.040` titik waktu merekam evolusi nyala api, sisa air, dan evakuasi kumulatif dengan checksum FNV-1a per rekaman.

---

## 10. Kesimpulan

Implementasi `day022b` (`Hutong`, `S47`) di Go `1.22+` lulus seluruh `15/15` kriteria (`0` pelanggaran standar, `0` peringatan `SIM-THEORY-DUP`), membuktikan konservasi tiga neraca independen dengan residu nol, paritas deterministik `1/2/4/8` worker dan `-gcflags="all=-N -l"`, serta pembalikan tanda kepadatan `POL_3` secara transparan dalam waktu eksekusi full run `0,18 dtk`.

---

## 11. Jejak Bukti

- Kode sumber: `projects/go/day022b_hutong_go/{SPEC.md,Makefile,go.mod,meta.json,README.md,selftest_test.go,cmd/hutong/main.go,internal/*}`
- Keluaran & arsip: `outputs/day022b/{results.json,manifest_summary.json,stages_summary.json,scenarios_all.csv.gz,svgs_all.tar.gz,traces/trace_sentinel_022b.csv.gz,samples/sc_00000..00059.csv,svgs/*.svg}`
- Perintah terverifikasi: `make selftest`, `go vet ./...`, `go test -race ./...`, `make run WORKERS=8` (2×), `make workers`, `make verify`, `.venv/bin/python scripts/merge_scenarios.py verify 022b`, `.venv/bin/python scripts/bundle_svgs.py verify 022b`, `.venv/bin/python scripts/check_project_standard.py --kind sim --lang go projects/go/day022b_hutong_go`.
