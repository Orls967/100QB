#include "grid.hpp"
#include "cos_pricer.hpp"
#include "gil_pelaez.hpp"
#include "metrics.hpp"
#include "replication.hpp"
#include "rng.hpp"
#include "special.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <thread>

namespace symposion {

GridOutput run_grid(const std::string& mode, int workers, uint64_t seed) {
    const bool is_small = (mode == "small");
    const std::vector<HestonParams> sets = get_parameter_sets(false); // P1..P5
    const std::vector<double> tenors = is_small ? std::vector<double>{0.5, 1.0}
                                                : std::vector<double>{0.25, 0.5, 1.0, 2.0};
    const std::vector<double> dk_ratios = is_small ? std::vector<double>{0.04, 0.01}
                                                   : std::vector<double>{0.04, 0.02, 0.01, 0.005, 0.0025};
    const std::vector<double> wings = is_small ? std::vector<double>{1.0, 3.0}
                                               : std::vector<double>{0.5, 1.0, 1.5, 2.0, 3.0};

    const int mc_R = is_small ? 8 : 48;
    const int mc_M = is_small ? 200 : 2000;
    const int steps_per_yr = is_small ? 252 : 1008;

    GridOutput out;
    out.mode = mode;
    out.seed = seed;
    out.workers = std::max(1, workers);

    // Build deterministic cell list
    int cid = 0;
    for (const auto& p : sets) {
        for (double T : tenors) {
            for (double dkr : dk_ratios) {
                for (double L : wings) {
                    GridCell cell;
                    cell.cell_id = cid++;
                    cell.set_id = p.id;
                    cell.T = T;
                    cell.dK_ratio = dkr;
                    cell.dK = p.S0 * dkr;
                    cell.L = L;
                    out.cells.push_back(cell);
                }
            }
        }
    }

    // Build 20 (set x T) combos
    for (const auto& p : sets) {
        for (double T : tenors) {
            ComboSummary cs;
            cs.set_id = p.id;
            cs.T = T;
            out.combos.push_back(cs);
        }
    }

    auto find_set = [&](const std::string& id) -> const HestonParams& {
        for (const auto& s : sets) {
            if (s.id == id) return s;
        }
        return sets[0];
    };

    // Precompute truncation bias per (set, T, L) deterministically in parallel
    struct TruncKey {
        std::string set_id;
        double T;
        double L;
        double pred;
    };
    std::vector<TruncKey> trunc_table;
    for (const auto& p : sets) {
        for (double T : tenors) {
            for (double L : wings) {
                trunc_table.push_back({p.id, T, L, 0.0});
            }
        }
    }

    auto run_trunc_range = [&](size_t begin, size_t end) {
        for (size_t i = begin; i < end; ++i) {
            const auto& p = find_set(trunc_table[i].set_id);
            trunc_table[i].pred = predict_truncation_bias(p, trunc_table[i].T, trunc_table[i].L, true);
        }
    };

    auto run_cell_range = [&](size_t begin, size_t end) {
        for (size_t i = begin; i < end; ++i) {
            auto& c = out.cells[i];
            const auto& p = find_set(c.set_id);
            c.kvar_closed = fair_variance(p, c.T);
            c.rep_cos = replicate_varswap(p, c.T, c.dK, c.L, true, false);
            c.rep_sym = replicate_varswap(p, c.T, c.dK, c.L, true, true);
            c.bias_total = c.rep_cos - c.kvar_closed;
        }
    };

    auto run_combo_range = [&](size_t begin, size_t end) {
        for (size_t i = begin; i < end; ++i) {
            auto& cs = out.combos[i];
            const auto& p = find_set(cs.set_id);
            cs.kvar_closed = fair_variance(p, cs.T);
            cs.kvar_cf = kvar_from_cf(p, cs.T);
            cs.rep_fine = replicate_varswap(p, cs.T, p.S0 * 0.0005, 4.0, true, false);

            const double F = forward_price(p, cs.T);
            const double atm_call = cos_price_option(p, F, cs.T, true);
            const double iv_atm = implied_vol(p.S0, F, p.r, p.q, cs.T, atm_call, true);
            cs.atm_iv2 = iv_atm * iv_atm;

            const int n_steps = std::max(1, static_cast<int>(std::lround(steps_per_yr * cs.T)));
            const uint64_t cseed = derive_seed(seed, static_cast<uint64_t>(i) + 100ULL);
            cs.mc = run_qe_mc(p, cs.T, mc_R, mc_M, n_steps, cseed);
        }
    };

    auto dispatch_parallel = [&](size_t n_items, auto&& fn) {
        const int nw = std::min<int>(out.workers, static_cast<int>(std::max<size_t>(1, n_items)));
        if (nw <= 1) {
            fn(0, n_items);
            return;
        }
        std::vector<std::thread> ths;
        ths.reserve(static_cast<size_t>(nw));
        for (int w = 0; w < nw; ++w) {
            const size_t b = (n_items * static_cast<size_t>(w)) / static_cast<size_t>(nw);
            const size_t e = (n_items * static_cast<size_t>(w + 1)) / static_cast<size_t>(nw);
            ths.emplace_back([&, b, e]() { fn(b, e); });
        }
        for (auto& t : ths) t.join();
    };

    dispatch_parallel(trunc_table.size(), run_trunc_range);
    dispatch_parallel(out.cells.size(), run_cell_range);
    dispatch_parallel(out.combos.size(), run_combo_range);

    // Attach truncation predictions deterministically
    for (auto& c : out.cells) {
        for (const auto& tk : trunc_table) {
            if (tk.set_id == c.set_id && std::abs(tk.T - c.T) < 1e-12 && std::abs(tk.L - c.L) < 1e-12) {
                c.bias_trunc_pred = tk.pred;
                break;
            }
        }
    }

    // Compute per-combo slope_dK (at L = max wing = 3.0) and l_min (at dK/S0 = min = 0.0025)
    const double target_L = wings.back();
    const double target_dKr = dk_ratios.back();
    for (auto& cs : out.combos) {
        std::vector<double> lx, ly;
        for (const auto& c : out.cells) {
            if (c.set_id == cs.set_id && std::abs(c.T - cs.T) < 1e-12 && std::abs(c.L - target_L) < 1e-12) {
                lx.push_back(std::log(c.dK));
                ly.push_back(std::log(std::max(1e-16, std::abs(c.bias_total))));
            }
        }
        cs.slope_dK = ols_slope(lx, ly);

        for (double L : wings) {
            for (const auto& c : out.cells) {
                if (c.set_id == cs.set_id && std::abs(c.T - cs.T) < 1e-12 &&
                    std::abs(c.dK_ratio - target_dKr) < 1e-12 && std::abs(c.L - L) < 1e-12) {
                    if (std::abs(c.bias_total) < 1e-4 && cs.l_min < 0.0) {
                        cs.l_min = L;
                    }
                }
            }
        }
    }

    // Anchors A1, A2, A3, A4, A5, A8 + Placebo P0
    for (const auto& cs : out.combos) {
        const auto& p = find_set(cs.set_id);
        const std::complex<double> phi0 = char_func_log_s(p, cs.T, std::complex<double>(0.0, 0.0));
        const std::complex<double> phimi = char_func_log_s(p, cs.T, std::complex<double>(0.0, -1.0));
        const double F = forward_price(p, cs.T);
        out.a1_max_err = std::max(out.a1_max_err, std::abs(phi0 - 1.0));
        out.a1_max_err = std::max(out.a1_max_err, std::abs(phimi - F / p.S0));

        out.a4_max_err = std::max(out.a4_max_err, std::abs(cs.kvar_closed - cs.kvar_cf));
        out.a5_max_err = std::max(out.a5_max_err, std::abs(cs.rep_fine - cs.kvar_closed));

        // A2 & A3 across representative strike grid
        const double disc = std::exp(-p.r * cs.T);
        for (double m : {0.5, 0.8, 1.0, 1.2, 1.8}) {
            const double K = F * m;
            const double gp_c = gp_price_option(p, K, cs.T, true);
            const double gp_p = gp_price_option(p, K, cs.T, false);
            const double cos_c = cos_price_option(p, K, cs.T, true);
            const double cos_p = cos_price_option(p, K, cs.T, false);
            out.a2_max_err = std::max(out.a2_max_err, std::abs((gp_c - gp_p) - disc * (F - K)));
            out.a2_max_err = std::max(out.a2_max_err, std::abs((cos_c - cos_p) - disc * (F - K)));
            out.a3_max_err = std::max(out.a3_max_err, std::abs(gp_c - cos_c));
            out.a3_max_err = std::max(out.a3_max_err, std::abs(gp_p - cos_p));
        }
    }

    // A8: IV roundtrip
    for (double sig : {0.10, 0.20, 0.45}) {
        for (double K : {75.0, 100.0, 130.0}) {
            const double p_call = bs_call(100.0, K, 0.03, 0.01, sig, 1.0);
            const double iv = implied_vol(100.0, K, 0.03, 0.01, 1.0, p_call, true);
            out.a8_max_err = std::max(out.a8_max_err, std::abs(iv - sig));
        }
    }

    // Placebo P0 (xi = 0, v0 = theta = 0.04)
    const HestonParams p0 = get_parameter_sets(true).back();
    out.p0_kvar_err = std::abs(fair_variance(p0, 1.0) - p0.v0);
    const double p0_rep = replicate_varswap(p0, 1.0, p0.S0 * 0.01, 3.0, true, false);
    out.p0_bs_pred = predict_bs_discretization_bias(p0, 1.0, p0.S0 * 0.01, 3.0);
    out.p0_rep_err = std::abs((p0_rep - p0.v0) - out.p0_bs_pred);
    out.p0_mc = run_qe_mc(p0, 1.0, mc_R, mc_M, steps_per_yr, derive_seed(seed, 9999ULL));

    // Canonical FNV-1a checksum over sorted cells & combos (6 sig digits for -O0/-O2 parity)
    std::ostringstream oss;
    for (const auto& c : out.cells) {
        oss << c.cell_id << "|" << c.set_id << "|" << fmt_double(c.T, 6) << "|"
            << fmt_double(c.dK_ratio, 6) << "|" << fmt_double(c.L, 6) << "|"
            << fmt_double(c.kvar_closed, 6) << "|" << fmt_double(c.rep_cos, 6) << "|"
            << fmt_double(c.rep_sym, 6) << "|" << fmt_double(c.bias_trunc_pred, 6) << "\n";
    }
    for (const auto& cs : out.combos) {
        oss << cs.set_id << "|" << fmt_double(cs.T, 6) << "|"
            << fmt_double(cs.mc.mean, 6) << "|" << fmt_double(cs.mc.se, 6) << "\n";
    }
    const std::string s = oss.str();
    out.grid_checksum_fnv1a = fnv1a_64(reinterpret_cast<const uint8_t*>(s.data()), s.size());

    return out;
}

} // namespace symposion
