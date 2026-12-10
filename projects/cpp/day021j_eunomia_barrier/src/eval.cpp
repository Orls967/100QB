#include "eval.hpp"
#include "analytic.hpp"
#include "discrete.hpp"
#include "metrics.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace eunomia {

namespace {
constexpr double kSeFloor = 1e-12;
constexpr double kZCritBonf = 2.5758293035489004;

std::string fmt(const char* pattern, double val) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), pattern, val);
    return std::string(buf);
}

const CellResult* find_cell(const std::vector<CellResult>& cells, ContractType t, double H, int m) {
    for (const auto& c : cells) {
        if (c.type == t && std::abs(c.H - H) < 1e-9 && c.m == m) {
            return &c;
        }
    }
    return nullptr;
}
}  // namespace

std::string status_to_string(Status s) {
    switch (s) {
        case Status::Tercapai:
            return "tercapai";
        case Status::Sebagian:
            return "sebagian";
        case Status::BelumTercapai:
            return "belum tercapai";
        case Status::Hampa:
            return "hampa";
        case Status::BelumDiketahui:
            return "belum diketahui";
    }
    return "belum diketahui";
}

Status evaluate_criterion(bool condition_met,
                          bool partial_met,
                          bool is_stochastic,
                          double se,
                          double se_floor,
                          double t_stat,
                          double cohen_d,
                          const std::string& id,
                          std::vector<VacuousFlag>& vacuous_flags) {
    if (is_stochastic) {
        if (!std::isfinite(se) || !std::isfinite(t_stat) || !std::isfinite(cohen_d)) {
            vacuous_flags.push_back(VacuousFlag{id, "non_finite_metric"});
            return Status::Hampa;
        }
        if (se < se_floor) {
            vacuous_flags.push_back(VacuousFlag{id, "se < se_floor"});
            return Status::Hampa;
        }
        if (std::abs(t_stat) > 1000.0) {
            vacuous_flags.push_back(VacuousFlag{id, "|t_stat| > 1e3"});
            return Status::Hampa;
        }
        if (std::abs(cohen_d) > 50.0) {
            vacuous_flags.push_back(VacuousFlag{id, "|cohen_d| > 50"});
            return Status::Hampa;
        }
    }
    if (condition_met) {
        return Status::Tercapai;
    }
    if (partial_met) {
        return Status::Sebagian;
    }
    return Status::BelumTercapai;
}

