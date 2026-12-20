#include "sattrack/frames.hpp"

#include <algorithm>
#include <cmath>

#include "sattrack/constants.hpp"
#include "sattrack/timeutil.hpp"

namespace sattrack {

Geodetic Geodetic::from_degrees(double lat_deg, double lon_deg, double alt_km) {
    return {lat_deg * kDeg2Rad, lon_deg * kDeg2Rad, alt_km};
}
double Geodetic::lat_deg() const { return lat * kRad2Deg; }
double Geodetic::lon_deg() const { return lon * kRad2Deg; }

StateVector teme_to_ecef(const StateVector& s, double jd_ut1) {
    double g = gmst(jd_ut1), c = std::cos(g), sn = std::sin(g);
    Vec3 r{c * s.r.x + sn * s.r.y, -sn * s.r.x + c * s.r.y, s.r.z};
    Vec3 vr{c * s.v.x + sn * s.v.y, -sn * s.v.x + c * s.v.y, s.v.z};
    Vec3 v{vr.x + kOmegaEarth * r.y, vr.y - kOmegaEarth * r.x, vr.z};  // minus omega x r
    return {r, v};
}

Vec3 geodetic_to_ecef(const Geodetic& g) {
    double sl = std::sin(g.lat), cl = std::cos(g.lat);
    double n = kAWgs84 / std::sqrt(1.0 - kE2Wgs84 * sl * sl);
    return {(n + g.alt) * cl * std::cos(g.lon), (n + g.alt) * cl * std::sin(g.lon),
            (n * (1.0 - kE2Wgs84) + g.alt) * sl};
}

Geodetic ecef_to_geodetic(const Vec3& r) {
    double lon = std::atan2(r.y, r.x);
    double p = std::hypot(r.x, r.y);
    double lat = std::atan2(r.z, p * (1.0 - kE2Wgs84));
    auto height = [&](double phi) {
        double s = std::sin(phi);
        return p * std::cos(phi) + r.z * s - kAWgs84 * std::sqrt(1.0 - kE2Wgs84 * s * s);
    };
    for (int k = 0; k < 20; ++k) {
        double sl = std::sin(lat);
        double n = kAWgs84 / std::sqrt(1.0 - kE2Wgs84 * sl * sl);
        double h = height(lat);
        double next = std::atan2(r.z, p * (1.0 - kE2Wgs84 * n / (n + h)));
        bool done = std::fabs(next - lat) < 1e-12;
        lat = next;
        if (done) break;
    }
    return {lat, lon, height(lat)};
}

LookAngles look_angles(const Geodetic& obs, const Vec3& r_ecef, const Vec3& v_ecef) {
    Vec3 rho = r_ecef - geodetic_to_ecef(obs);
    double sl = std::sin(obs.lat), cl = std::cos(obs.lat);
    double so = std::sin(obs.lon), co = std::cos(obs.lon);
    double east = -so * rho.x + co * rho.y;
    double north = -sl * co * rho.x - sl * so * rho.y + cl * rho.z;
    double up = cl * co * rho.x + cl * so * rho.y + sl * rho.z;
    LookAngles la;
    la.range_km = norm(rho);
    la.azimuth = std::atan2(east, north);
    if (la.azimuth < 0) la.azimuth += kTwoPi;
    la.elevation = std::asin(std::clamp(up / la.range_km, -1.0, 1.0));
    la.range_rate = dot(rho, v_ecef) / la.range_km;
    return la;
}

double doppler_shift(double freq_hz, double range_rate_km_s) {
    return -freq_hz * range_rate_km_s / kSpeedOfLight;
}

}  // namespace sattrack
