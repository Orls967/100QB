#include "eco_rules.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static const char *kEcoNames[NG_NUM_ECOSYSTEMS] = {
    "E00_OvernightRepo", "E01_TermRepo", "E02_CommercialPaper", "E03_TreasuryBills",
    "E04_GovBondsShort", "E05_GovBondsLong", "E06_CorpBondsIG", "E07_CorpBondsHY",
    "E08_CoveredBonds", "E09_MortgageBackedSyn", "E10_AssetBackedSyn", "E11_MoneyMarketFunds",
    "E12_InterbankDeposits", "E13_FxSpot", "E14_FxSwaps", "E15_CrossCurrencyBasis",
    "E16_InterestRateSwaps", "E17_CreditDefaultSwapSyn", "E18_EquityCash", "E19_EquityIndexFutures",
    "E20_EquityOptions", "E21_CommodityEnergy", "E22_CommodityMetals", "E23_CommodityAgri",
    "E24_CarbonAllowances", "E25_CentralCounterparty", "E26_SecuritiesDepository", "E27_PaymentSystemRtgs",
    "E28_RetailPaymentRails", "E29_CentralBankFacility", "E30_SovereignDebtOffice", "E31_PensionFunds",
    "E32_InsuranceGeneral", "E33_InsuranceLife", "E34_SovereignWealth", "E35_MutualFunds",
    "E36_EtfMarketMakers", "E37_HedgeFundsSyn", "E38_PrimeBrokerage", "E39_SecuritiesLending",
    "E40_CollateralTransformation", "E41_TradeRepository", "E42_ClearingMembers", "E43_CustodyBanks",
    "E44_RetailBanks", "E45_CorporateBanks", "E46_CooperativeBanks", "E47_MicrofinanceInstitutions",
    "E48_DevelopmentBanks", "E49_ExportCreditAgencies", "E50_TradeFinance", "E51_FactoringReceivables",
    "E52_LeasingFinance", "E53_FintechLending", "E54_DigitalAssetVenuesSyn", "E55_StablecoinReservesSyn",
    "E56_CreditBureaus", "E57_RatingProvidersSyn", "E58_Supervisors", "E59_ResolutionAuthorities"
};

static NgEcoCategory assign_category(int id) {
    if (id == 3 || id == 4 || id == 5 || id == 29 || id == 30 || id == 34) return NG_ECO_TIER_SOVEREIGN;
    if (id == 0 || id == 1 || id == 2 || id == 11 || id == 12 || id == 13 || id == 14) return NG_ECO_TIER_MONEY_MKT;
    if (id >= 6 && id <= 10) return NG_ECO_TIER_CAPITAL_MKT;
    if (id >= 15 && id <= 24) return NG_ECO_TIER_DERIVATIVES;
    if ((id >= 25 && id <= 28) || id == 41 || id == 42 || id == 43 || id >= 56) return NG_ECO_TIER_INFRA_CLEARING;
    if ((id >= 31 && id <= 33) || (id >= 44 && id <= 50)) return NG_ECO_TIER_BANKING_CREDIT;
    return NG_ECO_TIER_NONBANK_ALT;
}

static double compute_sovereign_haircut_adj(int id, double base_hc) {
    if (id == 3 || id == 29) return base_hc * 0.90;
    if (id == 5) return base_hc * 1.15;
    return base_hc;
}

static double compute_money_market_affinity(int id, double base_aff) {
    if (id == 0 || id == 12) return fmin(0.95, base_aff + 0.08);
    if (id == 2) return fmax(0.25, base_aff - 0.05);
    return base_aff;
}

static double compute_capital_market_loss_adj(int id, double base_loss) {
    if (id == 7) return base_loss * 1.18;
    if (id == 8) return base_loss * 0.85;
    return base_loss;
}

static double compute_derivatives_margin_adj(int id, double base_aff) {
    if (id == 16 || id == 19) return fmin(0.94, base_aff + 0.07);
    if (id == 24) return fmax(0.28, base_aff - 0.04);
    return base_aff;
}

