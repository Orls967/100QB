# SPEC: `day013c_nagare_c` — Nagare Synthetic Liquidity, Collateral & Clearing Federation

> **Status**: LOCKED (pre-run). All hypotheses (`C25`–`C31`), thresholds, and parameters are fixed prior to full simulation execution. Any post-hoc deviations are recorded transparently without altering thresholds.
> **Disclaimer**: 100% synthetic domain model. Not real market data, not a risk/pricing model, not financial advice.

## 1. Upscale Table (`day013b` -> `day013c`)

| Metric | `day013b` (Actual) | Target (`>= x1.25` / `+25%`) | `day013c` Locked | Ratio |
|---|---:|---:|---:|---:|
| Ecosystems | 50 | >= 60 (+20% comp.) | **60** | 1.20x |
| Entities / Ecosystem | 34 | >= 36 | **36** | 1.06x |
| Total Entities | 1,700 | >= 2,125 | **2,160** | **1.271x** |
| Canonical Roles | 550 | >= 688 | **720** | **1.309x** |
| Directed Pairs / Scenario | 2,888,300 | >= 3,610,375 | **4,663,440** | **1.615x** |
| Time Steps | 1,032 | >= 1,290 | **1,290** | **1.250x** |
| Factorial Scenarios | 168,750 | >= 210,938 | **225,000** | **1.333x** |
| Stages | 274 | >= 343 | **343** | **1.252x** |
| A Priori Criteria | 38 | >= 48 | **48** | **1.263x** |
| Valid XML SVGs | 14,800 | >= 18,500 | **19,000** | **1.284x** |
| Logical Manifest Entries | 183,910 | >= 229,888 | **244,439** | **1.329x** |
| Logical C11 Lines | 5,685 | >= 7,107 | **>= 7,300** | **>= 1.284x** |
| Explanation Theory Points | 60+ | >= 76 | **>= 78** | **>= 1.300x** |
| Peak RSS | 45.64 MB | <= 1,024 MB | **<= 256 MB** | <= 0.25x |

**Deviation Note**: Ecosystems scale from 50 to 60 (+20%), compensated by increasing entities per ecosystem from 34 to 36 so total entities reach 2,160 (+27.1%) and directed pairs reach 4,663,440 (+61.5%).

---

## 2. Domain Architecture: Synthetic Liquidity, Collateral & Clearing

- **Flow Unit**: `1 unit` = 1 synthetic liquidity unit (`int64_t` integer accounting).
- **Exact Audited Conservation Ledger** (per scenario & per entity, zero-tolerance integer equality):
  ```
  offered_liq == settled_liq + netted_liq + rejected_liq + lost_liq + buffered_liq
  ```
  where:
  - `offered_liq`: Total synthetic liquidity units offered across all `4,663,440` directed entity pairs.
  - `settled_liq`: Liquidity settled cleanly via cash/RTGS/repo/clearing rails.
  - `netted_liq`: Liquidity offset/rolled via bilateral or multilateral netting / collateral transformation.
  - `rejected_liq`: Liquidity blocked by counterparty exposure limits, collateral grade mismatch, or margin/contract rules.
  - `lost_liq`: Liquidity absorbed by collateral haircuts, fire-sale discounts, or rule-based settlement defaults.
  - `buffered_liq`: Liquidity held in CCP initial/variation margin buffers or settlement queues.

---

## 3. Factorial Grid (`225,000` Scenarios)

`10` Disruptions × `20` Collateral/Credit Quality Regimes × `5` Funding/Price Regimes × `5` Clearing Capacities × `5` Margin/Contract Rules × `9` Policies = **`225,000` scenarios**.

