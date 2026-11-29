"""128-step invasion biosecurity simulation across 4 connected ecosystems and 192 entity-cohorts."""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import List, Optional

from config import (
    CONNECTIVITIES,
    ECOSYSTEMS,
    ECO_CORAL,
    ECO_FOREST,
    ECO_MANGROVE,
    ECO_SEAGRASS,
    ENV_REGIMES,
    INTRO_PATTERNS,
    N_ECOS,
    N_ENTITIES,
    N_STEPS,
    RESPONSE_TIMES,
    ROLES,
    ROLE_GRAZER,
    ROLE_HABITAT_BUILDER,
    ROLE_POLLINATOR,
    ROLE_PREDATOR,
    ROLE_PREY,
    ROLE_PRODUCER,
    ROLE_SEED_DISPERSER,
    STRATEGIES,
    SURVEILLANCES,
)
from entities_registry import ENTITIES_10J
from stats import FP_SCALE, abs64, clamp64, fp_div, fp_mul, jain_equity_fp, max64, min64


@dataclass(frozen=True)
class SimParams10j:
    intro_idx: int
    env_idx: int
    conn_idx: int
    surv_idx: int
    resp_idx: int
    strat_idx: int
    intro_mult_fp: int = FP_SCALE
    spread_mult_fp: int = FP_SCALE
    detect_shift_fp: int = 0
    record_trace: bool = False

    @staticmethod
    def default_for(pi: int, vi: int, ci: int, ui: int, li: int, bi: int) -> "SimParams10j":
        return SimParams10j(pi, vi, ci, ui, li, bi)


@dataclass
class Trace10j:
    total_native_fp: List[int] = field(default_factory=list)
    total_invader_fp: List[int] = field(default_factory=list)
    eco_native_fp: List[List[int]] = field(default_factory=lambda: [[] for _ in range(N_ECOS)])
    eco_invader_fp: List[List[int]] = field(default_factory=lambda: [[] for _ in range(N_ECOS)])


@dataclass
class EcoMetrics10j:
    native_final_fp: int = 0
    invader_final_fp: int = 0
    invader_peak_fp: int = 0
    detected_step: int = -1
    recovery_steps: int = 0
    primary_metric_fp: int = 0
    second_metric_fp: int = 0
    third_metric_fp: int = 0


@dataclass
class SimResult10j:
    establishment_prob_fp: int = 0
    mean_detection_step_fp: int = 0
    ecos_affected: int = 0
    spread_rate_fp: int = 0
    native_impact_fp: int = 0
    nontarget_impact_fp: int = 0
    reinvasion_count: int = 0
    action_cost_fp: int = 0
    mean_recovery_fp: int = 0
    total_native_fp: int = 0
    total_invader_fp: int = 0
    eco_equity_jain_fp: int = 0
    negative_states: int = 0
    eco: List[EcoMetrics10j] = field(default_factory=lambda: [EcoMetrics10j() for _ in range(N_ECOS)])
    trace: Optional[Trace10j] = None


