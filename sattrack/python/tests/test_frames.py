import math

import pytest

from sattrack.constants import A_WGS84, OMEGA_EARTH
from sattrack.frames import (Geodetic, doppler_shift, ecef_to_geodetic, geodetic_to_ecef,
                             look_angles, teme_to_ecef)
from sattrack.timeutil import gmst


def test_equator_prime_meridian():
    assert geodetic_to_ecef(Geodetic(0, 0, 0)) == pytest.approx((A_WGS84, 0, 0))


@pytest.mark.parametrize("lat,lon,alt", [(0, 0, 0), (45, 90, 1.5), (-33.9, 151.2, 0.05),
                                         (89.999, -45, 400), (-90, 0, 10), (10, 179.9, 35786)])
def test_geodetic_roundtrip(lat, lon, alt):
    g = Geodetic.from_degrees(lat, lon, alt)
    back = ecef_to_geodetic(geodetic_to_ecef(g))
    assert back.lat_deg == pytest.approx(lat, abs=1e-9)
    if abs(lat) < 90:
        assert back.lon_deg == pytest.approx(lon, abs=1e-9)
    assert back.alt == pytest.approx(alt, abs=1e-6)


def test_teme_to_ecef_rotation():
    jd = 2451545.0
    g = gmst(jd)
    # a point on the TEME x-axis appears at longitude -GMST
    re, ve = teme_to_ecef((7000.0, 0, 0), (0, 0, 0), jd)
    lon = math.atan2(re[1], re[0]) % (2 * math.pi)
    assert lon == pytest.approx((-g) % (2 * math.pi), abs=1e-12)
    # inertially fixed point has ECEF speed omega * r
    assert math.hypot(*ve) == pytest.approx(OMEGA_EARTH * 7000.0)


def test_zenith_look_angle():
    obs = Geodetic.from_degrees(40.0, -105.0, 1.6)
    up = Geodetic.from_degrees(40.0, -105.0, 500.0)
    la = look_angles(obs, geodetic_to_ecef(up))
    assert la.el_deg == pytest.approx(90.0, abs=1e-6)
    assert la.range_km == pytest.approx(498.4, abs=1e-6)


def test_azimuth_cardinal_directions():
    obs = Geodetic.from_degrees(0.0, 0.0, 0.0)
    north = look_angles(obs, geodetic_to_ecef(Geodetic.from_degrees(1.0, 0.0, 300)))
    east = look_angles(obs, geodetic_to_ecef(Geodetic.from_degrees(0.0, 1.0, 300)))
    assert north.az_deg == pytest.approx(0.0, abs=1e-6) or north.az_deg == pytest.approx(360.0, abs=1e-6)
    assert east.az_deg == pytest.approx(90.0, abs=1e-6)
    assert north.el_deg > 0 and east.el_deg > 0


def test_doppler_sign():
    assert doppler_shift(437e6, -7.0) > 0   # approaching -> higher frequency
    assert doppler_shift(437e6, 7.0) < 0