### 3.1 Disruptions (`10`)
0. `D0_BaselineNormal` — Normal synthetic clearing conditions
1. `D1_RepoFreeze` — Short-term repo market liquidity withdrawal
2. `D2_CollateralDowngrade` — Broad synthetic collateral rating cliff
3. `D3_CcpMarginSpike` — Procyclical initial margin call surge
4. `D4_RtgsOutage` — Partial payment rail settlement congestion/outage
5. `D5_FxSwapSqueeze` — Cross-currency funding basis dislocation
6. `D6_SovereignStress` — Sovereign bond haircut & yield shock
7. `D7_BankRunSynthetic` — Retail & wholesale deposit outflow shock
8. `D8_FireSaleCascade` — Multi-segment collateral liquidation spiral
9. `D9_SystemicCompound` — Compound multi-channel liquidity & margin stress

### 3.2 Collateral / Credit Quality Regimes (`20`, `Q00`–`Q19`)
20 discrete regimes spanning `grade_floor` (0–95), `base_haircut_bps` (50–4800 bps), `volatility_bps` (80–3200 bps), and `tier1_share_pct` (95% down to 18%).

### 3.3 Funding / Price Regimes (`5`, `F0`–`F4`)
0. `F0_Accommodative` (50 bps), `F1_Neutral` (200 bps), `F2_Tight` (425 bps), `F3_Stressed` (700 bps), `F4_CrisisSpread` (1150 bps).

### 3.4 Clearing & Settlement Capacities (`5`, `K0`–`K4`)
0. `K0_Constrained` (0.68x), `K1_Moderate` (0.85x), `K2_Standard` (1.00x), `K3_Expanded` (1.20x), `K4_Elastic` (1.42x).

### 3.5 Margin & Contract Rules (`5`, `M0`–`M4`)
0. `M0_Uncollateralized` (loose bilateral, high default loss)
1. `M1_BilateralCsa` (bilateral credit support annex)
2. `M2_CentralCleared` (mandatory CCP novation & multilateral netting)
3. `M3_RingFenced` (strict counterparty exposure caps & segregation)
4. `M4_CountercyclicalCap` (haircut floors + procyclicality dampener)

### 3.6 Federation Policies (`9`, `P0`–`P8`)
0. `P0_LaissezFaire` — Control without intervention
1. `P1_CentralBankRepo` — Central bank standing repo / lender-of-last-resort window
2. `P2_MultilateralNetting` — Mandatory cross-segment multilateral netting compression
3. `P3_HaircutFloor` — Countercyclical collateral haircut floor & dampener
4. `P4_ExposureCap` — Strict bilateral & sector counterparty exposure limits
5. `P5_MarginBuffer` — Pre-funded liquidity & variation margin buffer pool
6. `P6_CollateralUpgrade` — Coordinated collateral transformation / securities lending
7. `P7_EmergencySwapLine` — Cross-currency & cross-border liquidity swap bridge
8. `P8_BalancedPackage` — Integrated balanced liquidity, netting, buffer & swap package

---

## 4. 60 Segment Ecosystems (`E00`–`E59`, 36 Entities Each = 2,160 Entities)

