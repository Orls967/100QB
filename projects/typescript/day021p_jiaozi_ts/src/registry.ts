// Explicit S46 Jiaozi federation registry:
// 330 canonical roles (22 families x 15 tiers), 30 ecosystems (34 entities each),
// 1,020 entities (ENT_0000..ENT_1019), 10 deterministic clusters (CLU_0..CLU_9),
// and explicit directed currency/clearing/reserve/trust route matrix (no hash topology).

export const NUM_ENTITIES = 1020;
export const NUM_ROLES = 330;
export const NUM_ROLE_FAMILIES = 22;
export const NUM_ROLES_PER_FAMILY = 15;
export const NUM_ECOSYSTEMS = 30;
export const ENTITIES_PER_ECOSYSTEM = 34;
export const NUM_CLUSTERS = 10;

export const ROUTE_NONE = 0;
export const ROUTE_PAYMENT = 1;
export const ROUTE_CLEARING = 2;
export const ROUTE_RESERVE = 3;
export const ROUTE_TRUST = 4;
export const ROUTE_REDEMPTION = 5;

export const ROUTE_REASON_NAMES: readonly string[] = [
  "no_process_route",
  "payment_route",
  "clearing_link",
  "reserve_link",
  "trust_link",
  "redemption_link",
];

// Sector codes for explicit directed graph connectivity (not hash-based).
export const SEC_TOKEN_NETWORK = 0;  // MarketTokens, FarmTokens, SchoolTokens, RepairTokens
export const SEC_MINT_RESERVE = 1;   // TokenMints, ReserveVaults, LedgerAuditors, LocalGovDesks
export const SEC_COMMERCE = 2;       // MerchantNetworks, FarmerCooperatives, SchoolCanteens, RepairWorkshops, SeasonalMarkets
export const SEC_CLEARING = 3;       // ClearingHouses, LiquidityPools, PriceBoards, BarterBoards
export const SEC_REDEMPTION = 4;     // ConversionDesks, RedemptionQueues, ExchangeRateKeepers
export const SEC_TRUST_GOV = 5;      // TrustCouncils, AcceptanceRegistries, FraudWatchers, DisputeMediators, ExpiryAuditors
export const SEC_WALLET_FLOW = 6;    // HouseholdWallets, PayrollDesks, QRTerminals, WalletOperators, DemurrageRules

export interface RoleSpec {
  id: string;
  familyIndex: number;
  tierIndex: number;
  familyName: string;
  name: string;
  jobdesk: string;
  authority: string;
  action: string;
}

export interface EcosystemSpec {
  id: string;
  index: number;
  name: string;
  sector: number;
  lockedCore: boolean;
  objective: string;
  primaryMetric: string;
  distributionModel: string;
  processRule: string;
  baseSupplyWeight: number;
  baseReserveRatio: number;
  baseTrustAnchor: number;
  baseVelocityFactor: number;
  baseFeeBps: number;
  baseDigitalAccess: number;
  clusterAffinity: number;
}

export interface JiaoziRegistry {
  roles: RoleSpec[];
  ecosystems: EcosystemSpec[];
  entityIds: string[];
  entityRole: Uint16Array;
  entityEco: Uint8Array;
  entityCluster: Uint8Array;
  entitySector: Uint8Array;
  // Struct-of-Arrays attributes used in pair evaluation and 30-ecosystem dynamics
  entLiquidity: Float64Array;
  entTrustPrior: Float64Array;
  entFeeSensitivity: Float64Array;
  entDigitalAccess: Float64Array;
  entVelocityPropensity: Float64Array;
  // Integer scaled attributes for ultra-fast deterministic integer pair coupling
  entLiquidityInt: Int32Array;
  entTrustInt: Int32Array;
  // Explicit 1020 x 1020 directed process route matrix
  routeMatrix: Uint8Array;
  roleUsageCounts: Uint16Array;
  ecosystemEntityCounts: Uint16Array;
}

