# Flaws — 100QB

Dokumen ini adalah buku catatan audit berkelanjutan untuk kekurangan yang terbukti ada pada kode, notebook, konfigurasi, struktur berkas, atau dokumentasi proyek. Baca aturan di bagian awal sebelum menambahkan atau memperbarui temuan.

## Aturan penggunaan dan audit

### Sebelum memulai audit

1. Baca seluruh `flaws.md`, lalu baca aturan repositori yang berlaku seperti `AGENTS.md`, `README.md`, `ROADMAP`, dan `CHANGELOG` jika tersedia. Jangan menganggap catatan lama sebagai pengganti pemeriksaan ulang.
2. Tentukan cakupan berdasarkan daftar sesi dan berkas yang benar-benar ada. Cocokkan notebook, kode proyek, penjelasan, konfigurasi, serta keluaran yang diharapkan; jangan menebak bahwa satu folder mewakili seluruh sesi.
3. Kenali sesi yang sedang berjalan dari penanda status atau konteks kerja yang jelas. Lewati sesi aktif sepenuhnya: jangan audit isi kode, notebook, atau data di dalamnya. Catat nama sesi, bukti status yang terlihat, dan alasan sesi dilewati. Jangan menyebut sesi selesai hanya karena tidak tercatat di `CHANGELOG`.
4. Lakukan pemeriksaan secara statis. Baca seluruh kode dan isi notebook tanpa menjalankannya, lalu periksa dokumentasi, konfigurasi, nama/path berkas, tautan relatif, serta konsistensi antarimplementasi. Jangan menjalankan tes, build, benchmark, atau notebook kecuali diminta secara eksplisit.
5. Catat cakupan yang diperiksa dan yang dikecualikan. Istilah “audit penuh” hanya berlaku untuk semua artefak yang tercantum dalam cakupan audit; jangan menyiratkan bahwa hal yang dilewati atau tidak diperiksa juga sudah diverifikasi.

### Hal yang wajib diperiksa

- **Kebenaran kode:** alur perhitungan, formula, tipe/nilai batas, validasi input, penanganan galat, nilai kosong/NaN, determinisme, paralelisme, resource, dan path saat program dijalankan dari lokasi yang berbeda.
- **Notebook:** seluruh sel kode dan Markdown, urutan alur, klaim yang tidak sesuai kode, output tersimpan yang berpotensi basi, serta asumsi yang tidak dinyatakan. Pemeriksaan tidak berarti notebook dijalankan.
- **Konsistensi sesi:** perbedaan yang tidak disengaja di antara port bahasa, spesifikasi, parameter, contoh, hasil, dan nama berkas. Jangan menganggap pengulangan implementasi antarbahasa sebagai duplikasi yang harus dihapus jika memang bagian dari tujuan belajar.
- **Dokumentasi:** klaim teknis, versi runtime dan dependensi, instruksi, nama keluaran, tautan relatif, serta kesesuaian dokumentasi dengan kode saat ini.
- **Kelengkapan struktur:** berkas yang diwajibkan oleh indeks, dokumentasi, konfigurasi, atau pola sesi yang sudah ditetapkan. Nyatakan dasar ekspektasi sebelum menandai berkas sebagai hilang.
- **Kerapian dan pengulangan:** duplikasi materi atau studi kasus hanya dicatat bila tidak disengaja dan menyebabkan kebingungan atau pemeliharaan ganda. Berikan saran untuk membuat contoh/studi kasus unik atau menghubungkan ke sumber kanonis; jangan menghapus pengulangan yang memang diperlukan untuk perbandingan.

Jangan masukkan dugaan, selera format pribadi, atau komentar umum seperti “bisa dirapikan” sebagai flaw. Setiap temuan harus punya lokasi dan bukti yang bisa diperiksa, kondisi yang memunculkannya, dampaknya, serta saran perbaikan yang cukup umum agar tidak mengunci satu implementasi tertentu.

### Format dan siklus hidup temuan

