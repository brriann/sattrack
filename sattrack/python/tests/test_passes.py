from datetime import datetime, timedelta, timezone

from conftest import ISS_L1, ISS_L2
from sattrack.frames import Geodetic
from sattrack.passes import find_passes, ground_track
from sattrack.propagator import J2Propagator
from sattrack.tle import parse_tle

START = datetime(2008, 9, 20, 12, 0, tzinfo=timezone.utc)


def test_passes_are_consistent():
    prop = J2Propagator(parse_tle(ISS_L1, ISS_L2))
    obs = Geodetic.from_degrees(38.9, -77.0, 0.0)
    passes = find_passes(prop, obs, START, START + timedelta(days=1), min_elevation_deg=10)
    assert 2 <= len(passes) <= 8      # LEO: a handful of visible passes per day
    for p in passes:
        assert p.aos < p.tca < p.los
        assert 10.0 <= p.max_elevation_deg <= 90.0
        assert timedelta(0) < p.duration < timedelta(minutes=15)
    for a, b in zip(passes, passes[1:]):
        assert a.los < b.aos


def test_ground_track_bounds():
    prop = J2Propagator(parse_tle(ISS_L1, ISS_L2))
    pts = ground_track(prop, START, 95, 60)
    assert len(pts) == 96
    lats = [g.lat_deg for _, g in pts]
    assert max(lats) <= 52.0 and min(lats) >= -52.0   # bounded by inclination
    assert max(lats) > 45 and min(lats) < -45
    assert all(300 < g.alt < 450 for _, g in pts)
