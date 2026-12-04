# Template Prompt Sesi Simulasi (Sim) 200QB

Salin seluruh kerangka ini untuk setiap prompt sesi `sim` dan isi nilai di dalam `<...>`.

````markdown
## KARTU STANDAR

jenis: sim
bahasa: <c|cpp>
kode_konsep: <S01..S48>
nama_proyek: <satu_kata_dari_reference_md>
skala: <11e|11e15>
jumlah_kriteria: 15
maks_commit: <10 untuk 11e, 15 untuk 11e15>
maks_berkas_terlacak: 60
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

Ikuti standar `<hash_gabungan_STANDAR_lock>` (`docs/standar/UMUM.md`, `docs/standar/SIM.md` khususnya `SIM-01`–`SIM-15` termasuk `SIM-11`, `SIM-12`, `SIM-13`, `SIM-14`, `SIM-15`, dan `docs/standar/BAHASA_C.md` atau `docs/standar/BAHASA_CPP.md`).
Bangun proyek simulasi (`c` atau `cpp`) di `projects/<bahasa>/<nomor_hari_sesi>_<nama_proyek>_<bahasa>/` untuk konsep `<kode_konsep>` dengan skala terkunci `<skala>` (`11e`: `680` entitas, `220` peran, `20` ekosistem, `64800` skenario, `461720` pasangan terarah, `420` langkah, `110` tahap; `11e15`: `1020` entitas, `330` peran, `30` ekosistem, `97200` skenario, `1039380` pasangan terarah, `630` langkah, `165` tahap).
Kunci `SPEC.md` dan catat `spec_lock_hash` sebelum eksekusi penuh.
Pastikan `outputs/<nomor_hari_sesi>/results.json` mencatat `det_csv_fnv1a`, `run1_hash`, `run2_hash`, `small_csv_fnv1a` (dan `run_hash_definition` bila `run1_hash != det_csv_fnv1a`), serta `.gitignore` mengecualikan keluaran mentah (`scenarios_all.csv`, `traces/trace_all_*.csv`, dan `svgs/*.svg` di luar `24` sampel terlacak).

## Kriteria

Tepat `15` kriteria (`C01`–`C15`) sesuai `docs/standar/SIM.md` dan `outputs/<nomor_hari_sesi>/results.json`.
Gunakan hanya `5` status sah (`tercapai`, `sebagian`, `belum tercapai`, `hampa`, `belum diketahui`) dan laporkan kegagalan apa adanya.

## Batas

- Maksimal `10` commit atas nama `Orls967 <2410817210017@mhs.ulm.ac.id>` tanpa trailer lain; jangan `git push`.
- Maksimal `60` berkas terlacak pada folder proyek; tepat `1` executable `selftest` di `tests/selftest.c` (atau `tests/selftest.cpp`).
- Jangan mencentang `docs/ROADMAP.md`; perbarui penomoran `README.md` per sesi dan tulis dokumen penjelasan `11` bagian di `docs/project-explanations/`.
- Jalankan `pytest -q`, `python scripts/check_docs.py`, dan `python scripts/check_project_standard.py --kind sim --lang <c|cpp> <folder-proyek>` sebelum commit terakhir.
````