`E00_OvernightRepo`, `E01_TermRepo`, `E02_CommercialPaper`, `E03_TreasuryBills`, `E04_GovBondsShort`, `E05_GovBondsLong`, `E06_CorpBondsIG`, `E07_CorpBondsHY`, `E08_CoveredBonds`, `E09_MortgageBackedSyn`, `E10_AssetBackedSyn`, `E11_MoneyMarketFunds`, `E12_InterbankDeposits`, `E13_FxSpot`, `E14_FxSwaps`, `E15_CrossCurrencyBasis`, `E16_InterestRateSwaps`, `E17_CreditDefaultSwapSyn`, `E18_EquityCash`, `E19_EquityIndexFutures`, `E20_EquityOptions`, `E21_CommodityEnergy`, `E22_CommodityMetals`, `E23_CommodityAgri`, `E24_CarbonAllowances`, `E25_CentralCounterparty`, `E26_SecuritiesDepository`, `E27_PaymentSystemRtgs`, `E28_RetailPaymentRails`, `E29_CentralBankFacility`, `E30_SovereignDebtOffice`, `E31_PensionFunds`, `E32_InsuranceGeneral`, `E33_InsuranceLife`, `E34_SovereignWealth`, `E35_MutualFunds`, `E36_EtfMarketMakers`, `E37_HedgeFundsSyn`, `E38_PrimeBrokerage`, `E39_SecuritiesLending`, `E40_CollateralTransformation`, `E41_TradeRepository`, `E42_ClearingMembers`, `E43_CustodyBanks`, `E44_RetailBanks`, `E45_CorporateBanks`, `E46_CooperativeBanks`, `E47_MicrofinanceInstitutions`, `E48_DevelopmentBanks`, `E49_ExportCreditAgencies`, `E50_TradeFinance`, `E51_FactoringReceivables`, `E52_LeasingFinance`, `E53_FintechLending`, `E54_DigitalAssetVenuesSyn`, `E55_StablecoinReservesSyn`, `E56_CreditBureaus`, `E57_RatingProvidersSyn`, `E58_Supervisors`, `E59_ResolutionAuthorities`.

Each ecosystem defines distinct: `tenor_days`, `base_haircut_bps`, `exposure_limit_bps`, `default_loss_bps`, `netting_affinity`, `collateral_tier`, `rtgs_dependency`, and `benchmark_settled_pct`.

## 5. 720 Canonical Roles (`R000`–`R719`)
`60` segment families × `12` functional roles (`LiquidityProvider`, `LiquidityTaker`, `CollateralAgent`, `ClearingBroker`, `MarginController`, `NettingOperator`, `SettlementOfficer`, `RiskMonitor`, `RepoDesk`, `TreasuryAllocator`, `CustodyVerifier`, `ResolutionLiaison`) = `720` canonical roles, each assigned to exactly `3` entities (`720 × 3 = 2,160`), each with a unique deterministic jobdesk string.

---

## 6. Statistical Audit Rules & SE-Floor

- **Stochastic Sentinel Replications**: Sentinel scenarios run `N=48` independent stochastic replications (`NgXoshiro256`, unique seed per replication) applying bounded per-entity liquidity/haircut/limit perturbations (`±6%` liquidity, `±120 bps` haircut, `±5%` limit).
- **SE-Floor Rule (`SE_FLOOR_REL = 1e-9`)**:
  - For every statistical hypothesis test, compute sample `mean`, `sd`, `se = sd / sqrt(N)`, `t_stat = (mean - h0) / se`, and Cohen's `effect_size = (mean - h0) / sd`.
  - If `se < SE_FLOOR_REL * (fabs(mean) + 1e-12)`, the metric is **determined by construction** (zero real variance); its status MUST be `"hampa"`, NEVER `"tercapai"`.
- **Replication Convergence (`C46`)**: Compare `N=24` vs `N=48` sentinel replication means; relative drift must be `<= 2.0%`.

---

## 7. Locked Hypotheses (`C25`–`C31`)

All thresholds are locked before full execution:

