# SPEC.md — `day011a`: Federasi Respons Insiden Keamanan Perangkat Lunak Sintetis (C++20)

> Seluruh ekosistem, paket, aktor, kerentanan, protokol, dan benchmark dalam proyek ini bersifat **100% sintetis** untuk eksperimen simulasi rantai pasok perangkat lunak. Tidak ada klaim keamanan untuk proyek atau organisasi nyata.

---

## 1. Gambaran Umum & Skala

- **Bahasa & Standar**: C++20 murni (standard library saja, tanpa dependensi eksternal, tanpa jaringan saat build).
- **Horison Waktu**: `144` langkah waktu per skenario.
- **Ekosistem**: `7` subsistem rantai pasok perangkat lunak sintetis (`E0`–`E6`).
- **Entitas**: `256` entitas unik (`ENT_000`–`ENT_255`), dibagi ke 7 ekosistem (`37` entitas pada `E0`–`E3`, `36` entitas pada `E4`–`E6`).
- **Peran Kanonis**: `78` peran (`RL00`–`RL77`) dalam `13` kelompok × `6` peran. Setiap peran dipakai minimal `1` entitas.
- **Interaksi All-Pairs Berarah**: Setiap skenario full run memproses tepat `256 × 255 = 65.280` pasangan berarah (`i → j`, `i ≠ j`), `missing_pairs = 0`, `self_pairs = 0`, dengan pembaruan state nyata dan audit bitmap per skenario.
- **Grid Faktorial**: `8` kelas kerentanan × `5` tingkat dampak × `4` kebijakan disclosure × `4` kapasitas patch × `4` rezim interoperabilitas × `8` profil keterlambatan respons = `20.480` skenario (`sc_00000`–`sc_20479`).
- **Ensemble CRN**: `32` sentinel × `128` replikasi × `8` kebijakan (`P0`–`P7`) = `32.768` evaluasi.
- **Keluaran**: `20.480` CSV skenario, trace rinci sentinel & skenario referensi all-pairs, minimal `1.536` SVG (`≤ 15 KB`), galeri HTML statis, manifest, dan `results.json` (`≥ 22.000` berkas total).

---

## 2. Tujuh Ekosistem Sintetis & Benchmark Khusus

| ID | Kode | Nama Ekosistem | Entitas | Fokus & Benchmark Khusus | Metrik Utama |
| :---: | :--- | :--- | :---: | :--- | :--- |
| `0` | `E0_SOURCE_FORGE` | Source Forge | 37 | Penulis & pemelihara paket; kesiapan patch | `patch_avail_step`, `patch_quality` |
| `1` | `E1_REGISTRY_INDEX` | Registry Index | 37 | Registri, mirror, & cache; penarikan/pembaruan artefak | `yank_update_step`, `stale_cache_rate` |
| `2` | `E2_BUILD_FOUNDRY` | Build Foundry | 37 | Sistem CI/build/provenance; artefak rentan tertahan | `held_artifacts`, `repro_build_rate` |
| `3` | `E3_DEPENDENCY_GRAPH` | Dependency Graph | 37 | Resolver & konsumen dependency; paparan transitive | `transitive_exposed`, `safe_adopt_rate` |
| `4` | `E4_IMAGE_HARBOR` | Image Harbor | 36 | Image/container & distribusi biner; pencabutan & rebuild | `images_revoked`, `sig_valid_rate` |
| `5` | `E5_DISCLOSURE_SENTINEL` | Disclosure Sentinel | 36 | Riset, pelaporan, & triase; akurasi & latensi | `detect_step`, `precision`, `fp_rate` |
| `6` | `E6_PRODUCTION_FRONTLINE` | Production Frontline | 36 | Operator layanan; paparan produksi & downtime | `prod_exposure`, `patch_rate`, `downtime` |

---

## 3. Registry Kanonis 78 Peran (13 Kelompok × 6 Peran)

### Kelompok 01 — Pengembangan & Release (`RL00`–`RL05`)
- `RL00` `CORE_MAINTAINER`: Mengelola cabang utama paket inti dan menyetujui perbaikan keamanan.
- `RL01` `RELEASE_MANAGER`: Mengoordinasikan pemotongan versi rilis patch dan penandaan rilis darurat.
- `RL02` `BACKPORT_ENGINEER`: Mem-porting perbaikan kerentanan ke cabang rilis lama yang masih didukung.
- `RL03` `API_COMPAT_REVIEWER`: Memeriksa kompatibilitas ABI/API agar patch tidak mematahkan konsumen.
- `RL04` `CODE_OWNER_AUDITOR`: Memvalidasi ulasan dua pasang mata sebelum penggabungan patch kritis.
- `RL05` `UPSTREAM_SYNCHRONIZER`: Menyelaraskan fork dan modul saudara terhadap perbaikan upstream.

