"""Pass prediction and ground tracks."""
from __future__ import annotations

from dataclasses import dataclass
from datetime import datetime, timedelta
from typing import Callable, List, Optional, Tuple

from .constants import DEG2RAD, RAD2DEG
from .frames import Geodetic, ecef_to_geodetic, look_angles, teme_to_ecef
from .propagator import J2Propagator
from .timeutil import julian_date


@dataclass
class Pass:
    aos: datetime            # acquisition of signal (rise above mask)
    los: datetime            # loss of signal
    tca: datetime            # time of max elevation
    max_elevation_deg: float
    aos_azimuth_deg: float
    los_azimuth_deg: float

    @property
    def duration(self) -> timedelta:
        return self.los - self.aos


def _elevation_fn(prop: J2Propagator, observer: Geodetic) -> Callable[[datetime], Tuple[float, float]]:
    def f(t: datetime) -> Tuple[float, float]:
        jd = julian_date(t)
        r, v = prop.propagate_jd(jd)
        re, ve = teme_to_ecef(r, v, jd)
        la = look_angles(observer, re, ve)
        return la.elevation, la.azimuth
    return f


def _refine(f, t0: datetime, t1: datetime, mask: float, rising: bool, tol_s: float = 0.5) -> datetime:
    """Bisection for the mask crossing between t0 and t1."""
    while (t1 - t0).total_seconds() > tol_s:
        mid = t0 + (t1 - t0) / 2
        above = f(mid)[0] >= mask
        if above == rising:
            t1 = mid
        else:
            t0 = mid
    return t0 + (t1 - t0) / 2


def _refine_max(f, t0: datetime, t1: datetime, tol_s: float = 0.5) -> datetime:
    """Golden-section search for maximum elevation in [t0, t1]."""
    g = 0.6180339887498949
    while (t1 - t0).total_seconds() > tol_s:
        a = t1 - (t1 - t0) * g
        b = t0 + (t1 - t0) * g
        if f(a)[0] < f(b)[0]:
            t0 = a
        else:
            t1 = b
    return t0 + (t1 - t0) / 2


def find_passes(prop: J2Propagator, observer: Geodetic, start: datetime, end: datetime,
                min_elevation_deg: float = 10.0, step_s: float = 30.0) -> List[Pass]:
    f = _elevation_fn(prop, observer)
    mask = min_elevation_deg * DEG2RAD
    step = timedelta(seconds=step_s)
    passes: List[Pass] = []

    t = start
    el, az = f(t)
    in_pass = el >= mask
    aos: Optional[datetime] = start if in_pass else None
    aos_az = az
    max_el, tca = (el, t) if in_pass else (-1.0, start)

    while t < end:
        t_next = min(t + step, end)
        el_n, az_n = f(t_next)
        if not in_pass and el_n >= mask:
            aos = _refine(f, t, t_next, mask, rising=True)
            aos_az = f(aos)[1]
            in_pass, max_el, tca = True, el_n, t_next
        elif in_pass:
            if el_n > max_el:
                max_el, tca = el_n, t_next
            if el_n < mask:
                los = _refine(f, t, t_next, mask, rising=False)
                tca = _refine_max(f, max(aos, tca - step), min(los, tca + step))
                max_el = f(tca)[0]
                passes.append(Pass(aos, los, tca, max_el * RAD2DEG, aos_az * RAD2DEG, f(los)[1] * RAD2DEG))
                in_pass, aos = False, None
        t = t_next
    return passes


def ground_track(prop: J2Propagator, start: datetime, minutes: float,
                 step_s: float = 60.0) -> List[Tuple[datetime, Geodetic]]:
    out = []
    n = int(minutes * 60 / step_s) + 1
    for k in range(n):
        t = start + timedelta(seconds=k * step_s)
        jd = julian_date(t)
        r, v = prop.propagate_jd(jd)
        re, _ = teme_to_ecef(r, v, jd)
        out.append((t, ecef_to_geodetic(re)))
    return out
