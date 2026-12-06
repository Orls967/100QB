#include "catalogs.hpp"

#include <cmath>

namespace gye {

bool verify_all_catalogs(const Registry& reg) {
    if (reg.entities.size() != NUM_ENTITIES) return false;
    const auto& ha = crop_hazard_catalog_a();
    const auto& hb = crop_hazard_catalog_b();
    const auto& ta = pool_treaty_catalog_a();
    const auto& tb = pool_treaty_catalog_b();
    const auto& ca = claim_adjudication_catalog_a();
    const auto& cb = claim_adjudication_catalog_b();
    const auto& ma = member_retention_catalog_a();
    const auto& mb = member_retention_catalog_b();
    const auto& sa = solidarity_route_catalog_a();
    const auto& sb = solidarity_route_catalog_b();

    for (std::size_t i = 0; i < NUM_ENTITIES; ++i) {
        if (!std::isfinite(ha[i].drought_beta) || !std::isfinite(hb[i].drought_beta)) return false;
        if (!std::isfinite(ta[i].tariff_load) || !std::isfinite(tb[i].tariff_load)) return false;
        if (!std::isfinite(ca[i].coinsurance_frac) || !std::isfinite(cb[i].coinsurance_frac)) return false;
        if (!std::isfinite(ma[i].low_risk_exit_beta_a) || !std::isfinite(mb[i].low_risk_exit_beta_a)) return false;
        if (!std::isfinite(sa[i].cross_region_weight) || !std::isfinite(sb[i].cross_region_weight)) return false;
    }
    return true;
}

} // namespace gye
