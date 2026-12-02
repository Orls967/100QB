# Pingheng (`day013d_pingheng_c`)

Simulasi federasi pertukaran energi dan kapasitas jaringan listrik sintetis skala `day013c × 1.25` ditulis dalam C11 murni (`libc`/`libm` + `pthreads`, tanpa C++, tanpa pustaka eksternal, tanpa jaringan).

> **Catatan**: Seluruh pembangkit, jaringan, pelaku, parameter, benchmark, dan hasil bersifat **100% sintetis** untuk studi simulasi metodologis, bukan data atau model operasi jaringan nyata, dan tidak dapat digunakan untuk perencanaan sistem tenaga.

## Skala Utama (`SPEC.md`, hash terkunci `2d1c3abd3775bc11`)
- **Entitas**: `2.700` (`ENT_0000`–`ENT_2699`)
- **Ekosistem**: `75` (`36` entitas per ekosistem)
- **Peran kanonis**: `900` (`75` keluarga × `12` peran dengan jobdesk unik)
- **Pasangan berarah per skenario**: `7.287.300` (`2.700 × 2.699`)
- **Grid faktorial**: `10` profil gangguan × `25` rezim bauran × `5` rezim harga bahan bakar × `5` kapasitas jaringan × `5` aturan kontrak × `9` kebijakan = **`281.250` skenario**
- **Langkah waktu**: `1.620`
- **Tahap**: `429` (`S001`–`S429`, 8 kelompok A–H)
- **Kriteria a priori**: `60` (`C01`–`C60`)
- **SVG**: `24.600` berkas valid + bundel `svgs_all.tar.gz`

## Membangun & Menjalankan

```bash
cd projects/c/day013d_pingheng_c
make selftest   # uji unit, bitmap 7,28M, sensitivitas pasangan, non-degenerasi, kontrol SE-floor
make small      # 225 skenario pertama -> ../../../outputs/day013d/small_scenarios.csv
make workers    # uji paritas 1, 2, 4, 8 worker pthreads
make bench      # benchmark kinerja terisolasi
make run        # full run 281.250 skenario -> ../../../outputs/day013d
```
