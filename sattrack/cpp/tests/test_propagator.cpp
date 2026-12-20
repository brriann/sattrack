#include <cmath>

#include "sattrack/sattrack.hpp"
#include "test_common.hpp"
#include "test_framework.hpp"

using namespace sattrack;
using namespace testdata;

TEST_CASE("propagator: ISS orbit geometry") {
    J2Propagator p(parse_tle(kIssL1, kIssL2));
    CHECK(p.semi_major_axis() > 6700 && p.semi_major_axis() < 6760);
    StateVector s = p.propagate_minutes(0.0);
    CHECK(norm(s.r) > 6700 && norm(s.r) < 6760);
    CHECK(norm(s.v) > 7.6 && norm(s.v) < 7.8);
}

TEST_CASE("propagator: RAAN regression about -5 deg/day") {
    J2Propagator p(parse_tle(kIssL1, kIssL2));
    CHECK_NEAR(p.raan_rate() * 1440.0 * kRad2Deg, -5.0, 0.3);
}

TEST_CASE("propagator: matches Python reference implementation") {
    // Golden values from python/src/sattrack (same algorithm); the Python suite
    // checks the same numbers, so both implementations stay in lock-step.
    J2Propagator p(parse_tle(kIssL1, kIssL2));
    struct G { double t, rx, ry, rz, vx, vy, vz; };
    for (G g : {G{0.0, 4086.455271, -995.011831, 5251.074686, 2.510976330, 7.254965650, -0.583143036},
                G{720.0, 837.435183, -5440.407535, 3874.051060, 5.332434075, 3.743488827, 4.095438619}}) {
        StateVector s = p.propagate_minutes(g.t);
        CHECK_NEAR(s.r.x, g.rx, 1e-5);
        CHECK_NEAR(s.r.y, g.ry, 1e-5);
        CHECK_NEAR(s.r.z, g.rz, 1e-5);
        CHECK_NEAR(s.v.x, g.vx, 1e-8);
        CHECK_NEAR(s.v.y, g.vy, 1e-8);
        CHECK_NEAR(s.v.z, g.vz, 1e-8);
    }
}

TEST_CASE("passes: consistency over one day") {
    J2Propagator p(parse_tle(kIssL1, kIssL2));
    Geodetic obs = Geodetic::from_degrees(38.9, -77.0, 0.0);
    double start = jd_from_calendar(2008, 9, 20, 12, 0, 0);
    auto ps = find_passes(p, obs, start, start + 1.0, 10.0);
    CHECK(ps.size() >= 2 && ps.size() <= 8);
    for (size_t i = 0; i < ps.size(); ++i) {
        CHECK(ps[i].aos_jd < ps[i].tca_jd && ps[i].tca_jd < ps[i].los_jd);
        CHECK(ps[i].max_elevation_deg >= 10.0 && ps[i].max_elevation_deg <= 90.0);
        CHECK(ps[i].duration_minutes() > 0 && ps[i].duration_minutes() < 15);
        if (i > 0) CHECK(ps[i - 1].los_jd < ps[i].aos_jd);
    }
}

TEST_CASE("ground track: bounded by inclination") {
    J2Propagator p(parse_tle(kIssL1, kIssL2));
    auto pts = ground_track(p, jd_from_calendar(2008, 9, 20, 12, 0, 0), 95, 60);
    CHECK(pts.size() == 96);
    double lo = 90, hi = -90;
    for (const auto& t : pts) {
        lo = std::fmin(lo, t.position.lat_deg());
        hi = std::fmax(hi, t.position.lat_deg());
        CHECK(t.position.alt > 300 && t.position.alt < 450);
    }
    CHECK(hi <= 52.0 && hi > 45.0);
    CHECK(lo >= -52.0 && lo < -45.0);
}