const ROLE_FAMILIES: readonly { code: string; title: string; authority: string; verb: string }[] = [
  { code: "MINT", title: "MintIssuer", authority: "reserve_backed_minting", verb: "issues_local_notes" },
  { code: "VLT", title: "VaultCustodian", authority: "reserve_vault_custody", verb: "locks_backing_reserve" },
  { code: "CLR", title: "ClearingOfficer", authority: "inter_network_settlement", verb: "nets_cross_network_batches" },
  { code: "CNV", title: "ConversionClerk", authority: "tiered_redemption_desk", verb: "applies_conversion_schedule" },
  { code: "TRST", title: "TrustAssessor", authority: "trust_index_scoring", verb: "updates_network_trust_signal" },
  { code: "ACPT", title: "AcceptanceRegistrar", authority: "merchant_onboarding", verb: "verifies_acceptance_roster" },
  { code: "FRD", title: "FraudInspector", authority: "counterfeit_quarantine", verb: "screens_suspect_serials" },
  { code: "DSP", title: "DisputeMediator", authority: "settlement_arbitration", verb: "resolves_refused_payments" },
  { code: "EXP", title: "ExpiryAuditor", authority: "demurrage_bookkeeping", verb: "records_decayed_notes" },
  { code: "PRC", title: "PriceBoardSteward", authority: "token_parity_posting", verb: "publishes_local_price_board" },
  { code: "BRT", title: "BarterCoordinator", authority: "in_kind_matching", verb: "bridges_noncash_swaps" },
  { code: "FXR", title: "ParityKeeper", authority: "conversion_rate_guard", verb: "tracks_redemption_spread" },
  { code: "LIQ", title: "LiquiditySteward", authority: "pool_rebalancing", verb: "buffers_clearing_spikes" },
  { code: "AUD", title: "LedgerAuditor", authority: "zero_residual_signoff", verb: "checks_triple_ledger" },
  { code: "PAY", title: "PayrollDisburser", authority: "wage_token_tranche", verb: "injects_payroll_tokens" },
  { code: "DMR", title: "DemurrageEnforcer", authority: "decay_rule_execution", verb: "collects_holding_decay" },
  { code: "WLT", title: "WalletOperator", authority: "mobile_ledger_routing", verb: "routes_digital_transfers" },
  { code: "QRT", title: "TerminalMaintainer", authority: "qr_endpoint_uptime", verb: "maintains_merchant_terminals" },
  { code: "MRC", title: "MerchantSteward", authority: "stall_acceptance_policy", verb: "manages_market_checkout" },
  { code: "FRM", title: "CoopTreasurer", authority: "harvest_liquidity_desk", verb: "schedules_farm_redemptions" },
  { code: "SCH", title: "CanteenCashier", authority: "school_token_intake", verb: "accepts_term_vouchers" },
  { code: "RPR", title: "WorkshopBookkeeper", authority: "repair_credit_ledger", verb: "clears_service_invoices" },
];

const TIER_LABELS: readonly string[] = [
  "Lead", "Senior", "District", "Cluster", "Corridor",
  "Vault", "Desk", "Field", "Audit", "Reserve",
  "Queue", "Night", "Peak", "Recovery", "Backup",
];

