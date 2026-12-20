#pragma once
#include "sattrack/vec3.hpp"

namespace sattrack {

// Solve M = E - e sin E (elliptic). Throws std::invalid_argument if e outside [0,1).
double solve_kepler(double mean_anomaly, double e, double tol = 1e-12, int max_iter = 50);
double eccentric_to_true(double E, double e);
StateVector elements_to_rv(double a, double e, double i, double raan, double argp, double nu,
                           double mu);

}  // namespace sattrack
