#include "hazard.hpp"

#include <algorithm>
#include <cmath>
#include "catalogs.hpp"
#include "ecosystems.hpp"

namespace gye {

void SimulateCorrelatedCropLoss(
    std::size_t tick,
    std::size_t haz_regime,
    std::size_t disruption,
    const std::array<std::int64_t, NUM_ECOSYSTEMS>& insured_value,
    const std::array<double, NUM_ECOSYSTEMS>& low_risk_share,
    Rng& rng,
    HazardState& hstate) {
    const auto& profs = ecosystem_profiles();
    const auto& haz_cat = crop_hazard_catalog_a();

    // Common systemic factor
    const double systemic_shock = rng.gamma(2.2, 0.45);
    double rho = 0.35;
    double gamma_shape = 2.0;
    double gamma_scale = 0.50;
    double sigma_mult = 1.0;

    switch (haz_regime) {
        case 0: rho = 0.00; gamma_shape = 3.0; gamma_scale = 0.33; break;
        case 1: rho = 0.20; gamma_shape = 2.5; gamma_scale = 0.40; break;
        case 2: rho = 0.45; gamma_shape = 2.0; gamma_scale = 0.50; break;
        case 3: rho = 0.75; gamma_shape = 1.5; gamma_scale = 0.67; break;
        case 4: rho = 0.50; gamma_shape = 1.8; gamma_scale = 0.55; break;
        case 5: rho = 0.40; gamma_shape = 2.2; gamma_scale = 0.45; break;
        case 6: rho = 0.50; gamma_shape = 1.6; gamma_scale = 0.62; sigma_mult = 1.65; break;
        case 7: rho = 0.55; gamma_shape = 1.9; gamma_scale = 0.52; break;
        case 8: rho = 0.85; gamma_shape = 1.4; gamma_scale = 0.72; break;
        default: break;
    }

    const double seasonal_wave = (haz_regime == 5)
        ? (1.0 + 0.45 * std::sin(6.28318530717958647692 * static_cast<double>(tick) / 210.0))
        : 1.0;

    for (std::size_t c = 0; c < NUM_CLUSTERS; ++c) {
        const double local_g = rng.gamma(gamma_shape, gamma_scale);
        double f = (1.0 - rho) * local_g + rho * systemic_shock;
        if (haz_regime == 4 && c < 3) {
            f *= 1.85;
        }
        if (haz_regime == 8) {
            f = 0.15 * local_g + 0.85 * systemic_shock * 1.25;
        }
        hstate.cluster_factor[c] = f * seasonal_wave;
    }

    if (haz_regime == 7) {
        // Contagious spillover to adjacent clusters
        std::array<double, NUM_CLUSTERS> next_f = hstate.cluster_factor;
        for (std::size_t c = 0; c < NUM_CLUSTERS; ++c) {
            next_f[(c + 1) % NUM_CLUSTERS] += 0.38 * hstate.cluster_factor[c];
        }
        hstate.cluster_factor = next_f;
    }

    const bool drought_active = ((disruption == 1 || disruption == 9) && tick >= 120 && tick < 330);
    const bool flood_active = (disruption == 2 && tick >= 240 && tick < 280);
    const bool pest_active = (disruption == 3 && tick >= 300 && tick < 510);
    const bool fraud_wave = (disruption == 7 && tick >= 360 && tick < 400);

    double sum_cf = 0.0;
    double sum_cf2 = 0.0;

    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        const auto& ep = profs[e];
        const auto& hc = haz_cat[e * NUM_FAMILIES + (e % NUM_FAMILIES)];
        const std::size_t c = e % NUM_CLUSTERS;
        double zone_f = hstate.cluster_factor[c];

        if (drought_active && (c % 3 == 0)) {
            zone_f *= (2.40 * (0.85 + 0.20 * hc.drought_beta));
        }
        if (flood_active && (c % 2 == 0)) {
            zone_f *= (2.80 * (0.85 + 0.20 * hc.flood_beta));
        }
        if (pest_active && ((c % 3 == 1) || (c % 3 == 2))) {
            zone_f *= (2.10 * (0.85 + 0.20 * hc.pest_beta));
        }

        // Risk-composition effect: lower low_risk_share -> higher claim frequency
        const double risk_mult = 1.25 - 0.50 * low_risk_share[e];
        const double lambda_claims = ep.base_hazard_rate * 28.0 * zone_f * risk_mult;
        const std::size_t n_claims = rng.poisson(lambda_claims);

        std::int64_t loss_fund = 0;
        if (n_claims > 0 && insured_value[e] > 0) {
            const double sev = rng.lognormal(ep.loss_severity_mu - 2.6, ep.loss_severity_sigma * sigma_mult);
            const double raw_loss = static_cast<double>(insured_value[e]) * 0.0025 * static_cast<double>(n_claims) * sev * zone_f;
            loss_fund = std::max<std::int64_t>(static_cast<std::int64_t>(n_claims), static_cast<std::int64_t>(raw_loss + 0.5));
            const std::int64_t cap_loss = insured_value[e] / 2;
            if (loss_fund > cap_loss) loss_fund = cap_loss;
        }

        // Index observation with basis error
        const double basis_noise = 1.0 + ep.index_basis_error * rng.normal01();
        const std::int64_t index_loss = std::max<std::int64_t>(
            0, static_cast<std::int64_t>(static_cast<double>(loss_fund) * std::max(0.25, basis_noise) + 0.5));

        std::size_t fraud_n = 0;
        if (fraud_wave) {
            fraud_n = rng.poisson(1.8 + 0.35 * static_cast<double>(n_claims));
        }

        hstate.tick_loss_unit[e] = loss_fund;
        hstate.tick_index_loss_unit[e] = index_loss;
        hstate.tick_claims_filed[e] = static_cast<std::int64_t>(n_claims);
        hstate.tick_fraud_claims[e] = static_cast<std::int64_t>(fraud_n);

        sum_cf += zone_f;
        sum_cf2 += zone_f * zone_f;
    }

    const double mean_cf = sum_cf / static_cast<double>(NUM_ECOSYSTEMS);
    const double var_cf = std::max(0.0, (sum_cf2 / static_cast<double>(NUM_ECOSYSTEMS)) - mean_cf * mean_cf);
    hstate.corr_accum += rho * 0.70 + 0.30 * std::min(1.0, mean_cf / (1.0 + std::sqrt(var_cf)));
    hstate.corr_samples += 1;
}

} // namespace gye
