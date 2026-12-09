# Allmend (`day021b_allmend_cpp`)

Simulasi federasi sintetis **padang gembala bersama** (`S38`, skala `11e15`) dalam C++20 murni (`std::thread`, nol pustaka eksternal).

## Dimensi

- **Entitas**: `1.020` (`ENT_0000`–`ENT_1019`), `30` ekosistem × `34` entitas
- **Peran**: `330` (`22` keluarga × `15` peran)
- **Skenario**: `97.200` (`10` gangguan × `9` tekanan gembala × `5` tumbuh rumput × `4` kapasitas × `6` aturan × `9` kebijakan)
- **Pasangan berarah**: `1.039.380` per skenario (`1020 × 1019`)
- **Langkah waktu**: `630` tick (`3` siklus musim gembala–kandang sintetis)

## Perintah

```bash
make            # kompilasi build/allmend (-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off)
make selftest   # ./build/selftest (1 int main, loop_allocs == 0)
make small      # uji grid kecil (180 skenario) ke out/
make run        # full run 97.200 skenario ke ../../../outputs/day021b
make workers    # uji paritas worker 1/2/4/8
make verify     # verifikasi arsip CSV/SVG dan tulis results.json
```