// Exactly 30 locked ecosystems: first 4 locked core + 26 synthetic S46 components.
const ECOSYSTEM_DEFS: readonly Omit<EcosystemSpec, "id" | "index">[] = [
  {
    name: "MarketTokens", sector: SEC_TOKEN_NETWORK, lockedCore: true,
    objective: "Sustain weekly market turnover with minimal payment refusal",
    primaryMetric: "token_velocity_ratio", distributionModel: "Poisson+Lognormal",
    processRule: "High-frequency stall checkout and weekly clearing",
    baseSupplyWeight: 1.24, baseReserveRatio: 0.86, baseTrustAnchor: 0.84,
    baseVelocityFactor: 1.32, baseFeeBps: 185, baseDigitalAccess: 0.72, clusterAffinity: 0,
  },
  {
    name: "FarmTokens", sector: SEC_TOKEN_NETWORK, lockedCore: true,
    objective: "Bridge planting outlays and harvest cash redemption waves",
    primaryMetric: "redemption_run_peak_unit", distributionModel: "SeasonalGamma+ParetoJump",
    processRule: "Harvest-season conversion surge buffered by co-op pools",
    baseSupplyWeight: 1.18, baseReserveRatio: 0.91, baseTrustAnchor: 0.81,
    baseVelocityFactor: 1.05, baseFeeBps: 210, baseDigitalAccess: 0.44, clusterAffinity: 1,
  },
  {
    name: "SchoolTokens", sector: SEC_TOKEN_NETWORK, lockedCore: true,
    objective: "Keep canteen and tuition-supply token acceptance steady across terms",
    primaryMetric: "cross_network_acceptance_ratio", distributionModel: "TermCategorical+Beta",
    processRule: "Semester-bound voucher issuance and canteen settlement",
    baseSupplyWeight: 0.94, baseReserveRatio: 0.95, baseTrustAnchor: 0.88,
    baseVelocityFactor: 0.98, baseFeeBps: 150, baseDigitalAccess: 0.68, clusterAffinity: 2,
  },
  {
    name: "RepairTokens", sector: SEC_TOKEN_NETWORK, lockedCore: true,
    objective: "Circulate durable workshop credits without excessive hoarding",
    primaryMetric: "token_hoard_ratio", distributionModel: "Weibull+Lognormal",
    processRule: "Bilateral tool-repair invoicing and spare-parts clearing",
    baseSupplyWeight: 0.89, baseReserveRatio: 0.88, baseTrustAnchor: 0.83,
    baseVelocityFactor: 1.11, baseFeeBps: 195, baseDigitalAccess: 0.59, clusterAffinity: 3,
  },
  {
    name: "TokenMints", sector: SEC_MINT_RESERVE, lockedCore: false,
    objective: "Enforce reserve-linked and trust-linked issuance ceilings",
    primaryMetric: "reserve_coverage_ratio", distributionModel: "DeterministicCap+Poisson",
    processRule: "Minting against verified vault backing",
    baseSupplyWeight: 1.35, baseReserveRatio: 1.02, baseTrustAnchor: 0.90,
    baseVelocityFactor: 0.85, baseFeeBps: 120, baseDigitalAccess: 0.86, clusterAffinity: 4,
  },
  {
    name: "ReserveVaults", sector: SEC_MINT_RESERVE, lockedCore: false,
    objective: "Protect national-currency backing against redemption runs",
    primaryMetric: "reserve_coverage_ratio", distributionModel: "Beta+HeavyTailShock",
    processRule: "Segregated reserve custody and freeze mitigation",
    baseSupplyWeight: 1.30, baseReserveRatio: 1.08, baseTrustAnchor: 0.92,
    baseVelocityFactor: 0.72, baseFeeBps: 110, baseDigitalAccess: 0.88, clusterAffinity: 5,
  },
  {
    name: "MerchantNetworks", sector: SEC_COMMERCE, lockedCore: false,
    objective: "Preserve retail acceptance under trust hysteresis",
    primaryMetric: "refused_payment_ratio", distributionModel: "BetaHysteresis+Poisson",
    processRule: "Collective merchant sign-in/exit threshold rules",
    baseSupplyWeight: 1.21, baseReserveRatio: 0.83, baseTrustAnchor: 0.79,
    baseVelocityFactor: 1.38, baseFeeBps: 205, baseDigitalAccess: 0.75, clusterAffinity: 6,
  },
  {
    name: "FarmerCooperatives", sector: SEC_COMMERCE, lockedCore: false,
    objective: "Smooth seasonal agricultural token inflows and bulk redemptions",
    primaryMetric: "redemption_run_peak_unit", distributionModel: "Lognormal+SeasonalWave",
    processRule: "Pooled harvest input buying and crop redemption",
    baseSupplyWeight: 1.14, baseReserveRatio: 0.89, baseTrustAnchor: 0.80,
    baseVelocityFactor: 1.02, baseFeeBps: 215, baseDigitalAccess: 0.41, clusterAffinity: 7,
  },
  {
    name: "SchoolCanteens", sector: SEC_COMMERCE, lockedCore: false,
    objective: "Ensure low-friction daily micro-payments for students and staff",
    primaryMetric: "refused_payment_ratio", distributionModel: "PoissonMicroTx",
    processRule: "High-count small-ticket clearing during school weeks",
    baseSupplyWeight: 0.86, baseReserveRatio: 0.93, baseTrustAnchor: 0.87,
    baseVelocityFactor: 1.29, baseFeeBps: 145, baseDigitalAccess: 0.65, clusterAffinity: 8,
  },
  {
    name: "RepairWorkshops", sector: SEC_COMMERCE, lockedCore: false,
    objective: "Convert spare-part bills across local supply chains",
    primaryMetric: "cross_network_acceptance_ratio", distributionModel: "GammaService+Lognormal",
    processRule: "Cross-sector acceptance of market and farm tokens",
    baseSupplyWeight: 0.92, baseReserveRatio: 0.85, baseTrustAnchor: 0.82,
    baseVelocityFactor: 1.14, baseFeeBps: 190, baseDigitalAccess: 0.56, clusterAffinity: 9,
  },
  {
    name: "ClearingHouses", sector: SEC_CLEARING, lockedCore: false,
    objective: "Settle inter-network token balances with bounded lag",
    primaryMetric: "settlement_lag_tick", distributionModel: "GammaQueue",
    processRule: "Batch netting across the four core token networks",
    baseSupplyWeight: 1.16, baseReserveRatio: 0.97, baseTrustAnchor: 0.89,
    baseVelocityFactor: 1.08, baseFeeBps: 135, baseDigitalAccess: 0.91, clusterAffinity: 0,
  },
  {
    name: "ConversionDesks", sector: SEC_REDEMPTION, lockedCore: false,
    objective: "Execute national-currency redemptions under tiered fee schedules",
    primaryMetric: "conversion_fee_unit", distributionModel: "CategoricalTier+Poisson",
    processRule: "Tiered fee and discount computation per redemption ticket",
    baseSupplyWeight: 1.12, baseReserveRatio: 0.94, baseTrustAnchor: 0.85,
    baseVelocityFactor: 0.91, baseFeeBps: 240, baseDigitalAccess: 0.78, clusterAffinity: 1,
  },
  {
    name: "TrustCouncils", sector: SEC_TRUST_GOV, lockedCore: false,
    objective: "Anchor governance credibility and mediate shock communication",
    primaryMetric: "trust_index_ratio", distributionModel: "HeavyTailJump+AR1",
    processRule: "Periodic reserve disclosure and trust index calibration",
    baseSupplyWeight: 0.82, baseReserveRatio: 1.00, baseTrustAnchor: 0.93,
    baseVelocityFactor: 0.78, baseFeeBps: 105, baseDigitalAccess: 0.83, clusterAffinity: 2,
  },
  {
    name: "AcceptanceRegistries", sector: SEC_TRUST_GOV, lockedCore: false,
    objective: "Track active accepting merchants and enforce re-entry hysteresis",
    primaryMetric: "cross_network_acceptance_ratio", distributionModel: "BetaThreshold",
    processRule: "Registry update whenever trust crosses exit/re-entry bands",
    baseSupplyWeight: 0.88, baseReserveRatio: 0.92, baseTrustAnchor: 0.86,
    baseVelocityFactor: 0.96, baseFeeBps: 130, baseDigitalAccess: 0.80, clusterAffinity: 3,
  },
  {
    name: "PayrollDesks", sector: SEC_WALLET_FLOW, lockedCore: false,
    objective: "Disburse partial token wages without triggering conversion overload",
    primaryMetric: "token_velocity_ratio", distributionModel: "PeriodicSpike+Lognormal",
    processRule: "Scheduled payroll tranches into household wallets",
    baseSupplyWeight: 1.27, baseReserveRatio: 0.87, baseTrustAnchor: 0.81,
    baseVelocityFactor: 1.41, baseFeeBps: 175, baseDigitalAccess: 0.73, clusterAffinity: 4,
  },
  {
    name: "DemurrageRules", sector: SEC_WALLET_FLOW, lockedCore: false,
    objective: "Apply holding decay to stimulate velocity while monitoring trust drag",
    primaryMetric: "token_hoard_ratio", distributionModel: "WeibullDecay",
    processRule: "Periodic demurrage assessment on idle balances",
    baseSupplyWeight: 0.95, baseReserveRatio: 0.90, baseTrustAnchor: 0.74,
    baseVelocityFactor: 1.46, baseFeeBps: 165, baseDigitalAccess: 0.69, clusterAffinity: 5,
  },
  {
    name: "WalletOperators", sector: SEC_WALLET_FLOW, lockedCore: false,
    objective: "Route mobile token transfers with low settlement friction",
    primaryMetric: "settlement_lag_tick", distributionModel: "GammaLatency+Poisson",
    processRule: "Instant digital ledger posting for connected accounts",
    baseSupplyWeight: 1.06, baseReserveRatio: 0.91, baseTrustAnchor: 0.84,
    baseVelocityFactor: 1.35, baseFeeBps: 140, baseDigitalAccess: 0.94, clusterAffinity: 6,
  },
  {
    name: "QRTerminals", sector: SEC_WALLET_FLOW, lockedCore: false,
    objective: "Reduce checkout latency for digitally connected stalls",
    primaryMetric: "cross_network_acceptance_ratio", distributionModel: "BetaAccess+Poisson",
    processRule: "QR authorization stratified by cluster connectivity",
    baseSupplyWeight: 0.97, baseReserveRatio: 0.89, baseTrustAnchor: 0.83,
    baseVelocityFactor: 1.31, baseFeeBps: 155, baseDigitalAccess: 0.92, clusterAffinity: 7,
  },
  {
    name: "FraudWatchers", sector: SEC_TRUST_GOV, lockedCore: false,
    objective: "Contain counterfeit token waves before merchant confidence collapses",
    primaryMetric: "trust_index_ratio", distributionModel: "PoissonWave+BetaDetect",
    processRule: "Serial verification and quarantine under D5 attacks",
    baseSupplyWeight: 0.84, baseReserveRatio: 0.96, baseTrustAnchor: 0.89,
    baseVelocityFactor: 0.82, baseFeeBps: 125, baseDigitalAccess: 0.85, clusterAffinity: 8,
  },
  {
    name: "DisputeMediators", sector: SEC_TRUST_GOV, lockedCore: false,
    objective: "Shorten post-refusal recovery time across local trade networks",
    primaryMetric: "median_recovery_tick", distributionModel: "GammaResolution",
    processRule: "Structured arbitration for contested token tenders",
    baseSupplyWeight: 0.80, baseReserveRatio: 0.94, baseTrustAnchor: 0.87,
    baseVelocityFactor: 0.87, baseFeeBps: 130, baseDigitalAccess: 0.71, clusterAffinity: 9,
  },
  {
    name: "ExpiryAuditors", sector: SEC_TRUST_GOV, lockedCore: false,
    objective: "Account for expired and decayed tokens with zero ledger leakage",
    primaryMetric: "token_hoard_ratio", distributionModel: "WeibullLifetime",
    processRule: "Batch expiry retirement reconciled against supply ledger",
    baseSupplyWeight: 0.83, baseReserveRatio: 0.98, baseTrustAnchor: 0.88,
    baseVelocityFactor: 0.89, baseFeeBps: 115, baseDigitalAccess: 0.77, clusterAffinity: 0,
  },
  {
    name: "PriceBoards", sector: SEC_CLEARING, lockedCore: false,
    objective: "Publish transparent local-to-national conversion discounts",
    primaryMetric: "small_holder_discount_ratio", distributionModel: "LognormalSpread",
    processRule: "Public posting of effective discount by ticket bracket",
    baseSupplyWeight: 0.91, baseReserveRatio: 0.91, baseTrustAnchor: 0.85,
    baseVelocityFactor: 1.07, baseFeeBps: 160, baseDigitalAccess: 0.79, clusterAffinity: 1,
  },
  {
    name: "BarterBoards", sector: SEC_CLEARING, lockedCore: false,
    objective: "Absorb overflow trades when token refusal spikes during shocks",
    primaryMetric: "refused_payment_ratio", distributionModel: "PoissonFallback",
    processRule: "Secondary in-kind matching when token acceptance drops",
    baseSupplyWeight: 0.87, baseReserveRatio: 0.84, baseTrustAnchor: 0.78,
    baseVelocityFactor: 0.94, baseFeeBps: 170, baseDigitalAccess: 0.52, clusterAffinity: 2,
  },
  {
    name: "ExchangeRateKeepers", sector: SEC_REDEMPTION, lockedCore: false,
    objective: "Adjust conversion fee bands when reserve stress intensifies",
    primaryMetric: "small_holder_discount_ratio", distributionModel: "CategoricalBand+Jump",
    processRule: "Dynamic spread maintenance across small and bulk tickets",
    baseSupplyWeight: 1.04, baseReserveRatio: 0.95, baseTrustAnchor: 0.84,
    baseVelocityFactor: 0.90, baseFeeBps: 230, baseDigitalAccess: 0.81, clusterAffinity: 3,
  },
  {
    name: "LiquidityPools", sector: SEC_CLEARING, lockedCore: false,
    objective: "Provide short-term clearing buffers between surplus and deficit networks",
    primaryMetric: "settlement_lag_tick", distributionModel: "GammaBuffer",
    processRule: "Internal liquidity bridges (non-issuance internal transfers)",
    baseSupplyWeight: 1.19, baseReserveRatio: 0.99, baseTrustAnchor: 0.86,
    baseVelocityFactor: 1.15, baseFeeBps: 145, baseDigitalAccess: 0.87, clusterAffinity: 4,
  },
  {
    name: "LedgerAuditors", sector: SEC_MINT_RESERVE, lockedCore: false,
    objective: "Verify triple-ledger zero-residual invariants every cycle",
    primaryMetric: "reserve_coverage_ratio", distributionModel: "DeterministicCheck",
    processRule: "Independent reconciliation of token, reserve, and payment ledgers",
    baseSupplyWeight: 0.85, baseReserveRatio: 1.05, baseTrustAnchor: 0.94,
    baseVelocityFactor: 0.76, baseFeeBps: 100, baseDigitalAccess: 0.90, clusterAffinity: 5,
  },
  {
    name: "HouseholdWallets", sector: SEC_WALLET_FLOW, lockedCore: false,
    objective: "Balance everyday spending, precautionary hoarding, and small redemptions",
    primaryMetric: "small_holder_discount_ratio", distributionModel: "Lognormal+Weibull",
    processRule: "Small-ticket household spending and redemption decisions",
    baseSupplyWeight: 1.29, baseReserveRatio: 0.82, baseTrustAnchor: 0.77,
    baseVelocityFactor: 1.26, baseFeeBps: 225, baseDigitalAccess: 0.54, clusterAffinity: 6,
  },
  {
    name: "SeasonalMarkets", sector: SEC_COMMERCE, lockedCore: false,
    objective: "Handle periodic festival and harvest spending surges cleanly",
    primaryMetric: "token_velocity_ratio", distributionModel: "SeasonalPoisson+Lognormal",
    processRule: "Cyclical market peaks coupled to cluster demand",
    baseSupplyWeight: 1.22, baseReserveRatio: 0.86, baseTrustAnchor: 0.80,
    baseVelocityFactor: 1.36, baseFeeBps: 200, baseDigitalAccess: 0.61, clusterAffinity: 7,
  },
  {
    name: "LocalGovDesks", sector: SEC_MINT_RESERVE, lockedCore: false,
    objective: "Anchor municipal fee acceptance and reserve stabilization backstops",
    primaryMetric: "median_recovery_tick", distributionModel: "BetaPolicy+Gamma",
    processRule: "Municipal voucher redemption floor and crisis backstop",
    baseSupplyWeight: 1.09, baseReserveRatio: 1.03, baseTrustAnchor: 0.91,
    baseVelocityFactor: 0.88, baseFeeBps: 115, baseDigitalAccess: 0.84, clusterAffinity: 8,
  },
  {
    name: "RedemptionQueues", sector: SEC_REDEMPTION, lockedCore: false,
    objective: "Meter mass redemption waves without exhausting reserve vaults",
    primaryMetric: "redemption_failure_ratio", distributionModel: "ParetoSurge+GammaQueue",
    processRule: "FIFO/tiered queue throttling during liquidity stress",
    baseSupplyWeight: 1.15, baseReserveRatio: 0.92, baseTrustAnchor: 0.76,
    baseVelocityFactor: 0.84, baseFeeBps: 255, baseDigitalAccess: 0.74, clusterAffinity: 9,
  },
];

