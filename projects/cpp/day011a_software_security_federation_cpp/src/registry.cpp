#include "registry.hpp"
#include "entity_catalog.hpp"
#include "rng.hpp"
#include <cstdio>

namespace fed {

static const std::array<RoleSpec, NUM_ROLES>& build_role_table() {
    static const std::array<RoleSpec, NUM_ROLES> table{{
        // Group 0: Pengembangan & Release (RL00-RL05)
        {0, 0, "RL00", "CORE_MAINTAINER", "Pengembangan & Release", "Mengelola cabang utama paket inti dan menyetujui perbaikan keamanan", 6500, 8200, 12500, 4500, 5000},
        {1, 0, "RL01", "RELEASE_MANAGER", "Pengembangan & Release", "Mengoordinasikan pemotongan versi rilis patch dan penandaan rilis darurat", 7500, 7000, 11200, 6200, 7400},
        {2, 0, "RL02", "BACKPORT_ENGINEER", "Pengembangan & Release", "Mem-porting perbaikan kerentanan ke cabang rilis lama yang masih didukung", 5500, 7600, 12000, 4000, 6000},
        {3, 0, "RL03", "API_COMPAT_REVIEWER", "Pengembangan & Release", "Memeriksa kompatibilitas ABI/API agar patch tidak mematahkan konsumen", 5000, 9400, 9600, 5200, 7200},
        {4, 0, "RL04", "CODE_OWNER_AUDITOR", "Pengembangan & Release", "Memvalidasi ulasan dua pasang mata sebelum penggabungan patch kritis", 6000, 10800, 9800, 6800, 5500},
        {5, 0, "RL05", "UPSTREAM_SYNCHRONIZER", "Pengembangan & Release", "Menyelaraskan fork dan modul saudara terhadap perbaikan upstream", 7800, 7200, 10500, 5400, 6600},
        // Group 1: Registri & Mirror (RL06-RL11)
        {6, 1, "RL06", "REGISTRY_OPERATOR", "Registri & Mirror", "Mengelola indeks paket pusat dan metadata ketersediaan versi", 8200, 7400, 5200, 10500, 7800},
        {7, 1, "RL07", "ARTIFACT_YANK_CONTROLLER", "Registri & Mirror", "Menarik atau menandai versi paket yang terbukti kompromi agar tidak terpasang baru", 7400, 8000, 4800, 12800, 6200},
        {8, 1, "RL08", "MIRROR_SYNC_COORDINATOR", "Registri & Mirror", "Menyebarkan pembaruan indeks dan pencabutan artefak ke mirror regional", 7000, 6500, 6400, 10200, 8800},
        {9, 1, "RL09", "EDGE_CACHE_PURGER", "Registri & Mirror", "Membersihkan cache CDN dan proxy artefak agar versi rentan tidak tersaji", 6400, 6200, 5000, 11800, 8400},
        {10, 1, "RL10", "NAMESPACE_GUARDIAN", "Registri & Mirror", "Memverifikasi kepemilikan namespace dan membekukan akun penerbit yang terkompromi", 7600, 9600, 4200, 12400, 4800},
        {11, 1, "RL11", "TARBALL_INTEGRITY_VERIFIER", "Registri & Mirror", "Memeriksa checksum SHA-256 dan konsistensi manifest artefak terunggah", 6200, 11400, 4600, 11000, 6000},
        // Group 2: Build & Provenance (RL12-RL17)
        {12, 2, "RL12", "CI_RUNNER_ORCHESTRATOR", "Build & Provenance", "Menjalankan pipeline build terisolasi untuk verifikasi patch dan rebuild bersih", 5400, 9200, 10400, 8400, 7600},
        {13, 2, "RL13", "REPRODUCIBLE_BUILD_VERIFIER", "Build & Provenance", "Membandingkan hasil build deterministik terhadap artefak biner yang dipublikasikan", 5800, 12200, 6200, 10600, 5800},
        {14, 2, "RL14", "PROVENANCE_ATTESTOR", "Build & Provenance", "Menerbitkan atestasi asal-usul build yang mengikat sumber, skrip, dan hasil biner", 6800, 11600, 5800, 9800, 7200},
        {15, 2, "RL15", "SBOM_GENERATOR", "Build & Provenance", "Menyusun daftar komponen perangkat lunak terstruktur untuk setiap artefak build", 8400, 9400, 5400, 7600, 7000},
        {16, 2, "RL16", "SIGNING_KEY_CUSTODIAN", "Build & Provenance", "Mengelola rotasi kunci penandatanganan dan pencabutan sertifikat build yang bocor", 6600, 10400, 4800, 12200, 5600},
        {17, 2, "RL17", "HERMETIC_SANDBOX_GATEKEEPER", "Build & Provenance", "Menahan artefak build yang gagal pemeriksaan isolasi jaringan atau dependensi", 5200, 10600, 4400, 12600, 5000},
        // Group 3: Riset Kerentanan (RL18-RL23)
        {18, 3, "RL18", "STATIC_ANALYSIS_HUNTER", "Riset Kerentanan", "Memindai pola cacat memori, injeksi, dan logika pada kode sumber paket", 10800, 9800, 6200, 5400, 4200},
        {19, 3, "RL19", "FUZZING_CAMPAIGN_LEAD", "Riset Kerentanan", "Menjalankan fuzzing terarah untuk menemukan pemicu crash dan bukti konsep", 10400, 11200, 6600, 5000, 4000},
        {20, 3, "RL20", "SUPPLY_CHAIN_ANOMALY_ANALYST", "Riset Kerentanan", "Mendeteksi skrip instalasi mencurigakan dan penyisipan kode berbahaya", 11600, 10600, 4800, 9800, 4400},
        {21, 3, "RL21", "EXPLOITABILITY_ASSESSOR", "Riset Kerentanan", "Menilai keterjangkauan eksekusi dan prasyarat eksploitasi kerentanan", 9800, 12000, 5800, 6800, 5200},
        {22, 3, "RL22", "BINARY_DIFF_RESEARCHER", "Riset Kerentanan", "Membandingkan biner sebelum dan sesudah kompromi untuk menemukan muatan tersembunyi", 9600, 11800, 5200, 8600, 4600},
        {23, 3, "RL23", "FALSE_POSITIVE_FILTER", "Riset Kerentanan", "Menyaring temuan otomatis agar tidak membanjiri jalur triase dengan alarm palsu", 8800, 12800, 4600, 6200, 5400},
        // Group 4: Disclosure & Triase (RL24-RL29)
        {24, 4, "RL24", "INTAKE_TRIAGE_ANALYST", "Disclosure & Triase", "Menerima laporan kerentanan masuk dan memverifikasi reproduktibilitas awal", 12200, 10800, 5000, 6400, 4800},
        {25, 4, "RL25", "SEVERITY_SCORER", "Disclosure & Triase", "Menghitung skor dampak komposit berdasarkan keterpaparan dan vektor serangan sintetis", 11200, 11400, 5200, 7200, 5600},
        {26, 4, "RL26", "EMBARGO_COORDINATOR", "Disclosure & Triase", "Mengatur jendela embargo terkoordinasi antara pelapor, pemelihara, dan ekosistem", 12600, 8800, 6800, 7800, 6400},
        {27, 4, "RL27", "ADVISORY_EDITOR", "Disclosure & Triase", "Menyusun advisori terstruktur berisi versi terdampak, mitigasi, dan versi aman", 12400, 9200, 6000, 7400, 7600},
        {28, 4, "RL28", "CVE_SYNTH_REGISTRAR", "Disclosure & Triase", "Menetapkan pengenal kerentanan kanonis dan memelihara status publikasi advisori", 11800, 9600, 4800, 6800, 6200},
        {29, 4, "RL29", "CROSS_VENDOR_LIAISON", "Disclosure & Triase", "Meneruskan pemberitahuan dini lintas federasi sebelum pengungkapan publik dibuka", 12800, 8400, 6400, 8200, 7800},
        // Group 5: Analisis Dependency (RL30-RL35)
        {30, 5, "RL30", "GRAPH_INDEXER", "Analisis Dependency", "Memetakan hubungan dependensi langsung dan transitif antar paket sintetis", 9200, 9800, 6200, 8600, 7400},
        {31, 5, "RL31", "TRANSITIVE_REACH_ANALYST", "Analisis Dependency", "Menghitung jalur keterjangkauan dari titik masuk aplikasi ke fungsi rentan", 8800, 11600, 7800, 9200, 7600},
        {32, 5, "RL32", "LOCKFILE_AUDITOR", "Analisis Dependency", "Memeriksa berkas pengunci versi untuk mendeteksi pin versi yang terpapar", 8400, 10400, 7400, 9600, 8200},
        {33, 5, "RL33", "SAT_RESOLVER_TUNER", "Analisis Dependency", "Mengoptimalkan resolver versi agar menemukan jalur upgrade aman tanpa konflik", 6800, 9200, 10800, 8200, 9400},
        {34, 5, "RL34", "BREAKING_CHANGE_PREDICTOR", "Analisis Dependency", "Memperkirakan risiko regresi saat menaikkan versi mayor dependensi", 6600, 10200, 8600, 7400, 9600},
        {35, 5, "RL35", "SHADOW_DEP_DETECTOR", "Analisis Dependency", "Menemukan dependensi tersembunyi atau vendored yang terlewat oleh manajer paket", 10200, 11000, 6400, 9400, 6800},
        // Group 6: Aplikasi Downstream (RL36-RL41)
        {36, 6, "RL36", "APP_PLATFORM_INTEGRATOR", "Aplikasi Downstream", "Mengintegrasikan pembaruan pustaka aman ke layanan aplikasi hilir", 6200, 7800, 9600, 6400, 11800},
        {37, 6, "RL37", "DEPENDENCY_BUMP_BOT_ADMIN", "Aplikasi Downstream", "Mengelola otomatisasi permintaan tarik pembaruan versi dependensi", 7400, 7200, 9200, 6800, 11400},
        {38, 6, "RL38", "REGRESSION_SUITE_RUNNER", "Aplikasi Downstream", "Menjalankan uji regresi dan kontrak sebelum patch dependensi diterima", 5600, 11000, 8200, 7600, 10200},
        {39, 6, "RL39", "WORKAROUND_PATCHER", "Aplikasi Downstream", "Menerapkan mitigasi konfigurasi sementara ketika patch upstream belum tersedia", 6800, 7600, 8800, 9200, 10800},
        {40, 6, "RL40", "FEATURE_FLAG_ISOLATOR", "Aplikasi Downstream", "Menonaktifkan fitur atau modul terdampak melalui sakelar runtime", 6400, 7400, 6200, 10800, 11200},
        {41, 6, "RL41", "LEGACY_SERVICE_ADAPTER", "Aplikasi Downstream", "Menyesuaikan layanan warisan yang memerlukan penyesuaian agar kompatibel dengan versi aman", 5200, 8200, 8600, 6200, 10600},
        // Group 7: Container & Distro (RL42-RL47)
        {42, 7, "RL42", "BASE_IMAGE_MAINTAINER", "Container & Distro", "Memperbarui lapisan sistem dasar container yang membawa pustaka rentan", 6800, 8400, 10400, 8800, 9800},
        {43, 7, "RL43", "IMAGE_REBUILD_DISPATCHER", "Container & Distro", "Memicu pembangunan ulang berantai untuk seluruh image turunan yang terdampak", 7200, 7800, 9800, 9200, 10600},
        {44, 7, "RL44", "CONTAINER_SIG_VERIFIER", "Container & Distro", "Memvalidasi tanda tangan kriptografis image sebelum didorong ke harbor", 6200, 11800, 5200, 11600, 8200},
        {45, 7, "RL45", "IMAGE_REVOCATION_ENFORCER", "Container & Distro", "Mencabut tag dan digest image yang diketahui memuat artefak kompromi", 7600, 8600, 4800, 12800, 7400},
        {46, 7, "RL46", "LAYER_VULN_SCANNER", "Container & Distro", "Memindai setiap lapisan image biner terhadap basis data advisori terbaru", 10400, 10800, 5600, 9600, 7200},
        {47, 7, "RL47", "DISTRO_BACKPORT_PACKAGER", "Container & Distro", "Mengemas ulang patch keamanan ke format paket distribusi biner", 6000, 8800, 11200, 7400, 9400},
        // Group 8: Respons Insiden (RL48-RL53)
        {48, 8, "RL48", "INCIDENT_COMMANDER", "Respons Insiden", "Memimpin koordinasi respons insiden lintas tim dan menetapkan prioritas mitigasi", 11200, 9000, 8600, 10400, 10200},
        {49, 8, "RL49", "CONTAINMENT_SPECIALIST", "Respons Insiden", "Mengisolasi artefak, kredensial, dan jalur distribusi yang terindikasi kompromi", 8600, 8800, 5400, 12600, 8400},
        {50, 8, "RL50", "FORENSIC_TIMELINE_ANALYST", "Respons Insiden", "Merekonstruksi kronologi kompromi paket dari commit, build, hingga produksi", 9800, 11600, 5000, 8400, 6200},
        {51, 8, "RL51", "BLAST_RADIUS_MAPPER", "Respons Insiden", "Memetakan seluruh layanan dan ekosistem yang terdampak oleh satu insiden", 10400, 10600, 6800, 9400, 8600},
        {52, 8, "RL52", "CREDENTIAL_REVOCATION_LEAD", "Respons Insiden", "Mencabut token penerbit, kunci API, dan rahasia CI yang berpotensi bocor", 8400, 9200, 4600, 12400, 6800},
        {53, 8, "RL53", "POSTMORTEM_CHRONICLER", "Respons Insiden", "Mendokumentasikan akar masalah dan pembaruan kontrol pasca-pemulihan insiden", 8800, 9800, 6200, 6800, 7600},
        // Group 9: Operasi Layanan (RL54-RL59)
        {54, 9, "RL54", "PROD_DEPLOY_ORCHESTRATOR", "Operasi Layanan", "Mengatur peluncuran patch produksi secara bertahap dan aman", 6200, 7600, 7800, 7200, 12800},
        {55, 9, "RL55", "CANARY_GATE_OPERATOR", "Operasi Layanan", "Memantau metrik kesehatan canary sebelum memperluas rollout ke seluruh armada", 6600, 10400, 6800, 8600, 11800},
        {56, 9, "RL56", "ROLLBACK_CONTROLLER", "Operasi Layanan", "Mengembalikan layanan ke versi stabil terakhir saat patch memicu gangguan", 5800, 8200, 5600, 9400, 12200},
        {57, 9, "RL57", "TRAFFIC_SHIELD_OPERATOR", "Operasi Layanan", "Menerapkan aturan pembatasan atau penyaringan lalu lintas untuk meredam eksploitasi", 6400, 7400, 4800, 11400, 10600},
        {58, 9, "RL58", "SLA_AVAILABILITY_STEWARD", "Operasi Layanan", "Menjaga ketersediaan layanan dan meminimalkan downtime selama jendela patching", 5400, 7800, 6200, 7600, 12600},
        {59, 9, "RL59", "RUNTIME_ADMISSION_GUARD", "Operasi Layanan", "Menolak penjadwalan workload produksi yang memakai digest image tidak terverifikasi", 6800, 10600, 4400, 12400, 9200},
        // Group 10: Observabilitas (RL60-RL65)
        {60, 10, "RL60", "TELEMETRY_COLLECTOR", "Observabilitas", "Mengumpulkan jejak pemakaian paket dan versi aktif dari lingkungan runtime", 10800, 9200, 5400, 7200, 8400},
        {61, 10, "RL61", "EXPOSURE_DASHBOARD_CURATOR", "Observabilitas", "Menyajikan metrik cakupan patch dan sisa paparan produksi secara real-time", 10200, 8800, 6000, 7400, 9000},
        {62, 10, "RL62", "EXPLOIT_SIGNAL_CORRELATOR", "Observabilitas", "Mengorelasikan anomali runtime dengan indikator kerentanan yang baru diumumkan", 11400, 10800, 5200, 8800, 7800},
        {63, 10, "RL63", "ALERT_FATIGUE_TUNER", "Observabilitas", "Menyelaraskan ambang peringatan agar tim operasi tidak tenggelam dalam derau", 8600, 11600, 5000, 6600, 8200},
        {64, 10, "RL64", "AUDIT_LOG_ARCHIVER", "Observabilitas", "Menyimpan log interaksi, pencabutan, dan deployment yang tidak dapat diubah untuk audit", 7800, 9800, 4800, 8200, 7600},
        {65, 10, "RL65", "DRIFT_DETECTION_MONITOR", "Observabilitas", "Mendeteksi ketidaksesuaian antara versi terdeklarasi dan biner yang berjalan", 10600, 11200, 5600, 9200, 8600},
        // Group 11: Governance & Trust (RL66-RL71)
        {66, 11, "RL66", "POLICY_COMPLIANCE_AUDITOR", "Governance & Trust", "Memverifikasi kepatuhan entitas terhadap kebijakan disclosure dan batas waktu patch", 8400, 10600, 6600, 9400, 7800},
        {67, 11, "RL67", "TRUST_SCORE_STEWARD", "Governance & Trust", "Menghitung skor kepercayaan federasi berdasarkan riwayat atestasi dan respons", 8200, 11200, 6200, 9600, 7400},
        {68, 11, "RL68", "FEDERATION_POLICY_ARBITER", "Governance & Trust", "Menyelaraskan aturan karantina, pembatasan, dan pertukaran advisori antar ekosistem", 9400, 9600, 7200, 10200, 8400},
        {69, 11, "RL69", "KEY_TRANSPARENCY_WATCHER", "Governance & Trust", "Mengawasi log transparansi penandatanganan untuk mendeteksi penerbitan tidak sah", 9800, 11800, 4800, 11200, 6400},
        {70, 11, "RL70", "VENDOR_RISK_EVALUATOR", "Governance & Trust", "Menilai ketahanan pemelihara hulu dan kesiapan kapasitas patch mereka", 8800, 10200, 7800, 8200, 7200},
        {71, 11, "RL71", "EXCEPTION_WAIVER_REVIEWER", "Governance & Trust", "Mengevaluasi permohonan penundaan patch berbatas waktu dengan kontrol kompensasi", 7600, 10400, 6400, 7800, 8800},
        // Group 12: Pemulihan Lintas Ekosistem (RL72-RL77)
        {72, 12, "RL72", "FEDERATION_SYNC_ENVOY", "Pemulihan Lintas Ekosistem", "Menghubungkan sinyal darurat dan status pemulihan antar tujuh ekosistem", 10800, 8600, 8200, 9200, 10400},
        {73, 12, "RL73", "ECOSYSTEM_RECOVERY_PLANNER", "Pemulihan Lintas Ekosistem", "Menyusun urutan pemulihan terpadu dari hulu sumber hingga layanan produksi", 9600, 9000, 9400, 8800, 11400},
        {74, 12, "RL74", "DEPENDENCY_CLEANUP_LEAD", "Pemulihan Lintas Ekosistem", "Mengoordinasikan penghapusan sisa versi kompromi di seluruh lockfile dan cache", 8400, 9400, 8600, 10400, 10800},
        {75, 12, "RL75", "RESILIENCE_DRILL_COORDINATOR", "Pemulihan Lintas Ekosistem", "Menguji kesiapan jalur eskalasi dan kemampuan rollback federasi", 8000, 9600, 8000, 8600, 11000},
        {76, 12, "RL76", "CONTINUITY_BUFFER_MANAGER", "Pemulihan Lintas Ekosistem", "Mengelola cadangan kapasitas patch dan jalur mirror darurat saat lonjakan insiden", 7800, 8400, 10200, 8200, 11200},
        {77, 12, "RL77", "FEDERATED_ATTESTATION_CONSOLIDATOR", "Pemulihan Lintas Ekosistem", "Menggabungkan bukti pemulihan dari ketujuh ekosistem sebelum menutup status insiden", 9200, 11400, 7400, 9800, 10600}
    }};
    return table;
}

static Registry build_canonical_registry() {
    Registry reg;
    reg.roles = build_role_table();
    const auto& ecos = ecosystem_specs();
    const auto& cat = entity_catalog_256();
    SplitMix64 rng(0x11A02026078ULL);
    for (int i = 0; i < NUM_ENTITIES; ++i) {
        int role_id = cat[i].role_id; // guarantees every role 0..77 used at least 3 times
        int eco_id = cat[i].ecosystem_id;
        EntitySpec es;
        es.id = i;
        es.entity_id = cat[i].entity_code;
        es.role_id = role_id;
        es.ecosystem_id = eco_id;
        es.specialization = std::string(ecos[eco_id].code) + ":" + cat[i].component_name;
        es.jobdesk = std::string(reg.roles[role_id].jobdesk) + " [" + es.specialization + "]";
        es.capacity_fp = (cat[i].base_capacity_fp + rng.next_fp_range(7200, 12800)) / 2;
        es.patch_skill_fp = fp_clamp(
            fp_mul(reg.roles[role_id].patch_w_fp, rng.next_fp_range(8500, 11500)),
            4000, 15000);
        es.trust_score_fp = rng.next_fp_range(7500, 9900);
        es.exposure_weight_fp = rng.next_fp_range(6500, 13500);
        es.response_speed_fp = rng.next_fp_range(7800, 12400);

        reg.entities[i] = std::move(es);
        reg.role_usage[role_id] += 1;
        reg.eco_counts[eco_id] += 1;
    }
    return reg;
}

const Registry& canonical_registry() {
    static const Registry reg = build_canonical_registry();
    return reg;
}

bool Registry::validate(std::string& err) const {
    if (static_cast<int>(roles.size()) != NUM_ROLES) {
        err = "role count != 78";
        return false;
    }
    if (static_cast<int>(entities.size()) != NUM_ENTITIES) {
        err = "entity count != 256";
        return false;
    }
    for (int r = 0; r < NUM_ROLES; ++r) {
        if (roles[r].id != r || role_usage[r] < 1) {
            err = "unused or misaligned role";
            return false;
        }
    }
    const auto& ecos = ecosystem_specs();
    int total_e = 0;
    for (int e = 0; e < NUM_ECOSYSTEMS; ++e) {
        if (eco_counts[e] != ecos[e].entity_count) {
            err = "ecosystem entity count mismatch";
            return false;
        }
        total_e += eco_counts[e];
    }
    if (total_e != NUM_ENTITIES) {
        err = "total ecosystem entities != 256";
        return false;
    }
    return true;
}

} // namespace fed
