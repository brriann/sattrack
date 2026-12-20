import math
from datetime import datetime, timezone

import pytest

from sattrack.timeutil import gmst, jd_from_calendar, julian_date, tle_epoch_to_jd, datetime_from_jd


def test_j2000_epoch():
    assert julian_date(datetime(2000, 1, 1, 12, tzinfo=timezone.utc)) == pytest.approx(2451545.0, abs=1e-9)
    assert jd_from_calendar(2000, 1, 1, 12) == pytest.approx(2451545.0, abs=1e-9)


def test_calendar_matches_datetime():
    dt = datetime(2026, 12, 20, 6, 30, 15, tzinfo=timezone.utc)
    assert jd_from_calendar(2026, 12, 20, 6, 30, 15) == pytest.approx(julian_date(dt), abs=1e-8)


def test_jd_roundtrip():
    dt = datetime(2024, 2, 29, 23, 59, 59, tzinfo=timezone.utc)
    assert abs((datetime_from_jd(julian_date(dt)) - dt).total_seconds()) < 1e-3


def test_gmst_vallado_example_3_5():
    # Vallado Ex. 3-5: 1992-08-20 12:14:00 UT1 -> GMST = 152.578787886 deg
    jd = jd_from_calendar(1992, 8, 20, 12, 14, 0)
    assert math.degrees(gmst(jd)) == pytest.approx(152.578787886, abs=1e-6)


def test_tle_epoch():
    # 08264.51782528 -> 2008-09-20 12:25:40.104 UTC
    jd = tle_epoch_to_jd(8, 264.51782528)
    assert jd == pytest.approx(jd_from_calendar(2008, 9, 20, 12, 25, 40.104), abs=1e-7)
    assert tle_epoch_to_jd(99, 1.0) == pytest.approx(jd_from_calendar(1999, 1, 1), abs=1e-9)
