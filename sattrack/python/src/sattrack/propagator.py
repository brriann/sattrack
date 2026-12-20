"""Analytic J2 secular propagator for TLE mean elements.

This is a deliberately simple *starter* algorithm, not SGP4:
  * recovers the Brouwer mean motion / semi-major axis from the TLE's Kozai
    mean motion (same as the SGP4 initialisation step),
  * applies first-order J2 secular rates to RAAN, argument of perigee and
    mean anomaly,
  * applies the TLE ndot/2 term as a quadratic drift in mean anomaly.
Short-period terms, drag on a/e and deep-space effects are ignored, so expect
errors of order 10 km at epoch growing with time versus SGP4. Use
``examples/compare_sgp4.py`` to quantify. Replacing this with a validated
SGP4 is milestone 2 (see docs/ROADMAP.md).
"""
from __future__ import annotations

import math
from datetime import datetime
from typing import Tuple

from .constants import J2_WGS72, MU_WGS72, RE_WGS72, TWO_PI, MIN_PER_DAY
from .kepler import eccentric_to_true, elements_to_rv, solve_kepler
from .timeutil import julian_date
from .tle import TLE

Vec3 = Tuple[float, float, float]


class J2Propagator:
    def __init__(self, tle: TLE):
        self.tle = tle
        e, i = tle.eccentricity, tle.inclination
        ke = 60.0 / math.sqrt(RE_WGS72 ** 3 / MU_WGS72)  # sqrt(mu) in er^1.5/min
        k2 = 0.5 * J2_WGS72
        cosi = math.cos(i)
        beta0 = math.sqrt(1.0 - e * e)
        a1 = (ke / tle.mean_motion) ** (2.0 / 3.0)
        d1 = 1.5 * k2 * (3 * cosi ** 2 - 1) / (a1 * a1 * beta0 ** 3)
        a0 = a1 * (1 - d1 / 3.0 - d1 * d1 - 134.0 / 81.0 * d1 ** 3)
        d0 = 1.5 * k2 * (3 * cosi ** 2 - 1) / (a0 * a0 * beta0 ** 3)
        self.n0 = tle.mean_motion / (1.0 + d0)             # rad/min (Brouwer)
        self.a0 = a0 / (1.0 - d0) * RE_WGS72               # km

        p = self.a0 * (1 - e * e)
        fac = J2_WGS72 * (RE_WGS72 / p) ** 2 * self.n0
        self.raan_dot = -1.5 * fac * cosi                                   # rad/min
        self.argp_dot = 0.75 * fac * (5 * cosi ** 2 - 1)                    # rad/min
        self.m_dot = self.n0 + 0.75 * fac * beta0 * (3 * cosi ** 2 - 1)     # rad/min
        self.ndot_term = tle.ndot * TWO_PI / MIN_PER_DAY ** 2               # rad/min^2

    def propagate_minutes(self, tsince: float) -> Tuple[Vec3, Vec3]:
        """Position [km] and velocity [km/s] in TEME, *tsince* minutes after epoch."""
        t = self.tle
        raan = t.raan + self.raan_dot * tsince
        argp = t.arg_perigee + self.argp_dot * tsince
        m = t.mean_anomaly + self.m_dot * tsince + self.ndot_term * tsince ** 2
        E = solve_kepler(m, t.eccentricity)
        nu = eccentric_to_true(E, t.eccentricity)
        return elements_to_rv(self.a0, t.eccentricity, t.inclination, raan, argp, nu, MU_WGS72)

    def propagate_jd(self, jd: float) -> Tuple[Vec3, Vec3]:
        return self.propagate_minutes((jd - self.tle.epoch_jd) * MIN_PER_DAY)

    def propagate(self, when: datetime) -> Tuple[Vec3, Vec3]:
        return self.propagate_jd(julian_date(when))
