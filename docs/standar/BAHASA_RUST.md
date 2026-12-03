# Standar Bahasa Rust 200QB

Standar proyek Rust (`edition = "2021"`) untuk sesi 103–200.

## Daftar Aturan

- **RST-01** [wajib]: Tata letak folder proyek Rust memuat `Cargo.toml`, `SPEC.md`, `meta.json`, `README.md`, `.gitignore`, `src/lib.rs`, `src/main.rs`, dan `tests/selftest.rs`. Bukti: `projects/rust/day014d_cppi_portfolio_insurance/Cargo.toml`. Cek: otomatis (`scripts/check_project_standard.py`).
- **RST-02** [wajib]: Bagian `[dependencies]` pada `Cargo.toml` wajib kosong (`0` crate eksternal); `[profile.release]` memakai `opt-level = 3` dan `lto = "thin"` (atau `"fat"`). Bukti: `projects/rust/day014d_cppi_portfolio_insurance/Cargo.toml`. Cek: manual (`cat Cargo.toml`).
- **RST-03** [wajib]: Perintah build, lint, dan tes persis adalah `cargo test --release`, `cargo clippy --all-targets -- -D warnings`, dan `cargo run --release`. Bukti: `projects/rust/day014h_sprt_peeking/Cargo.toml`. Cek: manual (`cargo test --release && cargo clippy --all-targets -- -D warnings`).
- **RST-04** [wajib]: Proyek Rust hanya memiliki tepat `1` fungsi tes (`#[test] fn ...`) di `tests/selftest.rs` dan `0` blok `#[test]` di `src/`. Bukti: `projects/rust/day014h_sprt_peeking/tests/selftest.rs`. Cek: otomatis (`scripts/check_project_standard.py`).
- **RST-05** [wajib]: PRNG deterministik memakai `SplitMix64` sebagai seeder `Xoshiro256Pp` (`xoshiro256++`) per skenario/jalur, dan kode dilarang memakai `.mul_add(` untuk mencegah perbedaan FMA antar-arsitektur. Bukti: `projects/rust/day014d_cppi_portfolio_insurance/src/rng.rs`. Cek: manual (`grep -rn "mul_add" src/` harus kosong).
- **RST-06** [wajib]: Jebakan audit Rust yang dicegah adalah `unsafe` (`#![forbid(unsafe_code)]` pada proyek tanpa FFI), kontraksi FMA lintas arsitektur, dan duplikasi tes unit di `src/`. Bukti: `docs/project-explanations/day012a_koryu-rust.md`. Cek: manual (`grep -rn "unsafe" src/`).
- **RST-07** [wajib]: Berkas `.gitignore` proyek Rust wajib mengecualikan `target/` dan `Cargo.lock`. Bukti: `projects/rust/day014d_cppi_portfolio_insurance/.gitignore`. Cek: manual (`cat .gitignore`).