- **`C25` (Falsifiable)**: Under `D1_RepoFreeze` + `P1_CentralBankRepo`, mean `settled_ratio` exceeds `P0_LaissezFaire` by at least `+0.06` (`t > 3.0`, `d > 0.8`).
- **`C26` (Falsifiable)**: Under `D3_CcpMarginSpike` + `P3_HaircutFloor`, mean `lost_ratio` is lower than `P0_LaissezFaire` by at least `0.025` (`t < -3.0`, `d < -0.8`).
- **`C27` (Falsifiable)**: Under `D8_FireSaleCascade` + `P2_MultilateralNetting`, mean `netted_ratio` exceeds `P0_LaissezFaire` by at least `+0.05` (`t > 3.0`, `d > 0.8`).
- **`C28` (Falsifiable)**: Under `D9_SystemicCompound` + `P8_BalancedPackage`, `contagion_index` is lower than `P0_LaissezFaire` by at least `0.08` (`t < -3.0`).
- **`C29` (Falsifiable)**: Under `D5_FxSwapSqueeze` + `P7_EmergencySwapLine`, `settled_ratio` for FX/cross-currency segments exceeds `P0_LaissezFaire` by at least `+0.04` (`t > 3.0`).
- **`C30` (Falsifiable)**: `P8_BalancedPackage` achieves higher mean `settled_ratio` than `P4_ExposureCap` across `D0`–`D9` (`diff > +0.02`, `t > 2.5`) because strict exposure caps reject more trades under stress.
- **`C31` (Negative Control — Null Expected)**: Under `D0_BaselineNormal` with `Q00` (highest collateral quality) and `K4_Elastic`, `P5_MarginBuffer` vs `P0_LaissezFaire` difference in `lost_ratio` has `|diff| < 0.015` (no spurious effect when baseline loss is negligible).

---

## 8. 20-Column CSV Schema (`scenarios_all.csv`)

`scenario_id,disruption,quality,funding,capacity,contract,policy,offered_liq,settled_liq,netted_liq,rejected_liq,lost_liq,buffered_liq,settled_ratio,netted_ratio,rejected_ratio,lost_ratio,contagion_index,clearing_latency,ledger_ok`

---

## 9. Stages (`S001`–`S343`) & Criteria (`C01`–`C48`)

- **343 Stages**:
  - `S001`–`S020`: Core setup, RNG, registry (60 ecos, 720 roles, 2,160 entities), pair topology & bitmap.
  - `S021`–`S080`: 60 Ecosystem benchmark & rule validations (1 per ecosystem).
  - `S081`–`S140`: 60 Role-family flow & liquidity conservation checks.
  - `S141`–`S200`: 60 Contagion, collateral haircut, netting, RTGS, and margin sub-model checks.
  - `S201`–`S260`: Factorial slice validations across disruptions, quality regimes, funding, capacities, contracts, policies.
  - `S261`–`S310`: Stochastic sentinel replications (`N=24`, `N=48`), SE-floor audits, effect sizes, and convergence.
  - `S311`–`S343`: Artifact generation (`scenarios_all.csv`, 30 samples, 19,000 SVGs, `nagare_gallery.html`, `trace_all_013c.csv`, `ecosystems.csv`, `audits.json`, `results.json`) & verification.
- **48 Criteria (`C01`–`C48`)**:
  - `C01`–`C12`: Scale targets (entities, roles, ecosystems, pairs, steps, scenarios, stages, criteria, SVGs, manifest, logical C lines, peak RSS <= 1 GB).
  - `C13`–`C20`: Exact ledger conservation, zero missing/self pairs, zero uninitialized/NaN/Inf, deterministic dual-run hash parity, thread-count invariance (`1/2/4/8/10`), `-O0` vs `-O2` hash parity, SE-floor negative control in `selftest`, holed-pair negative control in `selftest`.
  - `C21`–`C24`: 60 unique ecosystem rules, 720 unique role jobdesks, `scenarios_all.csv` 225,000 rows × 20 cols, SVG XML & <= 15 KB validation.
  - `C25`–`C31`: Locked hypotheses (`C25`–`C30`) + negative control (`C31`).
  - `C32`–`C41`: Policy & disruption domain invariants (haircut monotonicity, capacity ordering, RTGS outage latency impact, CCP netting compression, sovereign stress impact, etc.).
  - `C42`–`C48`: `C42` partial-run repro (first 180 rows match full run), `C43` `merge_scenarios.py` verify, `C44` `bundle_svgs.py` verify, `C45` stochastic sentinel nonzero variance, `C46` `N=24` vs `N=48` convergence (<= 2%), `C47` pre-run `SPEC.md` FNV-1a lock hash recorded, `C48` `nagare_gallery.html` & `trace_all_013c.csv` integrity.
