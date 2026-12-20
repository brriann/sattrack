#include "sattrack/passes.hpp"

#include <algorithm>

#include "sattrack/constants.hpp"

namespace sattrack {
namespace {

constexpr double kSecToDay = 1.0 / 86400.0;

struct ElAz {
    double el, az;
};

ElAz eval(const J2Propagator& prop, const Geodetic& obs, double jd) {
    StateVector ecef = teme_to_ecef(prop.propagate_jd(jd), jd);
    LookAngles la = look_angles(obs, ecef.r, ecef.v);
    return {la.elevation, la.azimuth};
}

double refine_crossing(const J2Propagator& p, const Geodetic& o, double t0, double t1, double mask,
                       bool rising) {
    while ((t1 - t0) > 0.5 * kSecToDay) {
        double mid = 0.5 * (t0 + t1);
        bool above = eval(p, o, mid).el >= mask;
        (above == rising ? t1 : t0) = mid;
    }
    return 0.5 * (t0 + t1);
}

double refine_max(const J2Propagator& p, const Geodetic& o, double t0, double t1) {
    const double g = 0.6180339887498949;
    while ((t1 - t0) > 0.5 * kSecToDay) {
        double a = t1 - (t1 - t0) * g, b = t0 + (t1 - t0) * g;
        if (eval(p, o, a).el < eval(p, o, b).el) t0 = a; else t1 = b;
    }
    return 0.5 * (t0 + t1);
}

}  // namespace

std::vector<Pass> find_passes(const J2Propagator& prop, const Geodetic& obs, double start_jd,
                              double end_jd, double min_elevation_deg, double step_s) {
    const double mask = min_elevation_deg * kDeg2Rad;
    const double step = step_s * kSecToDay;
    std::vector<Pass> passes;

    double t = start_jd;
    ElAz cur = eval(prop, obs, t);
    bool in_pass = cur.el >= mask;
    Pass p;
    double max_el = -1.0, tca = start_jd;
    if (in_pass) { p.aos_jd = t; p.aos_azimuth_deg = cur.az * kRad2Deg; max_el = cur.el; tca = t; }

    while (t < end_jd) {
        double tn = std::min(t + step, end_jd);
        ElAz nx = eval(prop, obs, tn);
        if (!in_pass && nx.el >= mask) {
            p = Pass{};
            p.aos_jd = refine_crossing(prop, obs, t, tn, mask, true);
            p.aos_azimuth_deg = eval(prop, obs, p.aos_jd).az * kRad2Deg;
            in_pass = true;
            max_el = nx.el;
            tca = tn;
        } else if (in_pass) {
            if (nx.el > max_el) { max_el = nx.el; tca = tn; }
            if (nx.el < mask) {
                p.los_jd = refine_crossing(prop, obs, t, tn, mask, false);
                p.tca_jd = refine_max(prop, obs, std::max(p.aos_jd, tca - step),
                                      std::min(p.los_jd, tca + step));
                p.max_elevation_deg = eval(prop, obs, p.tca_jd).el * kRad2Deg;
                p.los_azimuth_deg = eval(prop, obs, p.los_jd).az * kRad2Deg;
                passes.push_back(p);
                in_pass = false;
            }
        }
        t = tn;
    }
    return passes;
}

std::vector<TrackPoint> ground_track(const J2Propagator& prop, double start_jd, double minutes,
                                     double step_s) {
    std::vector<TrackPoint> out;
    int n = static_cast<int>(minutes * 60.0 / step_s) + 1;
    out.reserve(static_cast<size_t>(n));
    for (int k = 0; k < n; ++k) {
        double jd = start_jd + k * step_s * kSecToDay;
        StateVector ecef = teme_to_ecef(prop.propagate_jd(jd), jd);
        out.push_back({jd, ecef_to_geodetic(ecef.r)});
    }
    return out;
}

}  // namespace sattrack
