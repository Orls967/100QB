# Cloaca (`day020c_cloaca_c`)

Simulasi federasi sanitasi permukiman informal sintetis skala `11e15` dalam C11 murni (POSIX `pthread`, hanya libc).

## Skala Terkunci (`11e15`)

- **Entitas:** `1.020` (`ENT_0000`–`ENT_1019`)
- **Peran kanonis:** `330` (`22` keluarga × `15` peran)
- **Ekosistem:** `30` (`34` entitas per ekosistem, `10` klaster)
- **Skenario:** `97.200` (`10 × 9 × 5 × 4 × 6 × 9`)
- **Pasangan berarah per skenario:** `1.039.380` (`1020 × 1019`)
- **Langkah waktu:** `630` tick (`3` siklus hujan–kemarau × `210` tick)
- **Tahap:** `165` (`S001`–`S165`)

## Perintah Utama

```bash
make
make selftest
make small
make run
make workers
make verify
```

> **Lingkup Sintetis:** Seluruh entitas, distribusi, parameter, dan keluaran adalah model sintetis, bukan data sanitasi, hidrologi, atau kesehatan masyarakat dunia nyata.
