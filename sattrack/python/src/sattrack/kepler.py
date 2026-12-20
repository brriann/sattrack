"""Two-body (Keplerian) orbit algorithms."""
from __future__ import annotations

import math
from typing import Tuple

Vec3 = Tuple[float, float, float]


def solve_kepler(mean_anomaly: float, e: float, tol: float = 1e-12, max_iter: int = 50) -> float:
    """Solve M = E - e sin E for eccentric anomaly E (elliptic, Newton-Raphson)."""
    if not 0.0 <= e < 1.0:
        raise ValueError("solve_kepler supports elliptic orbits only (0 <= e < 1)")
    m = math.fmod(mean_anomaly, 2.0 * math.pi)
    E = m if e < 0.8 else math.pi
    for _ in range(max_iter):
        f = E - e * math.sin(E) - m
        dE = f / (1.0 - e * math.cos(E))
        E -= dE
        if abs(dE) < tol:
            break
    return E


def eccentric_to_true(E: float, e: float) -> float:
    return 2.0 * math.atan2(math.sqrt(1.0 + e) * math.sin(E / 2.0),
                            math.sqrt(1.0 - e) * math.cos(E / 2.0))


def elements_to_rv(a: float, e: float, i: float, raan: float, argp: float,
                   nu: float, mu: float) -> Tuple[Vec3, Vec3]:
    """Classical orbital elements -> inertial position/velocity (Vallado COE2RV)."""
    p = a * (1.0 - e * e)
    cnu, snu = math.cos(nu), math.sin(nu)
    r_pqw = (p * cnu / (1 + e * cnu), p * snu / (1 + e * cnu), 0.0)
    sq = math.sqrt(mu / p)
    v_pqw = (-sq * snu, sq * (e + cnu), 0.0)

    co, so = math.cos(raan), math.sin(raan)
    cw, sw = math.cos(argp), math.sin(argp)
    ci, si = math.cos(i), math.sin(i)
    rot = (
        (co * cw - so * sw * ci, -co * sw - so * cw * ci, so * si),
        (so * cw + co * sw * ci, -so * sw + co * cw * ci, -co * si),
        (sw * si, cw * si, ci),
    )

    def mul(v: Vec3) -> Vec3:
        return tuple(sum(rot[r][c] * v[c] for c in range(3)) for r in range(3))  # type: ignore

    return mul(r_pqw), mul(v_pqw)
