# Zunft (`day018e_zunft_cpp`, Konsep S23)

Simulasi federasi restorasi warisan budaya dan guild pengrajin sintetis skala `11e15` dalam C++20 murni (tanpa dependensi eksternal).

## Perintah Build & Uji
- `make` — membangun biner `build/zunft`
- `make selftest` — membangun dan menjalankan `build/selftest` (1 `int main`, audit `loop_allocs == 0`)
- `make small` — menjalankan mode `small` (`270` skenario)
- `make run` — menjalankan `97.200` skenario, `49.200` SVG, `165` tahap (`792.645` entri manifest)
- `make workers` — menguji paritas worker `1/2/4/8`
- `make verify` — memverifikasi bundel SVG & arsip CSV (`018e`)