- Gunakan ID stabil berurutan (`F-001`, `F-002`, ...). Pertahankan ID setelah temuan selesai.
- Gunakan status `[ ] OPEN` untuk temuan belum selesai dan `[x] SOLVED — YYYY-MM-DD` untuk temuan yang sudah diperbaiki serta diperiksa ulang secara statis.
- Jangan menghapus temuan yang sudah solved. Pertahankan deskripsi masalah awal dan tambahkan ringkasan perubahan serta bukti pemeriksaan pada bagian penyelesaian.
- Jangan tandai solved hanya karena dokumentasi sudah diperbarui bila cacat kodenya masih ada. Jika sebagian saja selesai, jelaskan sisa masalah dan pertahankan status OPEN atau pecah menjadi temuan terpisah yang jelas.
- Gabungkan temuan yang sama lintas bahasa di satu ID dan cantumkan semua lokasi terdampak. Pisahkan hanya jika penyebab atau perbaikannya memang berbeda. Sebelum menambahkan temuan, cari ID dan deskripsi lama agar tidak membuat duplikat.
- Prioritas: **P1** berdampak besar pada hasil/data atau penggunaan utama; **P2** menghasilkan perilaku salah pada kondisi tertentu atau dokumentasi yang menyesatkan secara material; **P3** berdampak kecil tetapi tetap konkret dan layak diperbaiki.
- Untuk setiap temuan tulis: judul, status, prioritas, kategori, cakupan/lokasi, bukti dan kondisi, dampak, serta saran perbaikan. Saat solved, tambahkan tanggal dan berkas/perubahan yang menyelesaikannya.
- Perbaiki masalah yang termasuk dalam instruksi audit jika perbaikannya jelas dan aman. Jika perbaikan memerlukan keputusan desain, cakupan luas, atau verifikasi yang tidak diizinkan (misalnya tes), catat saran dan biarkan OPEN. Jangan mengubah berkas lokal lain yang tidak terkait.

### Template temuan baru

```markdown
### [ ] OPEN — F-XXX: Judul singkat

- **Prioritas / kategori:** P2 · kode / notebook / dokumentasi / struktur
- **Cakupan:** `path/ke/berkas`
- **Bukti dan kondisi:** Jelaskan bagian yang dapat diperiksa dan kondisi pemicunya.
- **Dampak:** Jelaskan akibat nyata bagi hasil, pengguna, atau pemeliharaan.
- **Saran perbaikan:** Berikan arah perbaikan umum tanpa mengarang bahwa perubahan sudah dilakukan.
- **Penyelesaian:** Belum.
```

## Snapshot audit awal — Hari 1

- **Tanggal:** 2026-11-30 (WITA).
- **Cakupan:** sesi `day001a`–`day001i`; notebook hari 1, helper Python bersama, enam implementasi proyek bahasa, dokumen penjelasan, metadata/config yang relevan, serta aset/keluaran yang diharapkan.
- **Metode:** pemeriksaan statis. Tidak menjalankan tes, build, benchmark, atau notebook.
- **Kelengkapan:** seluruh berkas hari 1 yang diharapkan berdasarkan struktur dan referensi sesi ditemukan. Pemeriksaan tautan relatif pada 16 berkas Markdown yang masuk cakupan tidak menemukan tautan rusak.
- **Sesi dilewati:** `day011c`, karena ditandai sedang berjalan pada konteks kerja saat audit dimulai. Sesi ini berada di luar cakupan hari 1 dan isi kodenya tidak diaudit. Sesudahnya, riwayat repo mencatat dokumentasi dan changelog `day011c`; statusnya tetap harus diperiksa ulang sebelum audit lintas hari berikutnya.
- **Perubahan selama audit:** temuan yang dapat diperbaiki secara lokal dan jelas telah dibetulkan, lalu dicatat sebagai solved di bawah. Tidak ada tes yang dijalankan; status solved di sini berarti perubahan dan konsistensinya diperiksa secara statis.

## Temuan terselesaikan

### [x] SOLVED — 2026-11-30 — F-001: Interval `mc_summary` bukan interval kepercayaan untuk mean

- **Prioritas / kategori:** P2 · kode dan dokumentasi
- **Cakupan:** `src/qb100/simulation.py`, penjelasan `day001b`.
- **Masalah awal:** `ci_low` dan `ci_high` berisi kuantil empiris sampel, padahal nama dan dokumentasi menyebut interval kepercayaan untuk mean. Kedua jenis interval menjawab pertanyaan statistik yang berbeda.
- **Dampak:** pemanggil dapat menafsirkan interval distribusi sampel sebagai ketidakpastian estimasi mean.
- **Perbaikan:** fungsi kini menghasilkan interval normal-approximation untuk mean dari standard error dan tingkat `ci` yang divalidasi; dokumentasi menjelaskan pendekatan tersebut.
- **Penyelesaian:** implementasi dan deskripsinya diperiksa statis; tes tidak dijalankan.

### [x] SOLVED — 2026-11-30 — F-002: Perubahan harga dapat mengisi nilai kosong secara implisit