static double compute_infra_rtgs_adj(int id, double base_dep) {
    if (id == 25 || id == 27 || id == 42) return fmin(0.98, base_dep + 0.06);
    if (id == 56 || id == 57) return fmax(0.30, base_dep - 0.10);
    return base_dep;
}

static double compute_banking_limit_adj(int id, double base_lim) {
    if (id == 44 || id == 45) return base_lim * 1.04;
    if (id == 47) return base_lim * 0.90;
    return base_lim;
}

static double compute_nonbank_scale_adj(int id, double base_scale) {
    if (id == 38 || id == 39 || id == 40) return base_scale * 1.12;
    if (id == 54 || id == 55) return base_scale * 0.92;
    return base_scale;
}

void ng_eco_rules_init(NgEcoRule rules[NG_NUM_ECOSYSTEMS]) {
    static const int kTenors[NG_NUM_ECOSYSTEMS] = {
        1, 30, 60, 90, 730, 3650, 1825, 2190, 1460, 5475,
        1095, 7, 14, 2, 90, 365, 1825, 1825, 3, 90,
        60, 30, 90, 120, 365, 1, 1, 1, 1, 1,
        1825, 3650, 1095, 5475, 3650, 30, 2, 14, 7, 30,
        30, 1, 1, 1, 180, 365, 365, 180, 1825, 1095,
        90, 60, 730, 180, 1, 1, 30, 30, 1, 7
    };
    static const double kHaircuts[NG_NUM_ECOSYSTEMS] = {
        120.0, 220.0, 480.0, 50.0, 100.0, 260.0, 550.0, 1450.0, 340.0, 820.0,
        980.0, 140.0, 210.0, 90.0, 180.0, 310.0, 420.0, 760.0, 650.0, 520.0,
        890.0, 720.0, 610.0, 780.0, 940.0, 110.0, 75.0, 45.0, 65.0, 40.0,
        55.0, 240.0, 290.0, 330.0, 160.0, 380.0, 310.0, 1250.0, 680.0, 390.0,
        440.0, 60.0, 150.0, 115.0, 360.0, 490.0, 430.0, 1120.0, 270.0, 510.0,
        560.0, 840.0, 710.0, 1340.0, 1850.0, 640.0, 95.0, 105.0, 35.0, 80.0
    };
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        NgEcoRule *r = &rules[i];
        r->id = i;
        snprintf(r->code, sizeof(r->code), "%s", kEcoNames[i]);
        r->category = assign_category(i);
        r->tenor_days = kTenors[i];
        r->base_haircut_bps = kHaircuts[i];
        r->exposure_limit_bps = 8500.0 - (double)((i * 73) % 2400);
        r->default_loss_bps = 35.0 + r->base_haircut_bps * 0.22 + (double)(i % 7) * 9.0;
        r->netting_affinity = 0.28 + 0.56 * (1.0 - fmin(1.0, r->base_haircut_bps / 2000.0));
        if (r->category == NG_ECO_TIER_INFRA_CLEARING) r->netting_affinity = fmin(0.92, r->netting_affinity + 0.14);
        if (r->base_haircut_bps <= 150.0) r->collateral_tier = 1;
        else if (r->base_haircut_bps <= 450.0) r->collateral_tier = 2;
        else if (r->base_haircut_bps <= 900.0) r->collateral_tier = 3;
        else r->collateral_tier = 4;
        r->rtgs_dependency = (r->tenor_days <= 7) ? (0.72 + 0.03 * (i % 6)) : (0.35 + 0.04 * (i % 8));
        if (r->rtgs_dependency > 0.96) r->rtgs_dependency = 0.96;
        r->benchmark_settled_pct = 0.88 - (r->base_haircut_bps / 9500.0) - (double)(i % 5) * 0.008;
        r->liquidity_scale = 0.78 + 0.012 * (double)((i * 11) % 35);

        if (r->category == NG_ECO_TIER_SOVEREIGN) {
            r->base_haircut_bps = compute_sovereign_haircut_adj(i, r->base_haircut_bps);
        } else if (r->category == NG_ECO_TIER_MONEY_MKT) {
            r->netting_affinity = compute_money_market_affinity(i, r->netting_affinity);
        } else if (r->category == NG_ECO_TIER_CAPITAL_MKT) {
            r->default_loss_bps = compute_capital_market_loss_adj(i, r->default_loss_bps);
        } else if (r->category == NG_ECO_TIER_DERIVATIVES) {
            r->netting_affinity = compute_derivatives_margin_adj(i, r->netting_affinity);
        } else if (r->category == NG_ECO_TIER_INFRA_CLEARING) {
            r->rtgs_dependency = compute_infra_rtgs_adj(i, r->rtgs_dependency);
        } else if (r->category == NG_ECO_TIER_BANKING_CREDIT) {
            r->exposure_limit_bps = compute_banking_limit_adj(i, r->exposure_limit_bps);
        } else {
            r->liquidity_scale = compute_nonbank_scale_adj(i, r->liquidity_scale);
        }
    }
}

