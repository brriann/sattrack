import math

import pytest

from conftest import ISS_L1, ISS_L2
from sattrack.propagator import J2Propagator
from sattrack.tle import parse_tle


@pytest.fixture
def prop():
    return J2Propagator(parse_tle(ISS_L1, ISS_L2, "ISS"))


def test_semi_major_axis_reasonable(prop):
    # ISS in 2008: ~350 km altitude -> a ~ 6725 km
    assert 6700 < prop.a0 < 6760


def test_radius_and_speed_at_epoch(prop):
    r, v = prop.propagate_minutes(0.0)
    rmag, vmag = math.hypot(*r), math.hypot(*v)
    assert 6700 < rmag < 6760
    assert 7.6 < vmag < 7.8


def test_raan_regression_rate(prop):
    # ISS nodal regression is about -5 deg/day
    assert math.degrees(prop.raan_dot * 1440) == pytest.approx(-5.0, abs=0.3)


def test_period_returns_near_start(prop):
    r0, _ = prop.propagate_minutes(0.0)
    r1, _ = prop.propagate_minutes(prop.tle.period_minutes)
    # J2 drift moves the satellite only a few tens of km per orbit
    assert math.dist(r0, r1) < 150


def test_against_reference_sgp4(prop):
    sgp4_api = pytest.importorskip("sgp4.api")
    sat = sgp4_api.Satrec.twoline2rv(ISS_L1, ISS_L2, sgp4_api.WGS72)
    for t in (0.0, 90.0, 720.0, 1440.0):
        err, r_ref, _ = sat.sgp4_tsince(t)
        assert err == 0
        r, _ = prop.propagate_minutes(t)
        # starter algorithm: within 20 km of SGP4 over one day for ISS
        assert math.dist(r, r_ref) < 20.0


@pytest.mark.parametrize("t,expected", [
    (0.0, (4086.455271, -995.011831, 5251.074686, 2.510976330, 7.254965650, -0.583143036)),
    (720.0, (837.435183, -5440.407535, 3874.051060, 5.332434075, 3.743488827, 4.095438619)),
])
def test_golden_values_shared_with_cpp(prop, t, expected):
    # Same numbers are asserted in cpp/tests/test_propagator.cpp
    r, v = prop.propagate_minutes(t)
    assert r == pytest.approx(expected[:3], abs=1e-5)
    assert v == pytest.approx(expected[3:], abs=1e-8)
