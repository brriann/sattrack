#pragma once
// Analytic J2 secular propagator for TLE mean elements (starter algorithm, NOT SGP4).
// See the Python twin (python/src/sattrack/propagator.py) for the full description.
#include "sattrack/tle.hpp"
#include "sattrack/vec3.hpp"

namespace sattrack {

class J2Propagator {
public:
    explicit J2Propagator(const Tle& tle);

    StateVector propagate_minutes(double tsince) const;  // TEME, km & km/s
    StateVector propagate_jd(double jd) const;

    const Tle& tle() const { return tle_; }
    double semi_major_axis() const { return a0_; }   // km
    double raan_rate() const { return raan_dot_; }   // rad/min

private:
    Tle tle_;
    double n0_ = 0, a0_ = 0, raan_dot_ = 0, argp_dot_ = 0, m_dot_ = 0, ndot_term_ = 0;
};

}  // namespace sattrack