// Explicit directed sector-to-sector route lookup (no hash-based topology).
function classifyProcessRoute(srcSector: number, dstSector: number, sameCluster: boolean): number {
  // Mint/Reserve <-> TokenNetwork & Redemption
  if (srcSector === SEC_MINT_RESERVE && (dstSector === SEC_TOKEN_NETWORK || dstSector === SEC_REDEMPTION)) {
    return ROUTE_RESERVE;
  }
  if (dstSector === SEC_MINT_RESERVE && (srcSector === SEC_REDEMPTION || srcSector === SEC_TRUST_GOV)) {
    return ROUTE_RESERVE;
  }
  // Wallets & Commerce -> Token Networks / Commerce (payment routes)
  if (
    (srcSector === SEC_WALLET_FLOW || srcSector === SEC_COMMERCE || srcSector === SEC_TOKEN_NETWORK) &&
    (dstSector === SEC_COMMERCE || dstSector === SEC_TOKEN_NETWORK)
  ) {
    return ROUTE_PAYMENT;
  }
  // Clearing bridges Token Networks, Commerce, and Wallets
  if (
    srcSector === SEC_CLEARING &&
    (dstSector === SEC_TOKEN_NETWORK || dstSector === SEC_COMMERCE || dstSector === SEC_REDEMPTION)
  ) {
    return ROUTE_CLEARING;
  }
  if (dstSector === SEC_CLEARING && (srcSector === SEC_TOKEN_NETWORK || srcSector === SEC_WALLET_FLOW)) {
    return ROUTE_CLEARING;
  }
  // Redemption path: Wallets/Commerce/TokenNetwork -> ConversionDesks/RedemptionQueues
  if (
    dstSector === SEC_REDEMPTION &&
    (srcSector === SEC_WALLET_FLOW || srcSector === SEC_COMMERCE || srcSector === SEC_TOKEN_NETWORK)
  ) {
    return ROUTE_REDEMPTION;
  }
  // Trust governance -> Commerce, TokenNetworks, Mint, Clearing
  if (
    srcSector === SEC_TRUST_GOV &&
    (dstSector === SEC_COMMERCE || dstSector === SEC_TOKEN_NETWORK || dstSector === SEC_CLEARING)
  ) {
    return ROUTE_TRUST;
  }
  // Local intra-cluster wallet-to-wallet settlement
  if (srcSector === SEC_WALLET_FLOW && dstSector === SEC_WALLET_FLOW && sameCluster) {
    return ROUTE_PAYMENT;
  }
  return ROUTE_NONE;
}

