#include "sattrack/kepler.hpp"

#include <cmath>
#include <stdexcept>

#include "sattrack/constants.hpp"

namespace sattrack {

double solve_kepler(double mean_anomaly, double e, double tol, int max_iter) {
    if (e < 0.0 || e >= 1.0) throw std::invalid_argument("solve_kepler: elliptic orbits only");
    double m = std::fmod(mean_anomaly, kTwoPi);
    double E = e < 0.8 ? m : kPi;
    for (int k = 0; k < max_iter; ++k) {
        double dE = (E - e * std::sin(E) - m) / (1.0 - e * std::cos(E));
        E -= dE;
        if (std::fabs(dE) < tol) break;
    }
    return E;
}

double eccentric_to_true(double E, double e) {
    return 2.0 * std::atan2(std::sqrt(1.0 + e) * std::sin(E / 2.0),
                            std::sqrt(1.0 - e) * std::cos(E / 2.0));
}

StateVector elements_to_rv(double a, double e, double i, double raan, double argp, double nu,
                           double mu) {
    double p = a * (1.0 - e * e);
    double cnu = std::cos(nu), snu = std::sin(nu);
    Vec3 rp{p * cnu / (1 + e * cnu), p * snu / (1 + e * cnu), 0.0};
    double sq = std::sqrt(mu / p);
    Vec3 vp{-sq * snu, sq * (e + cnu), 0.0};

    double co = std::cos(raan), so = std::sin(raan);
    double cw = std::cos(argp), sw = std::sin(argp);
    double ci = std::cos(i), si = std::sin(i);
    double R[3][3] = {{co * cw - so * sw * ci, -co * sw - so * cw * ci, so * si},
                      {so * cw + co * sw * ci, -so * sw + co * cw * ci, -co * si},
                      {sw * si, cw * si, ci}};
    auto mul = [&R](const Vec3& v) {
        return Vec3{R[0][0] * v.x + R[0][1] * v.y + R[0][2] * v.z,
                    R[1][0] * v.x + R[1][1] * v.y + R[1][2] * v.z,
                    R[2][0] * v.x + R[2][1] * v.y + R[2][2] * v.z};
    };
    return {mul(rp), mul(vp)};
}

}  // namespace sattrack
