#include <cmath>

#include "sattrack/sattrack.hpp"
#include "test_framework.hpp"

using namespace sattrack;

static const double kMu = 398600.4418;

TEST_CASE("kepler: Vallado example 2-1") {
    double E = solve_kepler(235.4 * kDeg2Rad, 0.4);
    CHECK_NEAR(std::fmod(E * kRad2Deg + 360.0, 360.0), 220.512074767522, 1e-9);
}

TEST_CASE("kepler: residual over e and M") {
    for (double e : {0.0, 0.1, 0.5, 0.9, 0.99})
        for (double m : {0.0, 0.3, 1.0, 3.0, 5.5}) {
            double E = solve_kepler(m, e);
            CHECK_NEAR(E - e * std::sin(E), m, 1e-10);
        }
}

TEST_CASE("kepler: rejects hyperbolic") { CHECK_THROWS(solve_kepler(1.0, 1.2)); }

TEST_CASE("kepler: circular orbit") {
    StateVector s = elements_to_rv(7000.0, 0.0, 30 * kDeg2Rad, 0.4, 0.0, 1.2, kMu);
    CHECK_NEAR(norm(s.r), 7000.0, 1e-9);
    CHECK_NEAR(norm(s.v), std::sqrt(kMu / 7000.0), 1e-12);
    CHECK_NEAR(dot(s.r, s.v), 0.0, 1e-9);
}

TEST_CASE("kepler: perigee radius and vis-viva") {
    double a = 8000, e = 0.2;
    StateVector s = elements_to_rv(a, e, 0.5, 1.0, 2.0, 0.0, kMu);
    CHECK_NEAR(norm(s.r), a * (1 - e), 1e-9);
    CHECK_NEAR(dot(s.v, s.v), kMu * (2 / norm(s.r) - 1 / a), 1e-9);
}
