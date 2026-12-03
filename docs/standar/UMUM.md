# Standar Umum 200QB

Aturan lintas jenis (`sim` dan `quant`) untuk sesi 103–200.

## Daftar Aturan

- **UMM-01** [wajib]: Setiap proyek memiliki tepat `1` fungsi tes (`selftest` untuk `sim` atau `1` fungsi tes untuk `quant`). Bukti: `docs/PENGEMBANGAN_200QB.md`. Cek: otomatis (`scripts/check_project_standard.py`).
- **UMM-02** [wajib]: Status kriteria di `results.json` dan dokumen penjelasan hanya memakai `5` nilai sah: `tercapai`, `sebagian`, `belum tercapai`, `hampa`, `belum diketahui`. Bukti: `scripts/check_docs.py`. Cek: otomatis (`scripts/check_docs.py` dan `scripts/check_project_standard.py`).
- **UMM-03** [wajib]: Kegagalan kriteria saat eksekusi proyek dilaporkan apa adanya pada `results.json` dan dokumen penjelasan, bukan menjadi alasan rollback. Bukti: `docs/REKAP_100QB.md`. Cek: manual (bandingkan keluaran runner dengan `results.json` dan dokumen penjelasan).
- **UMM-04** [wajib]: Berkas `SPEC.md` dikunci sebelum eksekusi dan hash SHA-256 (`spec_sha256` atau `spec_lock_hash`) dicatat di `results.json`. Bukti: `docs/REKAP_100QB.md`. Cek: otomatis (`scripts/check_project_standard.py`).
- **UMM-05** [wajib]: Setiap sesi membuat `1` dokumen penjelasan di `docs/project-explanations/dayNNN[sesi]_<jenis>_<slug>.md` dengan tepat `11` bagian (`## 1.` s.d. `## 11.`), minimal `10` poin landasan teori di Bagian 9, dan tautan di `docs/project-explanations/README.md`. Bukti: `docs/project-explanations/PROMPT.md`. Cek: otomatis (`scripts/check_docs.py`).
- **UMM-06** [wajib]: Jumlah berkas terlacak per proyek memenuhi batas jenis/skala (`<=60` untuk `sim` dan `quant` penuh, `<=40` untuk `quant` setengah ukuran) dan ukuran berkas terlacak non-arsip `<=1048576` byte (`1 MiB`). Bukti: `docs/REKAP_100QB.md`. Cek: otomatis (`scripts/check_project_standard.py`).
- **UMM-07** [wajib]: Nama proyek terdiri dari tepat `1` kata yang tercantum di `reference.md` lokal dan belum pernah dipakai pada `docs/`, `projects/`, atau `docs/ROADMAP.md`. Bukti: `docs/PENGEMBANGAN_200QB.md`. Cek: otomatis (`scripts/preflight.py`).
- **UMM-08** [wajib]: Seluruh commit memakai identitas `Orls967 <2410817210017@mhs.ulm.ac.id>`, format Conventional Commits bahasa Inggris, tanpa trailer `Co-Authored-By` atau nama lain, dan agen tidak menjalankan `git push`. Bukti: `docs/PENGEMBANGAN_200QB.md`. Cek: manual (`git log -n 10 --format="%an <%ae> %B"`).
- **UMM-09** [wajib]: Berkas `docs/ROADMAP.md` tidak dicentang (`- [x]`) selama sesi berlangsung. Bukti: `docs/PENGEMBANGAN_200QB.md`. Cek: manual (`git diff docs/ROADMAP.md`).
- **UMM-10** [wajib]: Penomoran tabel progres `README.md` dihitung per sesi (bukan per hari), dan `nomor_hari_sesi` konsisten dengan tanggal `TZ=Asia/Makassar date +%F` serta aturan hari/sesi. Bukti: `RULES.md`. Cek: otomatis (`scripts/preflight.py`).
- **UMM-11** [wajib]: Setiap proyek memiliki `meta.json` dengan kunci wajib `day`, `session`, `topic_no`, `type`, `language`, `topic`, `date`. Bukti: `projects/c/day014c_gongsheng_c/meta.json`. Cek: otomatis (`scripts/check_project_standard.py`).
- **UMM-12** [wajib]: Sebelum commit terakhir sesi, `pytest -q` dan `python scripts/check_docs.py` lulus dengan `0` pelanggaran. Bukti: `RULES.md`. Cek: manual (`pytest -q && python scripts/check_docs.py`).