# Precomputed flat entity tuples for fast inner-loop access in Python
_ENT_HOME = tuple(e.home_eco for e in ENTITIES_10J)
_ENT_ROLE = tuple(e.role_id for e in ENTITIES_10J)
_ENT_IS_NAT = tuple(e.status == "native" for e in ENTITIES_10J)
_ENT_INIT_BIO = tuple(e.init_biomass_fp for e in ENTITIES_10J)
_ENT_VULN_DIV25 = tuple(e.vulnerability_fp // 25 for e in ENTITIES_10J)
_ROLE_GROWTH_DIV4 = tuple(r.growth_fp // 4 for r in ROLES)
_ROLE_MORT_DIV4 = tuple(r.mort_fp // 4 for r in ROLES)
_ROLE_CAN_MIG = tuple(r.can_migrate for r in ROLES)
_ECO_BASE_CAP = tuple(e.base_cap_fp for e in ECOSYSTEMS)
_ECO_INV_CAP = tuple(e.base_cap_fp // 3 for e in ECOSYSTEMS)
_ECO_BIOTIC_RES = tuple(e.biotic_resist_fp for e in ECOSYSTEMS)


def run_biosecurity_sim(p: SimParams10j) -> SimResult10j:
    intro = INTRO_PATTERNS[p.intro_idx]
    env = ENV_REGIMES[p.env_idx]
    conn = CONNECTIVITIES[p.conn_idx]
    surv = SURVEILLANCES[p.surv_idx]
    resp = RESPONSE_TIMES[p.resp_idx]
    strat = STRATEGIES[p.strat_idx]

    bio = list(_ENT_INIT_BIO)
    cur_eco = list(_ENT_HOME)
    init_native_eco = [0, 0, 0, 0]
    init_hab_eco = [0, 0, 0, 0]
    init_recruit_eco = [0, 0, 0, 0]
    init_nursery_eco = [0, 0, 0, 0]

    for eid in range(N_ENTITIES):
        if _ENT_IS_NAT[eid]:
            he = _ENT_HOME[eid]
            r = _ENT_ROLE[eid]
            ib = _ENT_INIT_BIO[eid]
            init_native_eco[he] += ib
            if r == ROLE_HABITAT_BUILDER or r == ROLE_PRODUCER:
                init_hab_eco[he] += ib
            if r == ROLE_PRODUCER or r == ROLE_POLLINATOR or r == ROLE_SEED_DISPERSER:
                init_recruit_eco[he] += ib
            if r == ROLE_PREY or r == ROLE_PRODUCER:
                init_nursery_eco[he] += ib

    trace = Trace10j() if p.record_trace else None
    det_acc = [0, 0, 0, 0]
    detected_step = [-1, -1, -1, -1]
    established = [False, False, False, False]
    inv_peak = [0, 0, 0, 0]
    inv_spread_in = [0, 0, 0, 0]
    recov_step = [N_STEPS, N_STEPS, N_STEPS, N_STEPS]
    recovered = [False, False, False, False]

    nontarget_impact_fp = 0
    reinvasion_count = 0
    action_cost_fp = strat.budget_cost_fp

    eff_surv = clamp64(surv.coverage_fp + strat.surv_boost_fp + p.detect_shift_fp, 0, FP_SCALE)
    eff_corr = (conn.spread_rate_fp * (FP_SCALE - strat.corridor_clamp_fp)) // FP_SCALE
    eff_rem = clamp64(strat.removal_eff_fp + (eff_surv * 1500) // FP_SCALE, 0, 8500)

    intro_prop = intro.propagule_fp
    intro_entry = intro.entry_step
    intro_reinv = intro.reinvasion_rate_fp
    intro_target = intro.target_eco
    block = clamp64(strat.pathway_block_fp + strat.quarantine_fp // 3, 0, 9200)
    g_rate = (((1600 * env.invasibility_mul_fp) // FP_SCALE) * p.spread_mult_fp) // FP_SCALE
    nat_stress_div10 = env.native_stress_fp // 10
    hab_res_div5 = strat.habitat_resist_fp // 5
    nt_risk_eff_rem_div100 = ((strat.nontarget_risk_fp * eff_rem) // FP_SCALE) // 100
    eff_rem_div6 = eff_rem // 6
    q_div30 = strat.quarantine_fp // 30
    lag_steps = resp.lag_steps
    eff_corr_div12 = eff_corr // 12
    rec_thresh = [((init_native_eco[e] * 9200) // FP_SCALE) for e in range(4)]

    intro_ids = tuple(eid for eid in range(128, N_ENTITIES) if not _ENT_IS_NAT[eid])

    for step in range(N_STEPS):
        # 1. Entry & reinvasion
        is_entry = intro_prop > 0 and step == intro_entry
        is_reinv = intro_reinv > 0 and step > intro_entry and (step - intro_entry) % 24 == 0
        if is_entry or is_reinv:
            raw_prop = ((intro_prop if is_entry else intro_reinv * 10) * p.intro_mult_fp) // FP_SCALE
            for eid in intro_ids:
                e = _ENT_HOME[eid]
                if intro_target != -1 and intro_target != e:
                    continue
                resist = clamp64((_ECO_BIOTIC_RES[e] + strat.habitat_resist_fp) // 2, 0, 8000)
                net_prop = (((raw_prop * (FP_SCALE - block)) // FP_SCALE) * (FP_SCALE - resist)) // FP_SCALE
                if net_prop > 0:
                    bio[eid] += net_prop
                    if is_reinv and detected_step[e] >= 0:
                        reinvasion_count += 1

        # 2. Aggregate ecosystem native & invader biomass
        eco_nat = [0, 0, 0, 0]
        eco_inv = [0, 0, 0, 0]
        for eid in range(N_ENTITIES):
            e = cur_eco[eid]
            if _ENT_IS_NAT[eid]:
                eco_nat[e] += bio[eid]
            else:
                eco_inv[e] += bio[eid]

        for e in range(N_ECOS):
            inv_e = eco_inv[e]
            if inv_e >= 2000:
                established[e] = True
            if inv_e > inv_peak[e]:
                inv_peak[e] = inv_e
            if inv_e > 0 and detected_step[e] < 0 and eff_surv > 0:
                gain = (eff_surv * (200 if inv_e // 12 < 200 else inv_e // 12)) // FP_SCALE
                det_acc[e] += gain
                if det_acc[e] >= FP_SCALE:
                    detected_step[e] = step

        # Precompute per-eco constants for step 3
        eco_headroom_div40 = [
            max64(0, _ECO_BASE_CAP[e] + (_ECO_BASE_CAP[e] * hab_res_div5) // FP_SCALE - eco_nat[e]) // 40
            for e in range(4)
        ]
        eco_inv_ratio = [
            clamp64((eco_inv[e] * FP_SCALE) // max64(1, init_native_eco[e]), 0, FP_SCALE)
            for e in range(4)
        ]
        eco_active_ctrl = [
            detected_step[e] >= 0 and step >= detected_step[e] + lag_steps
            for e in range(4)
        ]
        eco_inv_headroom_div12 = [max64(0, _ECO_INV_CAP[e] - eco_inv[e]) // 12 for e in range(4)]

        # 3. Entity dynamics
        for eid in range(N_ENTITIES):
            e = cur_eco[eid]
            b = bio[eid]
            if _ENT_IS_NAT[eid]:
                r = _ENT_ROLE[eid]
                growth = (b * _ROLE_GROWTH_DIV4[r]) // FP_SCALE
                hr = eco_headroom_div40[e]
                gain = growth if growth < hr else hr
                mort = (b * (_ROLE_MORT_DIV4[r] + nat_stress_div10)) // FP_SCALE
                inv_loss = (((b * eco_inv_ratio[e]) // FP_SCALE) * _ENT_VULN_DIV25[eid]) // FP_SCALE
                nb = b + gain - mort - inv_loss
                if eco_active_ctrl[e] and eco_inv[e] > 200:
                    coll = (b * nt_risk_eff_rem_div100) // FP_SCALE
                    if coll > 0:
                        rem_avail = nb - 500
                        if rem_avail < 0:
                            rem_avail = 0
                        actual_coll = coll if coll < rem_avail else rem_avail
                        nb -= actual_coll
                        nontarget_impact_fp += actual_coll
                bio[eid] = 500 if nb < 500 else nb
            elif b > 0:
                resist = clamp64((_ECO_BIOTIC_RES[e] + strat.habitat_resist_fp) // 3, 0, 5000)
                net_g = (((b * g_rate) // FP_SCALE) * (FP_SCALE - resist)) // FP_SCALE
                hr = eco_inv_headroom_div12[e]
                gain = net_g if net_g < hr else hr
                nb = b + gain
                if eco_active_ctrl[e]:
                    rem = (nb * eff_rem_div6) // FP_SCALE
                    nb -= rem
                    action_cost_fp += rem // 20
                elif q_div30 > 0:
                    q_rem = (nb * q_div30) // FP_SCALE
                    nb -= q_rem
                    action_cost_fp += q_rem // 25
                nb -= (nb * 120) // FP_SCALE
                bio[eid] = 0 if nb < 0 else nb

        # 4. Cross-ecosystem spread & native migration
        if eff_corr > 0 and step % 8 == 0:
            for e in range(N_ECOS):
                if eco_inv[e] > 4000:
                    next_e = (e + 1) & 3
                    flux = (eco_inv[e] * eff_corr_div12) // FP_SCALE
                    if flux > 0:
                        target_id = 128 + next_e * 16 + 12
                        src_id = 128 + e * 16 + 12
                        src_q = bio[src_id] // 4
                        actual = flux if flux < src_q else src_q
                        if actual > 0:
                            bio[src_id] -= actual
                            bio[target_id] += actual
                            inv_spread_in[next_e] += actual
            even_phase = (step // 8) % 2 == 0
            for eid in range(N_ENTITIES):
                if _ENT_IS_NAT[eid] and _ROLE_CAN_MIG[_ENT_ROLE[eid]]:
                    cur_eco[eid] = (_ENT_HOME[eid] + 1) & 3 if even_phase else _ENT_HOME[eid]

        # 5. Recovery & trace
        step_nat = 0
        step_inv = 0
        s_eco_nat = [0, 0, 0, 0]
        s_eco_inv = [0, 0, 0, 0]
        for eid in range(N_ENTITIES):
            e = cur_eco[eid]
            b = bio[eid]
            if _ENT_IS_NAT[eid]:
                step_nat += b
                s_eco_nat[e] += b
            else:
                step_inv += b
                s_eco_inv[e] += b
        for e in range(N_ECOS):
            if established[e] and not recovered[e] and step > intro_entry + 4:
                if s_eco_inv[e] < 1500 and s_eco_nat[e] >= rec_thresh[e]:
                    recov_step[e] = step - intro_entry
                    recovered[e] = True
        if trace is not None:
            trace.total_native_fp.append(step_nat)
            trace.total_invader_fp.append(step_inv)
            for e in range(N_ECOS):
                trace.eco_native_fp[e].append(s_eco_nat[e])
                trace.eco_invader_fp[e].append(s_eco_inv[e])

    res = SimResult10j(
        nontarget_impact_fp=nontarget_impact_fp,
        reinvasion_count=reinvasion_count,
        action_cost_fp=action_cost_fp,
        trace=trace,
    )

    final_nat = [0, 0, 0, 0]
    final_inv = [0, 0, 0, 0]
    final_hab = [0, 0, 0, 0]
    final_recruit = [0, 0, 0, 0]
    final_nursery = [0, 0, 0, 0]
    final_ctrl = [0, 0, 0, 0]

    for eid in range(N_ENTITIES):
        b = bio[eid]
        if b < 0:
            res.negative_states += 1
        e = cur_eco[eid]
        if _ENT_IS_NAT[eid]:
            r = _ENT_ROLE[eid]
            final_nat[e] += b
            res.total_native_fp += b
            if r == ROLE_HABITAT_BUILDER or r == ROLE_PRODUCER:
                final_hab[e] += b
            if r == ROLE_PRODUCER or r == ROLE_POLLINATOR or r == ROLE_SEED_DISPERSER:
                final_recruit[e] += b
            if r == ROLE_PREY or r == ROLE_PRODUCER:
                final_nursery[e] += b
            if r == ROLE_GRAZER or r == ROLE_PREDATOR:
                final_ctrl[e] += b
        else:
            final_inv[e] += b
            res.total_invader_fp += b

    est_cnt = 0
    det_sum = 0
    det_cnt = 0
    rec_sum = 0
    total_init_nat = 0
    eco_norm = [0, 0, 0, 0]

    for e in range(N_ECOS):
        total_init_nat += init_native_eco[e]
        if established[e]:
            est_cnt += 1
        if detected_step[e] >= 0:
            det_sum += detected_step[e] * FP_SCALE
            det_cnt += 1
        rec = 0 if intro_prop == 0 else recov_step[e]
        rec_sum += rec
        eco_norm[e] = fp_div(final_nat[e], max64(1, init_native_eco[e]))

        em = EcoMetrics10j(
            native_final_fp=final_nat[e],
            invader_final_fp=final_inv[e],
            invader_peak_fp=inv_peak[e],
            detected_step=detected_step[e],
            recovery_steps=rec,
        )
        if e == ECO_MANGROVE:
            em.primary_metric_fp = clamp64(fp_div(inv_peak[e], _ECO_BASE_CAP[e] // 10), 0, FP_SCALE)
            em.second_metric_fp = fp_div(final_recruit[e], max64(1, init_recruit_eco[e]))
            em.third_metric_fp = max64(0, init_nursery_eco[e] - final_nursery[e])
        elif e == ECO_SEAGRASS:
            em.primary_metric_fp = fp_div(final_hab[e], max64(1, init_hab_eco[e]))
            em.second_metric_fp = fp_div(inv_peak[e], N_STEPS * 10)
            em.third_metric_fp = fp_div(final_inv[e], max64(1, final_nat[e]))
        elif e == ECO_CORAL:
            em.primary_metric_fp = FP_SCALE if established[e] else 0
            em.second_metric_fp = max64(0, FP_SCALE - fp_div(final_hab[e], max64(1, init_hab_eco[e])))
            em.third_metric_fp = fp_div(final_ctrl[e], max64(1, final_inv[e] + 10000))
        elif e == ECO_FOREST:
            em.primary_metric_fp = clamp64(fp_div(final_inv[e] + inv_peak[e] // 2, _ECO_BASE_CAP[e] // 8), 0, FP_SCALE)
            em.second_metric_fp = max64(0, FP_SCALE - fp_div(final_recruit[e], max64(1, init_recruit_eco[e])))
            em.third_metric_fp = inv_spread_in[e]
        res.eco[e] = em

    res.ecos_affected = est_cnt
    res.establishment_prob_fp = (est_cnt * FP_SCALE) // N_ECOS
    res.mean_detection_step_fp = det_sum // det_cnt if det_cnt > 0 else N_STEPS * FP_SCALE
    res.spread_rate_fp = (sum(inv_spread_in) + res.total_invader_fp // 4) // N_STEPS
    res.native_impact_fp = abs64(total_init_nat - res.total_native_fp)
    res.mean_recovery_fp = (rec_sum * FP_SCALE) // N_ECOS
    res.eco_equity_jain_fp = jain_equity_fp(eco_norm)
    return res
