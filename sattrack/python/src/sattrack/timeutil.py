"""Time utilities: Julian dates and Greenwich Mean Sidereal Time.

UTC is used as an approximation of UT1 (|UT1-UTC| < 0.9 s), which is
adequate for TLE-level accuracy.
"""
from __future__ import annotations

import math
from datetime import datetime, timedelta, timezone

from .constants import DEG2RAD, TWO_PI

JD_J2000 = 2451545.0
JD_UNIX_EPOCH = 2440587.5


def julian_date(dt: datetime) -> float:
    """Julian date of a datetime. Naive datetimes are treated as UTC."""
    if dt.tzinfo is None:
        dt = dt.replace(tzinfo=timezone.utc)
    return JD_UNIX_EPOCH + dt.timestamp() / 86400.0


def jd_from_calendar(year: int, month: int, day: int,
                     hour: int = 0, minute: int = 0, second: float = 0.0) -> float:
    """Julian date from calendar components (Vallado Alg. 14, 1900-2100)."""
    return (367.0 * year
            - math.floor(7 * (year + math.floor((month + 9) / 12.0)) * 0.25)
            + math.floor(275 * month / 9.0)
            + day + 1721013.5
            + ((second / 60.0 + minute) / 60.0 + hour) / 24.0)


def datetime_from_jd(jd: float) -> datetime:
    return datetime(1970, 1, 1, tzinfo=timezone.utc) + timedelta(days=jd - JD_UNIX_EPOCH)


def gmst(jd_ut1: float) -> float:
    """Greenwich Mean Sidereal Time [rad], IAU-82 (Vallado `gstime`)."""
    tut1 = (jd_ut1 - JD_J2000) / 36525.0
    temp = (-6.2e-6 * tut1 ** 3 + 0.093104 * tut1 ** 2
            + (876600.0 * 3600.0 + 8640184.812866) * tut1 + 67310.54841)  # seconds
    temp = math.fmod(temp * DEG2RAD / 240.0, TWO_PI)
    if temp < 0.0:
        temp += TWO_PI
    return temp


def tle_epoch_to_jd(epoch_year: int, epoch_day: float) -> float:
    """Convert TLE epoch (2-digit year, fractional day-of-year) to JD."""
    year = epoch_year + (2000 if epoch_year < 57 else 1900)
    return jd_from_calendar(year, 1, 1) + epoch_day - 1.0
