# UrbanFloodAtlas (day010b) — Atlas Genangan Perkotaan Kota Arunika

Proyek simulasi hidrologi perkotaan konseptual berbasis imbangan volume air pada kota sintetis **Kota Arunika** (kisi 4×4 sub-DAS, 4 distrik, 4 topologi DAG, 8 profil hujan berpasangan total-sama, 4 tutupan lahan, 8 kondisi gangguan drainase, dan 5 kebijakan infrastruktur hijau beranggaran setara) dalam **Ruby murni (stdlib saja)**.

## Cara Menjalankan

```bash
cd projects/ruby/day010b_urban_flood_atlas_ruby

# 1. Uji diri tunggal (selftest)
rake selftest

# 2. Uji asap cepat (output terisolasi di out_small/ & tmp/)
SCALE=small rake run

# 3. Eksekusi penuh (64 tahap, 5.120 skenario, >=700 SVG)
rake run WORKERS=4

# 4. Periksa garis efektif Ruby [2500, 4500]
rake lines

# 5. Periksa paritas paralel Process.fork (1 vs 2 vs 4 pekerja)
ruby -w -Ilib bin/urban_flood_atlas workers 1
ruby -w -Ilib bin/urban_flood_atlas workers 2
ruby -w -Ilib bin/urban_flood_atlas workers 4
```

## Ruang Lingkup Ilmiah

Kota Arunika adalah kota sintetis buatan (`N = 16` sub-DAS × 25 ha) tanpa klaim atau kalibrasi terhadap data kota nyata mana pun. Dokumentasi lengkap dan evaluasi a-priori tersedia di [`docs/project-explanations/day010b_sim_urban-flood-atlas-ruby.md`](../../../docs/project-explanations/day010b_sim_urban-flood-atlas-ruby.md).
