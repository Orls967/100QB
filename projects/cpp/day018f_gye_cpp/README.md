# Gye (`day018f_gye_cpp`, Concept S24)

Synthetic C++20 simulation of a **mutual farmer crop insurance pool federation** (`Gye`) at scale `11e15`:
- `1,020` entities (`ENT_0000`–`ENT_1019`), `330` canonical roles (`22 × 15`), `30` ecosystems (`34` entities each)
- `97,200` scenarios (`10 × 9 × 5 × 4 × 6 × 9`), `630` ticks (3 synthetic growing seasons), `165` stages (`S001`–`S165`)
- `1,039,380` directed entity pairs per scenario (`missing_pairs == 0`, `self_pairs == 0`, `loop_allocs == 0`)

## Build & Run
```bash
make
make selftest
make small
make run
make workers
make verify
```
