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

## Batas

- Maksimal `5` commit (`penuh`) atau `3` commit (`setengah`) atas nama `Orls967 <2410817210017@mhs.ulm.ac.id>` tanpa trailer lain; jangan `git push`.
- Maksimal `60` berkas terlacak (`penuh`) atau `40` berkas terlacak (`setengah`); tepat `1` fungsi tes pada proyek.
- Jangan mencentang `docs/ROADMAP.md`; perbarui penomoran `README.md` per sesi dan tulis dokumen penjelasan `11` bagian di `docs/project-explanations/`.
- Jalankan `pytest -q`, `python scripts/check_docs.py`, dan `python scripts/check_project_standard.py --kind quant --lang <bahasa> <folder-proyek>` sebelum commit terakhir.
````
