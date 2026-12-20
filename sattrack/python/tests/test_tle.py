import math

import pytest

from conftest import ISS_L1, ISS_L2, SAMPLE_TLE
from sattrack.tle import TLEError, load_tle_file, parse_tle, tle_checksum


def test_checksum():
    assert tle_checksum(ISS_L1) == 7
    assert tle_checksum(ISS_L2) == 7


def test_parse_fields():
    t = parse_tle(ISS_L1, ISS_L2, "ISS")
    assert t.satnum == "25544"
    assert math.degrees(t.inclination) == pytest.approx(51.6416)
    assert math.degrees(t.raan) == pytest.approx(247.4627)
    assert t.eccentricity == pytest.approx(0.0006703)
    assert t.bstar == pytest.approx(-0.11606e-4)
    assert t.ndot == pytest.approx(-0.00002182)
    assert t.period_minutes == pytest.approx(1440 / 15.72125391, rel=1e-9)


def test_bad_checksum_rejected():
    bad = ISS_L1[:68] + "0"
    with pytest.raises(TLEError):
        parse_tle(bad, ISS_L2)
    parse_tle(bad, ISS_L2, verify_checksum=False)  # allowed when disabled


def test_mismatched_satnum():
    with pytest.raises(TLEError):
        parse_tle(ISS_L1, ISS_L2.replace("25544", "25545"), verify_checksum=False)


def test_load_file():
    tles = load_tle_file(SAMPLE_TLE)
    assert len(tles) == 1 and tles[0].name == "ISS (ZARYA)"
