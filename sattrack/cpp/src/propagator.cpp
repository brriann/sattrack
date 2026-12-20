#include "sattrack/propagator.hpp"

#include <cmath>

#include "sattrack/constants.hpp"
#include "sattrack/kepler.hpp"

namespace sattrack {

J2Propagator::J2Propagator(const Tle& tle) : tle_(tle) {
    const double e = tle.eccentricity, i = tle.inclination;
    const double ke = 60.0 / std::sqrt(kReWgs72 * kReWgs72 * kReWgs72 / kMuWgs72);
    const double k2 = 0.5 * kJ2Wgs72;
    const double cosi = std::cos(i);
    const double beta0 = std::sqrt(1.0 - e * e);
    const double x3thm1 = 3.0 * cosi * cosi - 1.0;

    // Recover Brouwer mean motion / semi-major axis from Kozai mean motion (SGP4 init)
    double a1 = std::pow(ke / tle.mean_motion, 2.0 / 3.0);
    double d1 = 1.5 * k2 * x3thm1 / (a1 * a1 * beta0 * beta0 * beta0);
    double a0 = a1 * (1.0 - d1 / 3.0 - d1 * d1 - 134.0 / 81.0 * d1 * d1 * d1);
    double d0 = 1.5 * k2 * x3thm1 / (a0 * a0 * beta0 * beta0 * beta0);
    n0_ = tle.mean_motion / (1.0 + d0);
    a0_ = a0 / (1.0 - d0) * kReWgs72;

    double p = a0_ * (1.0 - e * e);
    double fac = kJ2Wgs72 * (kReWgs72 / p) * (kReWgs72 / p) * n0_;
    raan_dot_ = -1.5 * fac * cosi;
    argp_dot_ = 0.75 * fac * (5.0 * cosi * cosi - 1.0);
    m_dot_ = n0_ + 0.75 * fac * beta0 * x3thm1;
    ndot_term_ = tle.ndot * kTwoPi / (kMinPerDay * kMinPerDay);
}

StateVector J2Propagator::propagate_minutes(double t) const {
    double raan = tle_.raan + raan_dot_ * t;
    double argp = tle_.arg_perigee + argp_dot_ * t;
    double m = tle_.mean_anomaly + m_dot_ * t + ndot_term_ * t * t;
    double E = solve_kepler(m, tle_.eccentricity);
    double nu = eccentric_to_true(E, tle_.eccentricity);
    return elements_to_rv(a0_, tle_.eccentricity, tle_.inclination, raan, argp, nu, kMuWgs72);
}

StateVector J2Propagator::propagate_jd(double jd) const {
    return propagate_minutes((jd - tle_.epoch_jd) * kMinPerDay);
}

}  // namespace sattrack