const char *ng_eco_category_name(NgEcoCategory cat) {
    switch (cat) {
        case NG_ECO_TIER_SOVEREIGN: return "Sovereign";
        case NG_ECO_TIER_MONEY_MKT: return "MoneyMarket";
        case NG_ECO_TIER_CAPITAL_MKT: return "CapitalMarket";
        case NG_ECO_TIER_DERIVATIVES: return "Derivatives";
        case NG_ECO_TIER_INFRA_CLEARING: return "ClearingInfra";
        case NG_ECO_TIER_BANKING_CREDIT: return "BankingCredit";
        case NG_ECO_TIER_NONBANK_ALT: return "NonBankAlt";
        default: return "Unknown";
    }
}

double ng_eco_pair_affinity(const NgEcoRule *src, const NgEcoRule *dst) {
    if (!src || !dst) return 0.5;
    double tier_gap = (double)(src->collateral_tier - dst->collateral_tier);
    if (tier_gap < 0.0) tier_gap = -tier_gap;
    double cat_bonus = (src->category == dst->category) ? 0.16 : 0.0;
    double infra_bonus = (dst->category == NG_ECO_TIER_INFRA_CLEARING || src->category == NG_ECO_TIER_INFRA_CLEARING) ? 0.14 : 0.0;
    double aff = 0.58 + cat_bonus + infra_bonus - 0.08 * tier_gap + 0.12 * (src->netting_affinity + dst->netting_affinity) * 0.5;
    if (aff < 0.18) aff = 0.18;
    if (aff > 0.98) aff = 0.98;
    return aff;
}

double ng_eco_effective_haircut_bps(const NgEcoRule *rule, int quality_idx, int disruption_idx) {
    double q_mult = 0.65 + 0.095 * (double)quality_idx;
    double d_add = (disruption_idx == 2) ? 380.0 : (disruption_idx == 8 ? 520.0 : (disruption_idx == 9 ? 610.0 : (double)disruption_idx * 42.0));
    double h = rule->base_haircut_bps * q_mult + d_add * (0.45 + 0.18 * (double)rule->collateral_tier);
    if (h > 6500.0) h = 6500.0;
    return h;
}

int ng_eco_rules_verify_unique(const NgEcoRule rules[NG_NUM_ECOSYSTEMS]) {
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        for (int j = i + 1; j < NG_NUM_ECOSYSTEMS; ++j) {
            if (strcmp(rules[i].code, rules[j].code) == 0) return 0;
            if (fabs(rules[i].base_haircut_bps - rules[j].base_haircut_bps) < 1e-9 &&
                fabs(rules[i].exposure_limit_bps - rules[j].exposure_limit_bps) < 1e-9 &&
                rules[i].tenor_days == rules[j].tenor_days) {
                return 0;
            }
        }
    }
    return 1;
}