export function buildJiaoziRegistry(): JiaoziRegistry {
  const roles: RoleSpec[] = [];
  for (let fam = 0; fam < NUM_ROLE_FAMILIES; fam++) {
    const f = ROLE_FAMILIES[fam];
    for (let tier = 0; tier < NUM_ROLES_PER_FAMILY; tier++) {
      const idx = fam * NUM_ROLES_PER_FAMILY + tier;
      const id = `R${String(idx).padStart(3, "0")}`;
      const tierLabel = TIER_LABELS[tier];
      roles.push({
        id,
        familyIndex: fam,
        tierIndex: tier,
        familyName: f.title,
        name: `${f.title}_${tierLabel}`,
        jobdesk: `${tierLabel} ${f.title} executes ${f.verb} in S46 federation tier ${tier + 1}`,
        authority: `${f.authority}:tier_${tier + 1}`,
        action: `${f.verb}_${tierLabel.toLowerCase()}`,
      });
    }
  }

  const ecosystems: EcosystemSpec[] = ECOSYSTEM_DEFS.map((def, idx) => ({
    ...def,
    id: `ECO_${String(idx).padStart(2, "0")}`,
    index: idx,
  }));

  const entityIds: string[] = new Array<string>(NUM_ENTITIES);
  const entityRole = new Uint16Array(NUM_ENTITIES);
  const entityEco = new Uint8Array(NUM_ENTITIES);
  const entityCluster = new Uint8Array(NUM_ENTITIES);
  const entitySector = new Uint8Array(NUM_ENTITIES);
  const entLiquidity = new Float64Array(NUM_ENTITIES);
  const entTrustPrior = new Float64Array(NUM_ENTITIES);
  const entFeeSensitivity = new Float64Array(NUM_ENTITIES);
  const entDigitalAccess = new Float64Array(NUM_ENTITIES);
  const entVelocityPropensity = new Float64Array(NUM_ENTITIES);
  const entLiquidityInt = new Int32Array(NUM_ENTITIES);
  const entTrustInt = new Int32Array(NUM_ENTITIES);

  const roleUsageCounts = new Uint16Array(NUM_ROLES);
  const ecosystemEntityCounts = new Uint16Array(NUM_ECOSYSTEMS);

  // Assign 1,020 entities deterministically: 34 per ecosystem, cyclic coverage over 330 roles (>= 3x each).
  for (let i = 0; i < NUM_ENTITIES; i++) {
    const ecoIdx = Math.floor(i / ENTITIES_PER_ECOSYSTEM);
    const localIdx = i % ENTITIES_PER_ECOSYSTEM;
    const roleIdx = i % NUM_ROLES;
    const eco = ecosystems[ecoIdx];
    const clusterIdx = (eco.clusterAffinity + Math.floor(localIdx / 4)) % NUM_CLUSTERS;

    entityIds[i] = `ENT_${String(i).padStart(4, "0")}`;
    entityEco[i] = ecoIdx;
    entityRole[i] = roleIdx;
    entityCluster[i] = clusterIdx;
    entitySector[i] = eco.sector;

    roleUsageCounts[roleIdx]++;
    ecosystemEntityCounts[ecoIdx]++;

    const tierFrac = (roleIdx % NUM_ROLES_PER_FAMILY) / (NUM_ROLES_PER_FAMILY - 1);
    const localWave = ((localIdx * 7 + ecoIdx * 3) % 17) / 16.0;

    const liq = eco.baseSupplyWeight * (0.72 + 0.42 * tierFrac + 0.14 * localWave);
    const trust = Math.min(0.98, Math.max(0.45, eco.baseTrustAnchor - 0.08 * localWave + 0.06 * tierFrac));
    const feeSens = Math.min(1.5, Math.max(0.4, (eco.baseFeeBps / 180.0) * (0.85 + 0.30 * (1.0 - tierFrac))));
    const digAcc = Math.min(0.99, Math.max(0.12, eco.baseDigitalAccess + 0.12 * (tierFrac - 0.5) - 0.06 * (clusterIdx % 3)));
    const velProp = eco.baseVelocityFactor * (0.84 + 0.32 * localWave);

    entLiquidity[i] = liq;
    entTrustPrior[i] = trust;
    entFeeSensitivity[i] = feeSens;
    entDigitalAccess[i] = digAcc;
    entVelocityPropensity[i] = velProp;
    entLiquidityInt[i] = Math.round(liq * 1000);
    entTrustInt[i] = Math.round(trust * 1000);
  }

  // Build explicit 1020 x 1020 directed route matrix from sector topology and cluster membership.
  const routeMatrix = new Uint8Array(NUM_ENTITIES * NUM_ENTITIES);
  for (let i = 0; i < NUM_ENTITIES; i++) {
    const si = entitySector[i];
    const ci = entityCluster[i];
    const rowOff = i * NUM_ENTITIES;
    for (let j = 0; j < NUM_ENTITIES; j++) {
      if (i === j) {
        routeMatrix[rowOff + j] = ROUTE_NONE;
      } else {
        routeMatrix[rowOff + j] = classifyProcessRoute(si, entitySector[j], ci === entityCluster[j]);
      }
    }
  }

  return {
    roles,
    ecosystems,
    entityIds,
    entityRole,
    entityEco,
    entityCluster,
    entitySector,
    entLiquidity,
    entTrustPrior,
    entFeeSensitivity,
    entDigitalAccess,
    entVelocityPropensity,
    entLiquidityInt,
    entTrustInt,
    routeMatrix,
    roleUsageCounts,
    ecosystemEntityCounts,
  };
}

