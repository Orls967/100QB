# Template Prompt Sesi Kuantitatif (Quant) 200QB

Salin seluruh kerangka ini untuk setiap prompt sesi `quant` dan isi nilai di dalam `<...>`.

````markdown
## KARTU STANDAR

jenis: quant
bahasa: <rust|go|python|ruby|cpp|typescript>
kode_konsep: <Q01..Q50>
nama_proyek: <satu_kata_dari_reference_md>
skala: <penuh|setengah>
jumlah_kriteria: <14|10>
maks_commit: <5|3>
maks_berkas_terlacak: <60|40>
jumlah_tes: 1
versi_standar: <hash_gabungan_STANDAR_lock>
tanggal_wita: <YYYY-MM-DD>
nomor_hari_sesi: <dayNNNx>

## Langkah 0: Gerbang Praflight (Wajib Sebelum Perubahan Apa Pun)

Jalankan perintah berikut sebelum membuat atau mengubah berkas apa pun:

```bash
.venv/bin/python scripts/preflight.py --prompt <path-berkas-prompt>
```

Jika perintah keluar dengan kode selain `0` atau mencetak `GAGAL PRAFLIGHT`, hentikan pekerjaan segera, pastikan `scripts/rollback.py` telah mengembalikan repo ke baseline, dan laporkan daftar pelanggaran tanpa melanjutkan tugas.

## Tugas

Ikuti standar `<hash_gabungan_STANDAR_lock>` (`docs/standar/UMUM.md`, `docs/standar/QUANT.md`, dan berkas `docs/standar/BAHASA_<BAHASA>.md` terkait).
Bangun proyek kuantitatif di `projects/<bahasa>/<nomor_hari_sesi>_<nama_proyek>/` untuk konsep `<kode_konsep>` dengan jangkar eksak/independen, replikasi Monte Carlo dengan varians nyata dan lantai `SE`, ambang terkoreksi multiplisitas, kontrol negatif plasebo, serta `1` bagian unik dengan syarat gagal tertulis di `SPEC.md` sebelum eksekusi.

## Kriteria

Tepat `14` kriteria (skala `penuh`) atau `10` kriteria (skala `setengah`) pada `outputs/<nomor_hari_sesi>/results.json` lengkap dengan `criteria_summary`.
Gunakan hanya `5` status sah (`tercapai`, `sebagian`, `belum tercapai`, `hampa`, `belum diketahui`) dan laporkan kegagalan apa adanya.
Kunci wajib `results.json` (`QNT-09` + `QNT-17`): `project`, `seed`, `workers`, `tests_count`, `run_completed_without_errors`, `spec_sha256`, `grid_checksum_fnv1a`, `anchors`, `hypotheses`, `criteria_summary`, `criteria`, `runtime`, `vacuous_flags`, `logic_lines_total`, `logic_lines_catalog`, `logic_lines_non_catalog`, `theory_items_total`, `theory_items_unique`, `data_source` (`synthetic`/`snapshot`); `null` hanya dengan alasan di `null_reasons`.
Setiap entri `criteria` memuat `id`, `status`, `measured`, `threshold`; entri jangkar menambah `kind: "anchor"`, `anchor_value`, `estimate`, `abs_error`, `tolerance`, `method`; entri stokastik mencatat `se`, `se_floor`, `t_stat`, `cohen_d`. Data snapshot menambah `data_snapshot_path` dan `data_snapshot_sha256`.

## Pelajaran Day 18 (wajib)

- `QNT-11`: status dihitung `1` fungsi evaluasi dari nilai terukur vs ambang `SPEC.md`; tanpa string status tetap.
- `QNT-12`: `results.json` hanya ditulis program proyek; `criteria_summary`, `README.md`, dokumen, dan `CHANGELOG` mengikuti isi `criteria` persis.
- `QNT-13`: jangkar menyimpan `anchor_value`, `estimate`, `abs_error`, `tolerance`, `method`; status dari `abs_error <= tolerance`.
- `QNT-14`: uji `hampa` di kode (`se < se_floor`, `|t_stat| > 1e3`, `|cohen_d| > 50`), pemicu dicatat di `vacuous_flags`.
- `QNT-15`: laporkan `logic_lines_total`/`catalog`/`non_catalog` (katalog statis bukan logika) dan `theory_items_total == theory_items_unique`.
- `QNT-16`: data nyata hanya snapshot lokal terlacak (SHA-256, rentang tanggal, sumber di `SPEC.md`, `.gz` bila `> 1 MiB`, tanpa jaringan); data sintetis ditandai dengan `seed` tetap.
- `QNT-17`: skema `results.json` lengkap seperti bagian Kriteria; pemeriksa `scripts/check_project_standard.py --kind quant` wajib `0` pelanggaran.

## Batas

- Maksimal `5` commit (`penuh`) atau `3` commit (`setengah`) atas nama `Orls967 <2410817210017@mhs.ulm.ac.id>` tanpa trailer lain; jangan `git push`.
- Maksimal `60` berkas terlacak (`penuh`) atau `40` berkas terlacak (`setengah`); tepat `1` fungsi tes pada proyek.
- Jangan mencentang `docs/ROADMAP.md`; perbarui penomoran `README.md` per sesi dan tulis dokumen penjelasan `11` bagian di `docs/project-explanations/`.
- Jalankan `pytest -q`, `python scripts/check_docs.py`, dan `python scripts/check_project_standard.py --kind quant --lang <bahasa> <folder-proyek>` sebelum commit terakhir.
````
