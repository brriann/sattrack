"""Reference-frame conversions: TEME -> ECEF -> geodetic, and topocentric look angles.

TEME -> ECEF uses GMST only (polar motion neglected), consistent with
TLE-level accuracy.
"""
from __future__ import annotations

import math
from dataclasses import dataclass
from typing import Tuple

from .constants import A_WGS84, E2_WGS84, OMEGA_EARTH, RAD2DEG, DEG2RAD, TWO_PI
from .timeutil import gmst

Vec3 = Tuple[float, float, float]


@dataclass(frozen=True)
class Geodetic:
    lat: float   # rad
    lon: float   # rad, [-pi, pi]
    alt: float   # km above WGS-84 ellipsoid

    @classmethod
    def from_degrees(cls, lat_deg: float, lon_deg: float, alt_km: float = 0.0) -> "Geodetic":
        return cls(lat_deg * DEG2RAD, lon_deg * DEG2RAD, alt_km)

    @property
    def lat_deg(self) -> float:
        return self.lat * RAD2DEG

    @property
    def lon_deg(self) -> float:
        return self.lon * RAD2DEG


@dataclass(frozen=True)
class LookAngles:
    azimuth: float      # rad, from north, clockwise
    elevation: float    # rad
    range_km: float
    range_rate: float   # km/s (positive = receding)

    @property
    def az_deg(self) -> float:
        return self.azimuth * RAD2DEG

    @property
    def el_deg(self) -> float:
        return self.elevation * RAD2DEG


def teme_to_ecef(r: Vec3, v: Vec3, jd_ut1: float) -> Tuple[Vec3, Vec3]:
    g = gmst(jd_ut1)
    c, s = math.cos(g), math.sin(g)
    re = (c * r[0] + s * r[1], -s * r[0] + c * r[1], r[2])
    vr = (c * v[0] + s * v[1], -s * v[0] + c * v[1], v[2])
    # subtract omega x r_ecef
    ve = (vr[0] + OMEGA_EARTH * re[1], vr[1] - OMEGA_EARTH * re[0], vr[2])
    return re, ve


def geodetic_to_ecef(g: Geodetic) -> Vec3:
    sl, cl = math.sin(g.lat), math.cos(g.lat)
    n = A_WGS84 / math.sqrt(1.0 - E2_WGS84 * sl * sl)
    return ((n + g.alt) * cl * math.cos(g.lon),
            (n + g.alt) * cl * math.sin(g.lon),
            (n * (1.0 - E2_WGS84) + g.alt) * sl)


def ecef_to_geodetic(r: Vec3, tol: float = 1e-12) -> Geodetic:
    x, y, z = r
    lon = math.atan2(y, x)
    p = math.hypot(x, y)
    lat = math.atan2(z, p * (1.0 - E2_WGS84))
    alt = 0.0
    for _ in range(20):
        sl = math.sin(lat)
        n = A_WGS84 / math.sqrt(1.0 - E2_WGS84 * sl * sl)
        # well conditioned at all latitudes (including the poles)
        alt = p * math.cos(lat) + z * sl - A_WGS84 * math.sqrt(1.0 - E2_WGS84 * sl * sl)
        new_lat = math.atan2(z, p * (1.0 - E2_WGS84 * n / (n + alt)))
        if abs(new_lat - lat) < tol:
            lat = new_lat
            break
        lat = new_lat
    sl = math.sin(lat)
    alt = p * math.cos(lat) + z * sl - A_WGS84 * math.sqrt(1.0 - E2_WGS84 * sl * sl)
    return Geodetic(lat, lon, alt)


def look_angles(observer: Geodetic, r_ecef: Vec3, v_ecef: Vec3 = (0.0, 0.0, 0.0)) -> LookAngles:
    """Azimuth/elevation/range of a target (ECEF km, km/s) seen from *observer*."""
    o = geodetic_to_ecef(observer)
    rho = (r_ecef[0] - o[0], r_ecef[1] - o[1], r_ecef[2] - o[2])
    sl, cl = math.sin(observer.lat), math.cos(observer.lat)
    so, co = math.sin(observer.lon), math.cos(observer.lon)
    east = -so * rho[0] + co * rho[1]
    north = -sl * co * rho[0] - sl * so * rho[1] + cl * rho[2]
    up = cl * co * rho[0] + cl * so * rho[1] + sl * rho[2]
    rng = math.sqrt(rho[0] ** 2 + rho[1] ** 2 + rho[2] ** 2)
    az = math.atan2(east, north) % TWO_PI
    el = math.asin(max(-1.0, min(1.0, up / rng)))
    rate = sum(rho[k] * v_ecef[k] for k in range(3)) / rng
    return LookAngles(az, el, rng, rate)


def doppler_shift(freq_hz: float, range_rate_km_s: float) -> float:
    """Received-frequency offset [Hz] for a downlink at *freq_hz*."""
    from .constants import C_KM_S
    return -freq_hz * range_rate_km_s / C_KM_S