### Kelompok 02 — Registri & Mirror (`RL06`–`RL11`)
- `RL06` `REGISTRY_OPERATOR`: Mengelola indeks paket pusat dan metadata ketersediaan versi.
- `RL07` `ARTIFACT_YANK_CONTROLLER`: Menarik atau menandai versi paket yang terbukti kompromi agar tidak terpasang baru.
- `RL08` `MIRROR_SYNC_COORDINATOR`: Menyebarkan pembaruan indeks dan pencabutan artefak ke mirror regional.
- `RL09` `EDGE_CACHE_PURGER`: Membersihkan cache CDN dan proxy artefak agar versi rentan tidak tersaji.
- `RL10` `NAMESPACE_GUARDIAN`: Memverifikasi kepemilikan namespace dan membekukan akun penerbit yang terkompromi.
- `RL11` `TARBALL_INTEGRITY_VERIFIER`: Memeriksa checksum SHA-256 dan konsistensi manifest artefak terunggah.

### Kelompok 03 — Build & Provenance (`RL12`–`RL17`)
- `RL12` `CI_RUNNER_ORCHESTRATOR`: Menjalankan pipeline build terisolasi untuk verifikasi patch dan rebuild bersih.
- `RL13` `REPRODUCIBLE_BUILD_VERIFIER`: Membandingkan hasil build deterministik terhadap artefak biner yang dipublikasikan.
- `RL14` `PROVENANCE_ATTESTOR`: Menerbitkan atestasi asal-usul build yang mengikat sumber, skrip, dan hasil biner.
- `RL15` `SBOM_GENERATOR`: Menyusun daftar komponen perangkat lunak terstruktur untuk setiap artefak build.
- `RL16` `SIGNING_KEY_CUSTODIAN`: Mengelola rotasi kunci penandatanganan dan pencabutan sertifikat build yang bocor.
- `RL17` `HERMETIC_SANDBOX_GATEKEEPER`: Menahan artefak build yang gagal pemeriksaan isolasi jaringan atau dependensi.

### Kelompok 04 — Riset Kerentanan (`RL18`–`RL23`)
- `RL18` `STATIC_ANALYSIS_HUNTER`: Memindai pola cacat memori, injeksi, dan logika pada kode sumber paket.
- `RL19` `FUZZING_CAMPAIGN_LEAD`: Menjalankan fuzzing terarah untuk menemukan pemicu crash dan bukti konsep.
- `RL20` `SUPPLY_CHAIN_ANOMALY_ANALYST`: Mendeteksi skrip instalasi mencurigakan dan penyisipan kode berbahaya.
- `RL21` `EXPLOITABILITY_ASSESSOR`: Menilai keterjangkauan eksekusi dan prasyarat eksploitasi kerentanan.
- `RL22` `BINARY_DIFF_RESEARCHER`: Membandingkan biner sebelum dan sesudah kompromi untuk menemukan muatan tersembunyi.
- `RL23` `FALSE_POSITIVE_FILTER`: Menyaring temuan otomatis agar tidak membanjiri jalur triase dengan alarm palsu.

### Kelompok 05 — Disclosure & Triase (`RL24`–`RL29`)
- `RL24` `INTAKE_TRIAGE_ANALYST`: Menerima laporan kerentanan masuk dan memverifikasi reproduktibilitas awal.
- `RL25` `SEVERITY_SCORER`: Menghitung skor dampak komposit berdasarkan keterpaparan dan vektor serangan sintetis.
- `RL26` `EMBARGO_COORDINATOR`: Mengatur jendela embargo terkoordinasi antara pelapor, pemelihara, dan ekosistem.
- `RL27` `ADVISORY_EDITOR`: Menyusun advisori terstruktur berisi versi terdampak, mitigasi, dan versi aman.
- `RL28` `CVE_SYNTH_REGISTRAR`: Menetapkan pengenal kerentanan kanonis dan memelihara status publikasi advisori.
- `RL29` `CROSS_VENDOR_LIAISON`: Meneruskan pemberitahuan dini lintas federasi sebelum pengungkapan publik dibuka.

### Kelompok 06 — Analisis Dependency (`RL30`–`RL35`)
- `RL30` `GRAPH_INDEXER`: Memetakan hubungan dependensi langsung dan transitif antar paket sintetis.
- `RL31` `TRANSITIVE_REACH_ANALYST`: Menghitung jalur keterjangkauan dari titik masuk aplikasi ke fungsi rentan.
- `RL32` `LOCKFILE_AUDITOR`: Memeriksa berkas pengunci versi untuk mendeteksi pin versi yang terpapar.
- `RL33` `SAT_RESOLVER_TUNER`: Mengoptimalkan resolver versi agar menemukan jalur upgrade aman tanpa konflik.
- `RL34` `BREAKING_CHANGE_PREDICTOR`: Memperkirakan risiko regresi saat menaikkan versi mayor dependensi.
- `RL35` `SHADOW_DEP_DETECTOR`: Menemukan dependensi tersembunyi atau vendored yang terlewat oleh manajer paket.

