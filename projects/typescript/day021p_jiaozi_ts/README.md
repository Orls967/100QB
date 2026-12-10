# Jiaozi (`day021p_jiaozi_ts`)

Simulasi federasi sintetis **mata uang lokal dan sirkulasi token komunitas** (`S46`, skala `11e15`, ukuran setara `day020a`) dalam TypeScript (`ES2022`, `NodeNext`, `strict: true`, Node.js `>= 20`, nol dependensi runtime).

## Dimensi Terkunci

- **Entitas**: `1.020` (`ENT_0000`–`ENT_1019`), `30` ekosistem × `34` entitas (`MarketTokens`, `FarmTokens`, `SchoolTokens`, `RepairTokens` + 26 komponen sintetis)
- **Peran kanonis**: `330` (`22` keluarga × `15` jenjang, setiap peran dipakai `>= 3×`)
- **Skenario**: `97.200` (`10` gangguan × `9` rezim belanja × `5` rezim kepercayaan × `4` kelas kapasitas × `6` aturan penerbitan × `9` kebijakan)
- **Pasangan berarah**: `1.039.380` per skenario (`1020 × 1019`, bitmap `Uint32Array` pra-alokasi, `loop_allocs = 0`)
- **Langkah waktu & Tahap**: `630` tick (`3` musim perdagangan sintetis) dan `165` tahap (`S001`–`S165`)

## Perintah

```bash
npm ci          # pasang tepat devDependencies (typescript 5.8.2, @types/node 22.13.10)
make            # npm run build (tsc)
make selftest   # npm test (1 test() node:test)
make small      # grid uji 180 skenario ke out/
make run        # full run 97.200 skenario ke ../../../outputs/day021p
make workers    # uji paritas worker 1/2/4/8
make verify     # bundel SVG, verifikasi arsip CSV/SVG, cek --no-opt, tulis results.json
```

> **Lingkup Sintetis**: Seluruh entitas, parameter, distribusi, kebijakan, dan hasil bersifat sintetis dan bukan data keuangan, mata uang, kripto, atau panduan moneter dunia nyata.
