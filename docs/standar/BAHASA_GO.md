# Standar Bahasa Go 200QB

Standar proyek Go (`go 1.22`+) untuk sesi 103–200.

## Daftar Aturan

- **GO-01** [wajib]: Tata letak folder proyek Go memuat `go.mod`, `SPEC.md`, `meta.json`, `README.md`, `.gitignore`, `cmd/`, `internal/`, dan `selftest_test.go`. Bukti: `projects/go/day014e_realized_variance_noise/go.mod`. Cek: otomatis (`scripts/check_project_standard.py`).
- **GO-02** [wajib]: Berkas `go.mod` hanya memakai standard library (`0` baris `require` eksternal) dengan versi minimal `go 1.22`. Bukti: `projects/go/day014e_realized_variance_noise/go.mod`. Cek: manual (`cat go.mod`).
- **GO-03** [wajib]: Perintah build, lint, dan tes persis adalah `go test ./...`, `go vet ./...`, dan `go run ./cmd/...`. Bukti: `projects/go/day014e_realized_variance_noise/selftest_test.go`. Cek: manual (`go test ./... && go vet ./...`).
- **GO-04** [wajib]: Proyek Go hanya memiliki tepat `1` fungsi tes (`func Test...(t *testing.T)`) di `selftest_test.go` dan `0` berkas `*_test.go` lainnya. Bukti: `projects/go/day014e_realized_variance_noise/selftest_test.go`. Cek: otomatis (`scripts/check_project_standard.py`).
- **GO-05** [wajib]: PRNG deterministik memakai `SplitMix64` sebagai seeder `xoshiro256++` per jalur/pekerja, dan perkalian titik-ambang peka-FMA pada `arm64` wajib dibungkus `//go:noinline` (misalnya `MulNoFMA`) serta diuji dalam `selftest_test.go` karena compiler Go `arm64` tetap menggabungkan `FMADDD` walau dibungkus `float64(...)`. Bukti: `docs/project-explanations/day008e_sim_poisson-solvers-octalingual.md`. Cek: manual (`grep -rn "go:noinline" internal/` dan `go test ./...`).
- **GO-06** [wajib]: Jebakan audit Go yang dicegah adalah kontraksi FMA `arm64` (selisih `1` ULP yang menyebar pada iterasi) dan penimpaan RNG bersama antar-goroutine. Bukti: `projects/go/day011f_kintsugi_go/internal/rng/rng.go`. Cek: manual (`go test -race ./...`).
- **GO-07** [wajib]: Berkas `.gitignore` proyek Go wajib mengecualikan `*.exe`, `*.test`, `*.out`, dan biner hasil build lokal proyek. Bukti: `projects/go/day014e_realized_variance_noise/.gitignore`. Cek: manual (`cat .gitignore`).
