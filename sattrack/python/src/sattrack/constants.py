"""Physical constants.

TLE/SGP4 element sets are generated with WGS-72 gravity constants, so the
propagator uses WGS-72. Geodetic conversions use the WGS-84 ellipsoid.
"""
import math

TWO_PI = 2.0 * math.pi
DEG2RAD = math.pi / 180.0
RAD2DEG = 180.0 / math.pi
MIN_PER_DAY = 1440.0
SEC_PER_DAY = 86400.0

# WGS-72 (gravity model used with TLEs)
MU_WGS72 = 398600.8          # km^3/s^2
RE_WGS72 = 6378.135          # km
J2_WGS72 = 0.001082616

# WGS-84 ellipsoid (geodetic conversions)
A_WGS84 = 6378.137           # km
F_WGS84 = 1.0 / 298.257223563
E2_WGS84 = F_WGS84 * (2.0 - F_WGS84)

OMEGA_EARTH = 7.292115146706979e-5   # rad/s (Vallado)
C_KM_S = 299792.458                  # speed of light