- **Prioritas / kategori:** P2 · kode dan data
- **Cakupan:** `src/qb100/finance.py`, fungsi `simple_returns`.
- **Masalah awal:** `pct_change()` tanpa kebijakan pengisian eksplisit dapat meneruskan nilai sebelumnya untuk observasi yang kosong pada versi pandas tertentu, sehingga menghasilkan return nol yang tidak berasal dari dua harga berurutan yang valid.
- **Dampak:** seri return dapat menyembunyikan data hilang dan memengaruhi analisis lanjutan.
- **Perbaikan:** return kini dihitung dari harga saat ini dibagi harga sebelumnya melalui `shift`, sehingga nilai kosong tetap terlihat.
- **Penyelesaian:** rumus dan docstring diperiksa statis; tes tidak dijalankan.

### [x] SOLVED — 2026-11-30 — F-003: Control variate tidak menangani varians kontrol nol

- **Prioritas / kategori:** P2 · kode dan penanganan galat
- **Cakupan:** `src/qb100/options.py`, fungsi `price_asian_control_variate`.
- **Masalah awal:** koefisien kontrol membagi dengan jumlah kuadrat deviasi kontrol tanpa memeriksa penyebut nol.
- **Dampak:** input yang menghasilkan kontrol konstan dapat memberi pembagian tak terdefinisi atau nilai non-finite.
- **Perbaikan:** penyebut diperiksa dan fungsi memberi `ValueError` yang eksplisit bila varians kontrol nol.
- **Penyelesaian:** cabang validasi dan pesan galat diperiksa statis; tes tidak dijalankan.

### [x] SOLVED — 2026-11-30 — F-004: Fallback pencarian root repositori Rust salah tingkat

- **Prioritas / kategori:** P2 · path dan portabilitas
- **Cakupan:** `projects/rust/day001d_asian_options/src/main.rs`, `find_repo_root`.
- **Masalah awal:** fallback berbasis parent manifest berhenti di `projects/`, bukan root repositori, sehingga pencarian aset/keluaran dapat gagal ketika pencarian dari direktori kerja tidak berhasil.
- **Perbaikan:** fallback kini mencari ancestor manifest yang memiliki `src/qb100` sebagai penanda root dan memberi galat jika tidak ditemukan.
- **Penyelesaian:** alur pencarian diperiksa statis; program tidak dijalankan.

### [x] SOLVED — 2026-11-30 — F-005: Klaim metode `day001b` tidak sesuai isi notebook

- **Prioritas / kategori:** P2 · notebook dan dokumentasi
- **Cakupan:** `days/day001b_sim_estimasi-dengan-monte-carlo.ipynb`, `docs/project-explanations/day001b_sim_estimasi-dengan-monte-carlo.md`.
- **Masalah awal:** narasi menyebut sampel pada seluruh persegi `[-1,1]^2` dan regresi log-log/slope empiris, sedangkan notebook menggunakan kuadran `[0,1]^2` serta hanya satu galat untuk tiap ukuran sampel.
- **Dampak:** pembaca mendapat gambaran yang salah tentang sampler dan tingkat bukti empiris yang ditunjukkan grafik.
- **Perbaikan:** uraian, teori, dan keterangan grafik disesuaikan dengan kuadran pertama dan menyatakan bahwa garis galat hanya ilustrasi, bukan estimasi slope.
- **Penyelesaian:** klaim dibandingkan dengan sel notebook secara statis; notebook tidak dijalankan.

### [x] SOLVED — 2026-11-30 — F-006: Penjelasan Rust `day001d` menyebut dependensi dan strategi seed yang tidak dipakai

- **Prioritas / kategori:** P2 · dokumentasi
- **Cakupan:** `docs/project-explanations/day001d_quant_asian-options.md`.
- **Masalah awal:** dokumen menyebut `statrs` dan seed per path, sedangkan kode memakai fungsi `erf_approx` lokal dan RNG yang seed-nya diturunkan per chunk tetap.
- **Dampak:** pembaca tidak dapat mereproduksi atau memahami implementasi yang sebenarnya.
- **Perbaikan:** uraian dependensi, fungsi distribusi normal, dan strategi seed diselaraskan dengan source serta `Cargo.toml`.
- **Penyelesaian:** dokumen dicocokkan dengan konfigurasi dan kode secara statis.

### [x] SOLVED — 2026-11-30 — F-007: Versi Go dan daftar dependensi `day001e` tidak akurat

- **Prioritas / kategori:** P2 · dokumentasi dan konfigurasi
- **Cakupan:** `projects/go/day001e_asian_options/README.md`, `docs/project-explanations/day001e_quant_asian-options.md`.
- **Masalah awal:** dokumen menyebut Go 1.22+ dan tanpa dependensi pihak ketiga, sementara `go.mod` menyatakan Go 1.24.0 dan menggunakan `gonum.org/v1/plot`.
- **Dampak:** pengguna dapat memakai versi runtime yang tidak sesuai atau mengira proyek tidak memerlukan dependensi tambahan.
- **Perbaikan:** dokumentasi diperbarui mengikuti `go.mod` dan dependensi plotting.
- **Penyelesaian:** pernyataan dicocokkan dengan manifest secara statis; build tidak dijalankan.

