"""sattrack: satellite tracking from ephemeris (TLE) data.

Pure-Python reference implementation; mirrors the C++ library in ../cpp.
"""
from .tle import TLE, parse_tle, load_tle_file
from .propagator import J2Propagator
from .frames import (
    Geodetic,
    teme_to_ecef,
    ecef_to_geodetic,
    geodetic_to_ecef,
    look_angles,
)
from .timeutil import julian_date, gmst
from .passes import Pass, find_passes, ground_track

__version__ = "0.1.0"

__all__ = [
    "TLE", "parse_tle", "load_tle_file", "J2Propagator", "Geodetic",
    "teme_to_ecef", "ecef_to_geodetic", "geodetic_to_ecef", "look_angles",
    "julian_date", "gmst", "Pass", "find_passes", "ground_track",
]