export interface RegistryAuditResult {
  entitiesOk: boolean;
  rolesOk: boolean;
  ecosystemsOk: boolean;
  unusedRoles: number;
  minRoleUsage: number;
  maxRoleUsage: number;
  minEcoEntities: number;
  maxEcoEntities: number;
  activeRoutePairs: number;
  noRoutePairs: number;
}

export function verifyJiaoziRegistry(reg: JiaoziRegistry): RegistryAuditResult {
  let unusedRoles = 0;
  let minRoleUsage = 1_000_000;
  let maxRoleUsage = 0;
  for (let r = 0; r < NUM_ROLES; r++) {
    const cnt = reg.roleUsageCounts[r];
    if (cnt === 0) unusedRoles++;
    if (cnt < minRoleUsage) minRoleUsage = cnt;
    if (cnt > maxRoleUsage) maxRoleUsage = cnt;
  }

  let minEcoEntities = 1_000_000;
  let maxEcoEntities = 0;
  for (let e = 0; e < NUM_ECOSYSTEMS; e++) {
    const cnt = reg.ecosystemEntityCounts[e];
    if (cnt < minEcoEntities) minEcoEntities = cnt;
    if (cnt > maxEcoEntities) maxEcoEntities = cnt;
  }

  let activeRoutePairs = 0;
  let noRoutePairs = 0;
  for (let i = 0; i < NUM_ENTITIES; i++) {
    const rowOff = i * NUM_ENTITIES;
    for (let j = 0; j < NUM_ENTITIES; j++) {
      if (i === j) continue;
      if (reg.routeMatrix[rowOff + j] === ROUTE_NONE) {
        noRoutePairs++;
      } else {
        activeRoutePairs++;
      }
    }
  }

  return {
    entitiesOk: reg.entityIds.length === NUM_ENTITIES,
    rolesOk: reg.roles.length === NUM_ROLES && unusedRoles === 0 && minRoleUsage >= 3,
    ecosystemsOk: reg.ecosystems.length === NUM_ECOSYSTEMS && minEcoEntities === ENTITIES_PER_ECOSYSTEM && maxEcoEntities === ENTITIES_PER_ECOSYSTEM,
    unusedRoles,
    minRoleUsage,
    maxRoleUsage,
    minEcoEntities,
    maxEcoEntities,
    activeRoutePairs,
    noRoutePairs,
  };
}
