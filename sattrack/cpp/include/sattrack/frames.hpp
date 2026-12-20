#pragma once
#include "sattrack/vec3.hpp"

namespace sattrack {

struct Geodetic {
    double lat = 0.0;  // rad
    double lon = 0.0;  // rad
    double alt = 0.0;  // km above WGS-84
    static Geodetic from_degrees(double lat_deg, double lon_deg, double alt_km = 0.0);
    double lat_deg() const;
    double lon_deg() const;
};

struct LookAngles {
    double azimuth = 0.0;     // rad, from north clockwise
    double elevation = 0.0;   // rad
    double range_km = 0.0;
    double range_rate = 0.0;  // km/s, positive receding
};

StateVector teme_to_ecef(const StateVector& teme, double jd_ut1);
Vec3 geodetic_to_ecef(const Geodetic& g);
Geodetic ecef_to_geodetic(const Vec3& r);
LookAngles look_angles(const Geodetic& observer, const Vec3& r_ecef, const Vec3& v_ecef = {});
double doppler_shift(double freq_hz, double range_rate_km_s);

}  // namespace sattrack