### [x] SOLVED — 2026-11-30 — F-008: Dokumentasi return `day001a` mengabaikan mata uang lokal

- **Prioritas / kategori:** P2 · notebook dan dokumentasi
- **Cakupan:** `days/day001a_quant_return-harian-kumulatif.ipynb`, `docs/project-explanations/day001a_quant_return-harian-kumulatif.md`.
- **Masalah awal:** return harga lokal berpotensi dibaca sebagai total return dalam mata uang dasar investor, padahal konversi FX tidak dilakukan.
- **Dampak:** perbandingan aset lintas mata uang dapat salah ditafsirkan.
- **Perbaikan:** notebook dan penjelasan menyatakan mata uang lokal serta kebutuhan konversi FX untuk menghitung return dalam mata uang dasar investor.
- **Penyelesaian:** uraian dan asumsi diperiksa statis; notebook tidak dijalankan.

## Temuan terbuka

### [ ] OPEN — F-009: Harga opsi Asia geometrik tidak menangani varians nol

- **Prioritas / kategori:** P2 · kode numerik dan konsistensi lintas bahasa
- **Cakupan:** `src/qb100/options.py`; `projects/rust/day001d_asian_options/src/lib.rs`; `projects/go/day001e_asian_options/options/options.go`; `projects/typescript/day001f_asian_options/src/core.ts`; `projects/cpp/day001g_asian_options/src/options.cpp`; `projects/c/day001h_asian_options/src/options.c`; `projects/ruby/day001i_asian_options/lib/asian_options/black_scholes.rb`.
- **Bukti dan kondisi:** rumus menghitung `d1` dengan membagi terhadap simpangan baku log rata-rata geometrik. Simpangan baku itu nol ketika volatilitas `sigma` atau waktu jatuh tempo `T` nol; fungsi-fungsi tersebut tidak memiliki cabang deterministik bersama untuk kondisi itu.
- **Dampak:** hasil dapat menjadi NaN/non-finite atau terjadi pembagian nol, padahal payoff deterministik masih dapat dihitung.
- **Saran perbaikan:** validasi domain input secara konsisten dan tangani kasus varians nol dengan nilai payoff deterministik yang didiskonto; samakan perilaku serta pesan galat semua port.
- **Penyelesaian:** belum. Perbaikan lintas tujuh implementasi perlu perubahan dan verifikasi tersendiri.

### [ ] OPEN — F-010: Bump Delta menerima ukuran bump yang membuat harga bawah tidak valid

- **Prioritas / kategori:** P2 · validasi input dan konsistensi lintas bahasa
- **Cakupan:** `src/qb100/options.py`; `projects/rust/day001d_asian_options/src/lib.rs`; `projects/go/day001e_asian_options/options/options.go`; `projects/typescript/day001f_asian_options/src/options.ts`; `projects/cpp/day001g_asian_options/src/options.cpp`; `projects/c/day001h_asian_options/src/options.c`; `projects/ruby/day001i_asian_options/lib/asian_options/greeks.rb`.
- **Bukti dan kondisi:** pemeriksaan saat ini umumnya hanya menolak `h_rel <= 0` (Python bahkan langsung menghitung bump). Untuk `h_rel == 1`, harga bawah menjadi nol; untuk `h_rel > 1`, harga bawah negatif. Nilai non-finite juga tidak ditolak secara seragam.
- **Dampak:** central difference dapat menghitung Delta dari harga aset bawah yang tidak valid untuk model ini, sehingga hasilnya tidak bermakna.
- **Saran perbaikan:** validasi bump sebagai bilangan finite dengan `0 < h_rel < 1`, lalu gunakan aturan dan pesan galat yang sama di semua implementasi.
- **Penyelesaian:** belum. Perubahan harus diterapkan konsisten ke semua port dan diverifikasi pada pekerjaan terpisah.

## Catatan batasan metode

- Grafik galat `day001b` memakai satu realisasi untuk tiap ukuran sampel, jadi tidak cukup untuk mengukur slope konvergensi empiris secara statistik. Dokumentasinya kini menyebut grafik tersebut ilustratif. Jika sesi ini kelak mengklaim telah mengestimasi slope, gunakan beberapa replikasi independen per ukuran sampel dan laporkan ringkasan galatnya.
