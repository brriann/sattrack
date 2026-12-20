#pragma once
// Physical constants. TLEs use WGS-72 gravity; geodetic conversions use WGS-84.

namespace sattrack {

constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;
constexpr double kDeg2Rad = kPi / 180.0;
constexpr double kRad2Deg = 180.0 / kPi;
constexpr double kMinPerDay = 1440.0;
constexpr double kSecPerDay = 86400.0;

// WGS-72 (gravity model used with TLEs)
constexpr double kMuWgs72 = 398600.8;   // km^3/s^2
constexpr double kReWgs72 = 6378.135;   // km
constexpr double kJ2Wgs72 = 0.001082616;

// WGS-84 ellipsoid
constexpr double kAWgs84 = 6378.137;    // km
constexpr double kFWgs84 = 1.0 / 298.257223563;
constexpr double kE2Wgs84 = kFWgs84 * (2.0 - kFWgs84);

constexpr double kOmegaEarth = 7.292115146706979e-5;  // rad/s
constexpr double kSpeedOfLight = 299792.458;          // km/s

}  // namespace sattrack
