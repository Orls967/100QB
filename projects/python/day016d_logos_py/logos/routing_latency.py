"""Routing node latency propagation (D8_RoutingLatency) and remote session delay."""

from __future__ import annotations

from dataclasses import dataclass
import math
import numpy as np


@dataclass
class RoutingLatencyProfile:
    base_delay_tick: float
    congestion_delay_tick: float
    total_delay_tick: float
    sla_breach_prob: float


def compute_routing_latency(
    pending_requests: int,
    node_capacity: int,
    disruption_delay: float,
    coord_cost_tick: float,
    is_remote_node: bool,
) -> RoutingLatencyProfile:
    """Compute synthetic routing delay across interpreter coordination hubs."""
    load_ratio = pending_requests / max(1, node_capacity)
    base = 0.4 + (0.35 if is_remote_node else 0.0) + coord_cost_tick
    cong = 0.85 * min(6.0, load_ratio * 1.4) + disruption_delay
    total = base + cong
    breach = min(0.98, max(0.01, 1.0 - math.exp(-0.18 * max(0.0, total - 2.0))))
    return RoutingLatencyProfile(
        base_delay_tick=base,
        congestion_delay_tick=cong,
        total_delay_tick=total,
        sla_breach_prob=breach,
    )


def verify_routing_latency_fixtures() -> bool:
    """Verify routing delay increases monotonically with disruption delay and queue load."""
    low = compute_routing_latency(10, 20, 0.0, 0.0, False)
    high = compute_routing_latency(40, 20, 3.5, 0.5, True)
    return (
        math.isfinite(low.total_delay_tick)
        and math.isfinite(high.total_delay_tick)
        and high.total_delay_tick > low.total_delay_tick
        and high.sla_breach_prob > low.sla_breach_prob
    )
