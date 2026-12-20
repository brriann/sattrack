#include <cmath>

#include "sattrack/sattrack.hpp"
#include "test_framework.hpp"

using namespace sattrack;

TEST_CASE("frames: equator / prime meridian") {
    Vec3 r = geodetic_to_ecef({0, 0, 0});
    CHECK_NEAR(r.x, kAWgs84, 1e-9);
    CHECK_NEAR(r.y, 0.0, 1e-9);
    CHECK_NEAR(r.z, 0.0, 1e-9);
}

TEST_CASE("frames: geodetic round trip") {
    struct P { double lat, lon, alt; };
    for (P p : {P{0, 0, 0}, P{45, 90, 1.5}, P{-33.9, 151.2, 0.05}, P{89.999, -45, 400},
                P{-90, 0, 10}, P{10, 179.9, 35786}}) {
        Geodetic back = ecef_to_geodetic(geodetic_to_ecef(Geodetic::from_degrees(p.lat, p.lon, p.alt)));
        CHECK_NEAR(back.lat_deg(), p.lat, 1e-9);
        if (std::fabs(p.lat) < 90) CHECK_NEAR(back.lon_deg(), p.lon, 1e-9);
        CHECK_NEAR(back.alt, p.alt, 1e-6);
    }
}

TEST_CASE("frames: TEME to ECEF rotation") {
    double jd = 2451545.0;
    StateVector e = teme_to_ecef({{7000, 0, 0}, {0, 0, 0}}, jd);
    double lon = std::fmod(std::atan2(e.r.y, e.r.x) + kTwoPi, kTwoPi);
    CHECK_NEAR(lon, std::fmod(kTwoPi - gmst(jd), kTwoPi), 1e-12);
    CHECK_NEAR(norm(e.v), kOmegaEarth * 7000.0, 1e-12);
}

TEST_CASE("frames: zenith look angle") {
    Geodetic obs = Geodetic::from_degrees(40, -105, 1.6);
    LookAngles la = look_angles(obs, geodetic_to_ecef(Geodetic::from_degrees(40, -105, 500)));
    CHECK_NEAR(la.elevation * kRad2Deg, 90.0, 1e-6);
    CHECK_NEAR(la.range_km, 498.4, 1e-6);
}

TEST_CASE("frames: cardinal azimuths") {
    Geodetic obs = Geodetic::from_degrees(0, 0, 0);
    LookAngles east = look_angles(obs, geodetic_to_ecef(Geodetic::from_degrees(0, 1, 300)));
    LookAngles north = look_angles(obs, geodetic_to_ecef(Geodetic::from_degrees(1, 0, 300)));
    CHECK_NEAR(east.azimuth * kRad2Deg, 90.0, 1e-6);
    CHECK(north.azimuth * kRad2Deg < 1e-6 || north.azimuth * kRad2Deg > 360 - 1e-6);
}

TEST_CASE("frames: Doppler sign") {
    CHECK(doppler_shift(437e6, -7.0) > 0);
    CHECK(doppler_shift(437e6, 7.0) < 0);
}
