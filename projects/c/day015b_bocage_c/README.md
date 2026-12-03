# Bocage (`day015b`) — Federasi Jaringan Penyerbukan dan Rute Sarang Lebah Sintetis (C11)

Simulasi federasi jaringan penyerbukan, fenologi mekar, dan rute perpindahan sarang lebah **100% sintetis** dalam C11 murni (standar `11e`: `680` entitas, `220` peran, `20` ekosistem, `64.800` skenario, `461.720` pasangan terarah per skenario, `420` langkah, `110` tahap, `15` kriteria).

## Perintah

```bash
make            # kompilasi build/bocage
make selftest   # jalankan satu executable tes build/selftest
make small      # mode kecil (240 skenario)
make run        # full run 64.800 skenario + kompresi .gz
make workers    # uji paritas worker 1/2/4/8
make verify     # verifikasi arsip SVG & CSV sesi 015b + finalize results.json
```

## Catatan

- Spesifikasi terkunci di [SPEC.md](SPEC.md) sebelum eksekusi penuh.
- Dokumen penjelasan proyek tersedia di [day015b_sim_bocage-c.md](../../../docs/project-explanations/day015b_sim_bocage-c.md).