### Kelompok 07 — Aplikasi Downstream (`RL36`–`RL41`)
- `RL36` `APP_PLATFORM_INTEGRATOR`: Mengintegrasikan pembaruan pustaka aman ke layanan aplikasi hilir.
- `RL37` `DEPENDENCY_BUMP_BOT_ADMIN`: Mengelola otomatisasi permintaan tarik pembaruan versi dependensi.
- `RL38` `REGRESSION_SUITE_RUNNER`: Menjalankan uji regresi dan kontrak sebelum patch dependensi diterima.
- `RL39` `WORKAROUND_PATCHER`: Menerapkan mitigasi konfigurasi sementara ketika patch upstream belum tersedia.
- `RL40` `FEATURE_FLAG_ISOLATOR`: Menonaktifkan fitur atau modul terdampak melalui sakelar runtime.
- `RL41` `LEGACY_SERVICE_ADAPTER`: Menyesuaikan layanan warisan yang memerlukan penyesuaian agar kompatibel dengan versi aman.

### Kelompok 08 — Container & Distro (`RL42`–`RL47`)
- `RL42` `BASE_IMAGE_MAINTAINER`: Memperbarui lapisan sistem dasar container yang membawa pustaka rentan.
- `RL43` `IMAGE_REBUILD_DISPATCHER`: Memicu pembangunan ulang berantai untuk seluruh image turunan yang terdampak.
- `RL44` `CONTAINER_SIG_VERIFIER`: Memvalidasi tanda tangan kriptografis image sebelum didorong ke harbor.
- `RL45` `IMAGE_REVOCATION_ENFORCER`: Mencabut tag dan digest image yang diketahui memuat artefak kompromi.
- `RL46` `LAYER_VULN_SCANNER`: Memindai setiap lapisan image biner terhadap basis data advisori terbaru.
- `RL47` `DISTRO_BACKPORT_PACKAGER`: Mengemas ulang patch keamanan ke format paket distribusi biner.

### Kelompok 09 — Respons Insiden (`RL48`–`RL53`)
- `RL48` `INCIDENT_COMMANDER`: Memimpin koordinasi respons insiden lintas tim dan menetapkan prioritas mitigasi.
- `RL49` `CONTAINMENT_SPECIALIST`: Mengisolasi artefak, kredensial, dan jalur distribusi yang terindikasi kompromi.
- `RL50` `FORENSIC_TIMELINE_ANALYST`: Merekonstruksi kronologi kompromi paket dari commit, build, hingga produksi.
- `RL51` `BLAST_RADIUS_MAPPER`: Memetakan seluruh layanan dan ekosistem yang terdampak oleh satu insiden.
- `RL52` `CREDENTIAL_REVOCATION_LEAD`: Mencabut token penerbit, kunci API, dan rahasia CI yang berpotensi bocor.
- `RL53` `POSTMORTEM_CHRONICLER`: Mendokumentasikan akar masalah dan pembaruan kontrol pasca-pemulihan insiden.

### Kelompok 10 — Operasi Layanan (`RL54`–`RL59`)
- `RL54` `PROD_DEPLOY_ORCHESTRATOR`: Mengatur peluncuran patch produksi secara bertahap dan aman.
- `RL55` `CANARY_GATE_OPERATOR`: Memantau metrik kesehatan canary sebelum memperluas rollout ke seluruh armada.
- `RL56` `ROLLBACK_CONTROLLER`: Mengembalikan layanan ke versi stabil terakhir saat patch memicu gangguan.
- `RL57` `TRAFFIC_SHIELD_OPERATOR`: Menerapkan aturan pembatasan atau penyaringan lalu lintas untuk meredam eksploitasi.
- `RL58` `SLA_AVAILABILITY_STEWARD`: Menjaga ketersediaan layanan dan meminimalkan downtime selama jendela patching.
- `RL59` `RUNTIME_ADMISSION_GUARD`: Menolak penjadwalan workload produksi yang memakai digest image tidak terverifikasi.

### Kelompok 11 — Observabilitas (`RL60`–`RL65`)
- `RL60` `TELEMETRY_COLLECTOR`: Mengumpulkan jejak pemakaian paket dan versi aktif dari lingkungan runtime.
- `RL61` `EXPOSURE_DASHBOARD_CURATOR`: Menyajikan metrik cakupan patch dan sisa paparan produksi secara real-time.
- `RL62` `EXPLOIT_SIGNAL_CORRELATOR`: Mengorelasikan anomali runtime dengan indikator kerentanan yang baru diumumkan.
- `RL63` `ALERT_FATIGUE_TUNER`: Menyelaraskan ambang peringatan agar tim operasi tidak tenggelam dalam derau.
- `RL64` `AUDIT_LOG_ARCHIVER`: Menyimpan log interaksi, pencabutan, dan deployment yang tidak dapat diubah untuk audit.
- `RL65` `DRIFT_DETECTION_MONITOR`: Mendeteksi ketidaksesuaian antara versi terdeklarasi dan biner yang berjalan.

