#pragma once
#include <vector>

#include "sattrack/frames.hpp"
#include "sattrack/propagator.hpp"

namespace sattrack {

struct Pass {
    double aos_jd = 0, tca_jd = 0, los_jd = 0;
    double max_elevation_deg = 0, aos_azimuth_deg = 0, los_azimuth_deg = 0;
    double duration_minutes() const { return (los_jd - aos_jd) * 1440.0; }
};

struct TrackPoint {
    double jd = 0;
    Geodetic position;
};

std::vector<Pass> find_passes(const J2Propagator& prop, const Geodetic& observer, double start_jd,
                              double end_jd, double min_elevation_deg = 10.0, double step_s = 30.0);
std::vector<TrackPoint> ground_track(const J2Propagator& prop, double start_jd, double minutes,
                                     double step_s = 60.0);

}  // namespace sattrack
