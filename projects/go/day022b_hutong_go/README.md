# Hutong (`day022b_hutong_go`)

Simulasi federasi sintetis **keselamatan kebakaran kota padat** (`S47`, skala `11e15`, ukuran setara `day020a`) dalam Go `1.22+` (*standard library* murni, nol dependensi eksternal).

## Dimensi Terkunci

- **Entitas**: `1.020` (`ENT_0000`–`ENT_1019`), `30` ekosistem × `34` entitas (`OldAlleys`, `TimberRows`, `MarketLanes`, `CourtyardHomes` + 26 komponen sintetis)
- **Peran kanonis**: `330` (`22` keluarga × `15` jenjang, setiap peran dipakai `>= 3×`)
- **Skenario**: `97.200` (`10` gangguan × `9` rezim penyulutan × `5` rezim angin × `4` kelas kapasitas × `6` aturan pengiriman × `9` kebijakan)
- **Pasangan berarah**: `1.039.380` per skenario (`1020 × 1019`, bitmap `[]uint64` pra-alokasi, `loop_allocs = 0`)
- **Langkah waktu & Tahap**: `630` tick (`3` musim kebakaran sintetis) dan `165` tahap (`S001`–`S165`)

## Perintah

```bash
make            # go build -o build/hutong ./cmd/hutong
make selftest   # go test ./... (1 TestSelftest)
make small      # grid uji 180 skenario ke out/
make run        # full run 97.200 skenario ke ../../../outputs/day022b
make workers    # uji paritas worker 1/2/4/8
make verify     # bundel SVG, verifikasi arsip CSV/SVG, tulis results.json
```

> **Lingkup Sintetis**: Seluruh entitas, parameter, distribusi, kebijakan, dan hasil bersifat sintetis dan bukan data kebakaran atau panduan keselamatan dunia nyata.