### Kelompok 12 — Governance & Trust (`RL66`–`RL71`)
- `RL66` `POLICY_COMPLIANCE_AUDITOR`: Memverifikasi kepatuhan entitas terhadap kebijakan disclosure dan batas waktu patch.
- `RL67` `TRUST_SCORE_STEWARD`: Menghitung skor kepercayaan federasi berdasarkan riwayat atestasi dan respons.
- `RL68` `FEDERATION_POLICY_ARBITER`: Menyelaraskan aturan karantina, pembatasan, dan pertukaran advisori antar ekosistem.
- `RL69` `KEY_TRANSPARENCY_WATCHER`: Mengawasi log transparansi penandatanganan untuk mendeteksi penerbitan tidak sah.
- `RL70` `VENDOR_RISK_EVALUATOR`: Menilai ketahanan pemelihara hulu dan kesiapan kapasitas patch mereka.
- `RL71` `EXCEPTION_WAIVER_REVIEWER`: Mengevaluasi permohonan penundaan patch berbatas waktu dengan kontrol kompensasi.

### Kelompok 13 — Pemulihan Lintas Ekosistem (`RL72`–`RL77`)
- `RL72` `FEDERATION_SYNC_ENVOY`: Menghubungkan sinyal darurat dan status pemulihan antar tujuh ekosistem.
- `RL73` `ECOSYSTEM_RECOVERY_PLANNER`: Menyusun urutan pemulihan terpadu dari hulu sumber hingga layanan produksi.
- `RL74` `DEPENDENCY_CLEANUP_LEAD`: Mengoordinasikan penghapusan sisa versi kompromi di seluruh lockfile dan cache.
- `RL75` `RESILIENCE_DRILL_COORDINATOR`: Menguji kesiapan jalur eskalasi dan kemampuan rollback federasi.
- `RL76` `CONTINUITY_BUFFER_MANAGER`: Mengelola cadangan kapasitas patch dan jalur mirror darurat saat lonjakan insiden.
- `RL77` `FEDERATED_ATTESTATION_CONSOLIDATOR`: Menggabungkan bukti pemulihan dari ketujuh ekosistem sebelum menutup status insiden.

---

## 4. Rancangan 64 Tahap (`S01`–`S64`)

- **A (`S01`–`S08`) — Registry & Fondasi**: unit/state, registry 78 peran, 256 entitas, 7 ekosistem, vektor RNG, fixture ID/peran, skema keluaran, selftest.
- **B (`S09`–`S18`) — Dependency & Kerentanan**: graf dependency 256 node, 8 kelas kerentanan, 5 tingkat dampak, jalur transitive, kondisi disclosure, kontrol nol kerentanan, audit graf, ringkasan.
- **C (`S19`–`S28`) — Interaksi All-Pairs**: generator `65.280` pasangan berarah, protokol event, interaksi lintas peran, pembaruan state penerima, fixture pasangan kecil, verifikasi hitungan `65.280`, audit bitmap per skenario, kontrol self-pair (`0`), determinisme, ringkasan.
- **D (`S29`–`S38`) — Propagasi & Respons**: disclosure, validasi temuan, pembuatan patch, propagasi registry/mirror, verifikasi build provenance, resolver dependency, deployment produksi, rollback, downtime, benchmark khusus tiap 7 ekosistem.
- **E (`S39`–`S48`) — Kebijakan & Grid**: 8 kebijakan (`P0`–`P7`), audit biaya, generator `20.480` job, pemeriksaan jumlah job, eksekusi paralel deterministik, penulisan `20.480` CSV skenario, agregat kelas kerentanan, perbandingan 8 kebijakan, trade-off 7 ekosistem, manifest faktorial.
- **F (`S49`–`S56`) — Ensemble & Sensitivitas**: 32 sentinel, log all-pairs rinci skenario referensi, CRN `32 × 128 × 8 = 32.768`, CI95, kontras berpasangan, sensitivitas kapasitas patch, sensitivitas interoperabilitas, sensitivitas waktu respons.
- **G (`S57`–`S64`) — Atlas & Audit**: SVG per ekosistem, paparan dependency, propagasi patch, interaksi peran, perbandingan kebijakan, galeri HTML & audit XML/tautan, paritas worker `1/2/4` & run ulang, kriteria akhir & `vacuous_flags`.
