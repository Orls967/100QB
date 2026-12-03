# Standar Bahasa Ruby 200QB

Standar proyek Ruby (`>=3.3`, stdlib murni) untuk sesi 103–200.

## Daftar Aturan

- **RB-01** [wajib]: Tata letak folder proyek Ruby memuat `Rakefile`, `SPEC.md`, `meta.json`, `README.md`, `.gitignore`, `bin/`, `lib/`, dan `test/test_selftest.rb`. Bukti: `projects/ruby/day014g_bocpd_change_point/Rakefile`. Cek: otomatis (`scripts/check_project_standard.py`).
- **RB-02** [wajib]: Proyek Ruby hanya memakai standard library (`0` gem eksternal di runtime dan `0` `Gemfile` dengan gem pihak ketiga). Bukti: `RULES.md`. Cek: manual (`grep -rn "require " lib/ bin/`).
- **RB-03** [wajib]: Perintah lint dan tes persis adalah `bundle exec rake` (atau `ruby -Ilib:test test/test_selftest.rb`) dan `rubocop` (bila `.rubocop.yml` disertakan, `0` pelanggaran tanpa pelonggaran aturan). Bukti: `projects/ruby/day014g_bocpd_change_point/Rakefile`. Cek: manual (`ruby -Ilib:test test/test_selftest.rb`).
- **RB-04** [wajib]: Proyek Ruby hanya memiliki tepat `1` metode tes (`def test_...`) di `test/test_selftest.rb` memakai `minitest/autorun` dan `0` berkas `test_*.rb` lainnya. Bukti: `projects/ruby/day014g_bocpd_change_point/test/test_selftest.rb`. Cek: otomatis (`scripts/check_project_standard.py`).
- **RB-05** [wajib]: PRNG deterministik memakai implementasi `SplitMix64` sebagai seeder `xoshiro256++` di modul RNG lokal, bukan `Random::DEFAULT` global. Bukti: `projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/rng.rb`. Cek: manual (`grep -rn "xoshiro256" lib/`).
- **RB-06** [wajib]: Jebakan audit Ruby yang dicegah adalah penggunaan gem numerik eksternal, pelonggaran `.rubocop.yml`, dan ketidakkonsistenan PRNG antar-worker. Bukti: `RULES.md`. Cek: manual (`ruby -Ilib:test test/test_selftest.rb`).
- **RB-07** [wajib]: Berkas `.gitignore` proyek Ruby wajib mengecualikan `.DS_Store`, `*.log`, dan `tmp/`. Bukti: `projects/ruby/day014g_bocpd_change_point/.gitignore`. Cek: manual (`cat .gitignore`).