EvalBundle evaluate_all(const std::vector<CellResult>& cells,
                        bool parity_ok,
                        bool loop_allocs_ok,
                        bool vacuous_detector_ok,
                        bool schema_ok) {
    EvalBundle out;
    out.beta_bgk = compute_bgk_beta();

    const double S0 = 100.0;
    const double K = 100.0;
    const double r = 0.05;
    const double sigma = 0.20;
    const double T = 1.0;
    const double c_bs = bs_call(S0, K, r, sigma, T);

    // K01: Boundary identities & BGK beta.
    const double doc_h0 = doc_continuous(S0, K, r, sigma, T, 1e-6);
    const double uoc_hinf = uoc_continuous(S0, K, r, sigma, T, 1e13);
    const double doc_at_h = doc_continuous(90.0, K, r, sigma, T, 90.0);
    const double err_doc_h0 = std::abs(doc_h0 - c_bs);
    const double err_uoc_hinf = std::abs(uoc_hinf - c_bs);
    const double err_beta = std::abs(out.beta_bgk - 0.5825971579);
    const double k01_err = std::max({err_doc_h0, err_uoc_hinf, std::abs(doc_at_h), err_beta});
    const Status k01_st = evaluate_criterion(
        err_doc_h0 <= 1e-10 && err_uoc_hinf <= 1e-10 && std::abs(doc_at_h) <= 1e-12 &&
            err_beta <= 1e-8,
        err_beta <= 1e-6, false, 0.0, kSeFloor, 0.0, 0.0, "K01", out.vacuous_flags);
    out.anchors.push_back(AnchorEntry{
        "A1_ReinerRubinstein_BGK",
        "Identitas batas Reiner-Rubinstein & konstanta BGK beta",
        "exact",
        0.5825971579,
        out.beta_bgk,
        k01_err,
        1e-8,
        k01_st,
    });
    out.criteria.push_back(CriterionEntry{
        "K01",
        "Jangkar A1: Identitas batas Reiner-Rubinstein & konstanta BGK",
        k01_st,
        fmt("max_err=%.3e", k01_err),
        "<= 1e-8 (limits <= 1e-10)",
        false, 0.0, kSeFloor, 0.0, 0.0,
        true, "exact", 0.5825971579, out.beta_bgk, k01_err, 1e-8,
    });

    // K02: Discrete quadrature vs CRR binomial tree on DOC H=90, m=16.
    const CellResult* doc90_16 = find_cell(cells, ContractType::DOC, 90.0, 16);
    const BarrierParams p_doc90{S0, K, r, sigma, T, 90.0, ContractType::DOC};
    const double crr_doc90_16 = discrete_crr_binomial(p_doc90, 16, 164);
    const double quad_doc90_16 = doc90_16 ? doc90_16->disc_quad_price : 0.0;
    const double k02_err = std::abs(quad_doc90_16 - crr_doc90_16);
    const Status k02_st = evaluate_criterion(
        doc90_16 != nullptr && k02_err <= 5e-3, k02_err <= 1e-2, false, 0.0, kSeFloor, 0.0, 0.0,
        "K02", out.vacuous_flags);
    out.anchors.push_back(AnchorEntry{
        "A2_Quad_vs_CRR",
        "Kuadratur diskret vs pohon binomial CRR (DOC H=90, m=16)",
        "independent_method",
        crr_doc90_16,
        quad_doc90_16,
        k02_err,
        5e-3,
        k02_st,
    });
    out.criteria.push_back(CriterionEntry{
        "K02",
        "Jangkar A2: Kuadratur diskret vs pohon binomial CRR (DOC H=90, m=16)",
        k02_st,
        fmt("abs_err=%.5f", k02_err),
        "<= 5e-3",
        false, 0.0, kSeFloor, 0.0, 0.0,
        true, "independent_method", crr_doc90_16, quad_doc90_16, k02_err, 5e-3,
    });

    // K03: MC discrete vs quadrature discrete on DOC(H=90,m=64) and UOC(H=125,m=64).
    const CellResult* doc90_64 = find_cell(cells, ContractType::DOC, 90.0, 64);
    const CellResult* uoc125_64 = find_cell(cells, ContractType::UOC, 125.0, 64);
    double k03_max_err = 0.0;
    double k03_max_z = 0.0;
    double k03_min_se = 1.0;
    double k03_anchor_val = 0.0;
    double k03_estimate = 0.0;
    bool k03_ok = false;
    if (doc90_64 && uoc125_64) {
        const StatTest t1 = one_sample_t_test(doc90_64->rep_means, doc90_64->disc_quad_price);
        const StatTest t2 = one_sample_t_test(uoc125_64->rep_means, uoc125_64->disc_quad_price);
        const double e1 = std::abs(doc90_64->mc_mean - doc90_64->disc_quad_price);
        const double e2 = std::abs(uoc125_64->mc_mean - uoc125_64->disc_quad_price);
        const CellResult* worst = (e2 > e1) ? uoc125_64 : doc90_64;
        k03_anchor_val = worst->disc_quad_price;
        k03_estimate = worst->mc_mean;
        k03_max_err = std::abs(k03_estimate - k03_anchor_val);
        k03_max_z = std::max(std::abs(t1.t_stat), std::abs(t2.t_stat));
        k03_min_se = std::min(t1.se, t2.se);
        k03_ok = (e1 <= 2e-2 && e2 <= 2e-2 && std::abs(t1.t_stat) <= 3.0 &&
                  std::abs(t2.t_stat) <= 3.0);
    }
    const Status k03_st = evaluate_criterion(
        k03_ok, k03_max_err <= 3e-2, true, k03_min_se, kSeFloor, k03_max_z, 0.0, "K03",
        out.vacuous_flags);
    out.anchors.push_back(AnchorEntry{
        "A3_MC_vs_Quad",
        "MC diskret vs kuadratur diskret (DOC H=90 & UOC H=125, m=64)",
        "independent_method",
        k03_anchor_val,
        k03_estimate,
        k03_max_err,
        2e-2,
        k03_st,
    });
    out.criteria.push_back(CriterionEntry{
        "K03",
        "Jangkar A3: MC diskret vs kuadratur diskret (DOC H=90 & UOC H=125, m=64)",
        k03_st,
        fmt("max_err=%.5f", k03_max_err),
        "<= 2e-2 and |z| <= 3",
        true,
        k03_min_se,
        kSeFloor,
        k03_max_z,
        0.0,
        true,
        "independent_method",
        k03_anchor_val,
        k03_estimate,
        k03_max_err,
        2e-2,
    });

    // K04: Monotonicity of C_disc(m) decreasing as m rises 8 -> 256 for DOC H=90 and UOC H=125.
    const std::vector<int> ms = {8, 16, 32, 64, 128, 256};
    auto check_monotone = [&](ContractType ct, double H) {
        double prev = 1e18;
        bool mono = true;
        double cont = 0.0;
        double last = 0.0;
        for (int m : ms) {
            const CellResult* c = find_cell(cells, ct, H, m);
            if (!c) return false;
            if (c->disc_quad_price > prev + 1e-12) mono = false;
            prev = c->disc_quad_price;
            cont = c->cont_price;
            last = c->disc_quad_price;
        }
        return mono && (last >= cont - 1e-9);
    };
    const bool mono_doc = check_monotone(ContractType::DOC, 90.0);
    const bool mono_uoc = check_monotone(ContractType::UOC, 125.0);
    const CellResult* doc90_256 = find_cell(cells, ContractType::DOC, 90.0, 256);
    const Status k04_st = evaluate_criterion(
        mono_doc && mono_uoc, mono_doc || mono_uoc, false, 0.0, kSeFloor, 0.0, 0.0, "K04",
        out.vacuous_flags);
    out.anchors.push_back(AnchorEntry{
        "A4_Monotonicity",
        "Monotonisitas harga diskret menuju batas kontinu (m=8..256)",
        "analytic",
        doc90_256 ? doc90_256->cont_price : 0.0,
        doc90_256 ? doc90_256->disc_quad_price : 0.0,
        doc90_256 ? doc90_256->abs_err_cont : 0.0,
        1.0,
        k04_st,
    });
    out.criteria.push_back(CriterionEntry{
        "K04",
        "Jangkar A4: Monotonisitas harga diskret terhadap m menuju batas kontinu",
        k04_st,
        (mono_doc && mono_uoc) ? "monotone=true" : "monotone=false",
        "monotone decreasing for DOC90 & UOC125",
        false, 0.0, kSeFloor, 0.0, 0.0,
        true, "analytic",
        doc90_256 ? doc90_256->cont_price : 0.0,
        doc90_256 ? doc90_256->disc_quad_price : 0.0,
        doc90_256 ? doc90_256->abs_err_cont : 0.0,
        1.0,
    });

    // Compute convergence orders on DOC H=90 and UOC H=125.
    auto compute_orders = [&](ContractType ct, double H, double& p_cont, double& p_bgk) {
        std::vector<double> m_vals, e_cont, e_bgk;
        for (int m : ms) {
            const CellResult* c = find_cell(cells, ct, H, m);
            if (c && c->abs_err_cont > 1e-12 && c->abs_err_bgk > 1e-12) {
                m_vals.push_back(static_cast<double>(m));
                e_cont.push_back(c->abs_err_cont);
                e_bgk.push_back(c->abs_err_bgk);
            }
        }
        p_cont = -ols_slope_loglog(m_vals, e_cont);
        p_bgk = -ols_slope_loglog(m_vals, e_bgk);
    };
    compute_orders(ContractType::DOC, 90.0, out.p_cont_doc90, out.p_bgk_doc90);
    compute_orders(ContractType::UOC, 125.0, out.p_cont_uoc125, out.p_bgk_uoc125);

    // K05 (H1): DOC H=90 unshifted order in [0.40, 0.60] and MC bias > 0 (t_stat >= z_crit_bonf).
    const CellResult* doc90_32 = find_cell(cells, ContractType::DOC, 90.0, 32);
    StatTest h1_test;
    if (doc90_32) {
        h1_test = one_sample_t_test(doc90_32->rep_means, doc90_32->cont_price);
    }
    const bool h1_cond = (out.p_cont_doc90 >= 0.40 && out.p_cont_doc90 <= 0.60 &&
                          h1_test.t_stat >= kZCritBonf);
    const bool h1_part = (out.p_cont_doc90 >= 0.35 && out.p_cont_doc90 <= 0.65);
    const Status k05_st = evaluate_criterion(
        h1_cond, h1_part, true, h1_test.se, kSeFloor, h1_test.t_stat, h1_test.cohen_d, "K05",
        out.vacuous_flags);
    out.hypotheses.push_back(HypothesisEntry{
        "H1_UnshiftedOrderHalf",
        "Orde konvergensi kontinu unshifted ~ 0.5 & bias positif signifikan",
        k05_st,
        out.p_cont_doc90,
        0.50,
        h1_test.se,
        h1_test.t_stat,
        h1_test.cohen_d,
    });
    out.criteria.push_back(CriterionEntry{
        "K05",
        "H1: Orde konvergensi kontinu unshifted ~ 1/2 pada DOC H=90",
        k05_st,
        fmt("p_cont=%.4f", out.p_cont_doc90),
        "[0.40, 0.60] & t >= 2.5758",
        true, h1_test.se, kSeFloor, h1_test.t_stat, h1_test.cohen_d,
        false, "", 0.0, 0.0, 0.0, 0.0,
    });

    // K06 (H2): DOC H=90 BGK order in [0.85, 1.15] & paired error reduction vs unshifted.
    StatTest h2_test;
    if (doc90_16) {
        std::vector<double> err_unsh(doc90_16->rep_means.size());
        std::vector<double> err_bgk(doc90_16->rep_means.size());
        for (size_t i = 0; i < doc90_16->rep_means.size(); ++i) {
            err_unsh[i] = std::abs(doc90_16->cont_price - doc90_16->rep_means[i]);
            err_bgk[i] = std::abs(doc90_16->bgk_price - doc90_16->rep_means[i]);
        }
        h2_test = paired_t_test(err_unsh, err_bgk);
    }
    const bool h2_cond = (out.p_bgk_doc90 >= 0.85 && out.p_bgk_doc90 <= 1.15 &&
                          h2_test.t_stat >= kZCritBonf);
    const bool h2_part = (out.p_bgk_doc90 >= 0.75 && out.p_bgk_doc90 <= 1.25);
    const Status k06_st = evaluate_criterion(
        h2_cond, h2_part, true, h2_test.se, kSeFloor, h2_test.t_stat, h2_test.cohen_d, "K06",
        out.vacuous_flags);
    out.hypotheses.push_back(HypothesisEntry{
        "H2_BGKOrderOne",
        "Lonjakan orde konvergensi BGK dari 1/2 ke 1 pada DOC H=90",
        k06_st,
        out.p_bgk_doc90,
        1.00,
        h2_test.se,
        h2_test.t_stat,
        h2_test.cohen_d,
    });
    out.criteria.push_back(CriterionEntry{
        "K06",
        "H2: Lonjakan orde konvergensi BGK ke [0.85, 1.15] pada DOC H=90",
        k06_st,
        fmt("p_bgk=%.4f", out.p_bgk_doc90),
        "[0.85, 1.15] & t >= 2.5758",
        true, h2_test.se, kSeFloor, h2_test.t_stat, h2_test.cohen_d,
        false, "", 0.0, 0.0, 0.0, 0.0,
    });

    // K07 (H3): UOC H=125, m=32 upward shift (+beta) reduces error; wrong sign (-beta) worsens.
    const CellResult* uoc125_32 = find_cell(cells, ContractType::UOC, 125.0, 32);
    StatTest h3_test;
    bool wrong_sign_worse = false;
    if (uoc125_32) {
        std::vector<double> err_unsh(uoc125_32->rep_means.size());
        std::vector<double> err_bgk(uoc125_32->rep_means.size());
        for (size_t i = 0; i < uoc125_32->rep_means.size(); ++i) {
            err_unsh[i] = std::abs(uoc125_32->cont_price - uoc125_32->rep_means[i]);
            err_bgk[i] = std::abs(uoc125_32->bgk_price - uoc125_32->rep_means[i]);
        }
        h3_test = paired_t_test(err_unsh, err_bgk);
        const double err_wrong =
            std::abs(uoc125_32->bgk_wrong_sign_price - uoc125_32->disc_quad_price);
        wrong_sign_worse = (err_wrong > uoc125_32->abs_err_cont);
    }
    const Status k07_st = evaluate_criterion(
        h3_test.t_stat >= kZCritBonf && wrong_sign_worse,
        h3_test.t_stat >= kZCritBonf || wrong_sign_worse, true, h3_test.se, kSeFloor,
        h3_test.t_stat, h3_test.cohen_d, "K07", out.vacuous_flags);
    out.hypotheses.push_back(HypothesisEntry{
        "H3_UOCShiftDirection",
        "Pergeseran +beta pada UOC H=125 m=32 menurunkan galat, -beta memperbesar",
        k07_st,
        h3_test.mean_diff,
        0.0,
        h3_test.se,
        h3_test.t_stat,
        h3_test.cohen_d,
    });
    out.criteria.push_back(CriterionEntry{
        "K07",
        "H3: Arah pergeseran +beta pada UOC H=125 m=32",
        k07_st,
        fmt("diff=%.4f", h3_test.mean_diff),
        "t >= 2.5758 & wrong_sign_worse",
        true, h3_test.se, kSeFloor, h3_test.t_stat, h3_test.cohen_d,
        false, "", 0.0, 0.0, 0.0, 0.0,
    });

    // K08 (H4): Near-barrier BGK degradation: at m=8, |BGK - MC| at H=99 > at H=90.
    const CellResult* doc99_8 = find_cell(cells, ContractType::DOC, 99.0, 8);
    const CellResult* doc90_8 = find_cell(cells, ContractType::DOC, 90.0, 8);
    StatTest h4_test;
    if (doc99_8 && doc90_8) {
        std::vector<double> e99(doc99_8->rep_means.size());
        std::vector<double> e90(doc90_8->rep_means.size());
        for (size_t i = 0; i < e99.size(); ++i) {
            e99[i] = std::abs(doc99_8->bgk_price - doc99_8->rep_means[i]);
        }
        for (size_t i = 0; i < e90.size(); ++i) {
            e90[i] = std::abs(doc90_8->bgk_price - doc90_8->rep_means[i]);
        }
        const double m99 = mean_vec(e99);
        const double m90 = mean_vec(e90);
        const double s99 = std_vec(e99);
        const double s90 = std_vec(e90);
        const double se = std::sqrt((s99 * s99) / static_cast<double>(e99.size()) +
                                    (s90 * s90) / static_cast<double>(e90.size()));
        const double pooled_sd = std::sqrt(0.5 * (s99 * s99 + s90 * s90));
        h4_test.mean_diff = m99 - m90;
        h4_test.se = se;
        h4_test.t_stat = (se > 0.0) ? (h4_test.mean_diff / se) : 0.0;
        h4_test.cohen_d = (pooled_sd > 0.0) ? (h4_test.mean_diff / pooled_sd) : 0.0;
    }
    const Status k08_st = evaluate_criterion(
        h4_test.t_stat >= kZCritBonf, h4_test.mean_diff > 0.0, true, h4_test.se, kSeFloor,
        h4_test.t_stat, h4_test.cohen_d, "K08", out.vacuous_flags);
    out.hypotheses.push_back(HypothesisEntry{
        "H4_NearBarrierDegradation",
        "Degradasi asimtotik BGK dekat barrier (H=99 vs H=90, m=8)",
        k08_st,
        h4_test.mean_diff,
        0.0,
        h4_test.se,
        h4_test.t_stat,
        h4_test.cohen_d,
    });
    out.criteria.push_back(CriterionEntry{
        "K08",
        "H4: Degradasi asimtotik BGK di H=99 dibanding H=90 (m=8)",
        k08_st,
        fmt("diff=%.4f", h4_test.mean_diff),
        "t >= 2.5758",
        true, h4_test.se, kSeFloor, h4_test.t_stat, h4_test.cohen_d,
        false, "", 0.0, 0.0, 0.0, 0.0,
    });

    // K09 (H5): Placebo PLB_FAR (H=20): |disc - cont| <= 1e-4 and MC does not reject C_BS.
    double max_plb_quad_bias = 0.0;
    double max_plb_abs_t = 0.0;
    double min_plb_se = 1.0;
    double worst_plb_d = 0.0;
    for (int m : ms) {
        const CellResult* c = find_cell(cells, ContractType::PLB_FAR, 20.0, m);
        if (c) {
            max_plb_quad_bias = std::max(max_plb_quad_bias, c->abs_err_cont);
            const StatTest t = one_sample_t_test(c->rep_means, c_bs);
            if (std::abs(t.t_stat) > max_plb_abs_t) {
                max_plb_abs_t = std::abs(t.t_stat);
                worst_plb_d = t.cohen_d;
            }
            min_plb_se = std::min(min_plb_se, t.se);
        }
    }
    const bool h5_cond = (max_plb_quad_bias <= 1e-4 && max_plb_abs_t < kZCritBonf);
    const Status k09_st = evaluate_criterion(
        h5_cond, max_plb_quad_bias <= 1e-3, true, min_plb_se, kSeFloor, max_plb_abs_t,
        worst_plb_d, "K09", out.vacuous_flags);
    out.hypotheses.push_back(HypothesisEntry{
        "H5_PlaceboFarBarrier",
        "Kontrol negatif plasebo PLB_FAR (H=20) tanpa bias palsu",
        k09_st,
        max_plb_quad_bias,
        1e-4,
        min_plb_se,
        max_plb_abs_t,
        worst_plb_d,
    });
    out.criteria.push_back(CriterionEntry{
        "K09",
        "H5: Kontrol negatif plasebo PLB_FAR (H=20)",
        k09_st,
        fmt("bias=%.3e", max_plb_quad_bias),
        "<= 1e-4 & |t| < 2.5758",
        true, min_plb_se, kSeFloor, max_plb_abs_t, worst_plb_d,
        false, "", 0.0, 0.0, 0.0, 0.0,
    });

    // K10: All 48 cells finite without NaN/Inf.
    bool all_finite = (cells.size() == 48);
    for (const auto& c : cells) {
        if (!std::isfinite(c.cont_price) || !std::isfinite(c.bgk_price) ||
            !std::isfinite(c.disc_quad_price) || !std::isfinite(c.mc_mean) ||
            !std::isfinite(c.mc_se) || !std::isfinite(c.abs_err_bgk)) {
            all_finite = false;
            break;
        }
    }
    const Status k10_st = evaluate_criterion(all_finite, false, false, 0.0, kSeFloor, 0.0, 0.0,
                                             "K10", out.vacuous_flags);
    out.criteria.push_back(CriterionEntry{
        "K10",
        "Peta lengkap 48 sel (H/S0, m) bebas NaN/Inf",
        k10_st,
        all_finite ? "48/48 finite" : "invalid",
        "48/48 finite",
        false, 0.0, kSeFloor, 0.0, 0.0, false, "", 0.0, 0.0, 0.0, 0.0,
    });

    // K11: Hot-loop heap allocation audit (loop_allocs == 0).
    const Status k11_st = evaluate_criterion(loop_allocs_ok, false, false, 0.0, kSeFloor, 0.0, 0.0,
                                             "K11", out.vacuous_flags);
    out.criteria.push_back(CriterionEntry{
        "K11",
        "Audit alokasi hot-loop loop_allocs == 0",
        k11_st,
        loop_allocs_ok ? "loop_allocs=0" : "loop_allocs>0",
        "loop_allocs == 0",
        false, 0.0, kSeFloor, 0.0, 0.0, false, "", 0.0, 0.0, 0.0, 0.0,
    });

    // K12: Vacuous detector tested.
    const Status k12_st = evaluate_criterion(vacuous_detector_ok, false, false, 0.0, kSeFloor, 0.0,
                                             0.0, "K12", out.vacuous_flags);
    out.criteria.push_back(CriterionEntry{
        "K12",
        "Detektor hampa teruji (se < se_floor, |t| > 1e3, |d| > 50)",
        k12_st,
        vacuous_detector_ok ? "3/3 triggers detected" : "failed",
        "3/3 triggers detected",
        false, 0.0, kSeFloor, 0.0, 0.0, false, "", 0.0, 0.0, 0.0, 0.0,
    });

    // K13: Multi-worker & -O0 vs -O2 deterministic parity.
    const Status k13_st = evaluate_criterion(parity_ok, false, false, 0.0, kSeFloor, 0.0, 0.0,
                                             "K13", out.vacuous_flags);
    out.criteria.push_back(CriterionEntry{
        "K13",
        "Paritas deterministik multi-worker (1/2/4/8) & -O0 vs -O2",
        k13_st,
        parity_ok ? "bit-identical" : "mismatch",
        "bit-identical checksum",
        false, 0.0, kSeFloor, 0.0, 0.0, false, "", 0.0, 0.0, 0.0, 0.0,
    });

    // K14: Schema & standard completeness.
    const Status k14_st = evaluate_criterion(schema_ok, false, false, 0.0, kSeFloor, 0.0, 0.0,
                                             "K14", out.vacuous_flags);
    out.criteria.push_back(CriterionEntry{
        "K14",
        "Kelengkapan skema results.json & kepatuhan standar C++20",
        k14_st,
        schema_ok ? "complete" : "incomplete",
        "QNT-11..17 & CPP-01..07",
        false, 0.0, kSeFloor, 0.0, 0.0, false, "", 0.0, 0.0, 0.0, 0.0,
    });

    for (const auto& cr : out.criteria) {
        switch (cr.status) {
            case Status::Tercapai:
                out.summary.tercapai++;
                break;
            case Status::Sebagian:
                out.summary.sebagian++;
                break;
            case Status::BelumTercapai:
                out.summary.belum_tercapai++;
                break;
            case Status::Hampa:
                out.summary.hampa++;
                break;
            case Status::BelumDiketahui:
                out.summary.belum_diketahui++;
                break;
        }
    }
    return out;
}

}  // namespace eunomia
