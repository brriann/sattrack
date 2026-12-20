// sattrack_demo: command-line satellite tracking demo (mirrors the Python CLI).
//
//   sattrack_demo position --tle ../data/sample.tle --time 2008-09-20T12:25:40 --lat 38.9 --lon -77
//   sattrack_demo passes   --tle ../data/sample.tle --time 2008-09-20T12:00 --lat 38.9 --lon -77 --hours 24
//   sattrack_demo track    --tle ../data/sample.tle --minutes 95 --step 60
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <map>
#include <string>

#include "sattrack/sattrack.hpp"

using namespace sattrack;

namespace {

void usage() {
    std::cerr << "usage: sattrack_demo <position|passes|track> --tle FILE [--sat NAME] [--time ISO]\n"
                 "       [--lat DEG --lon DEG [--alt M]] [--hours H] [--min-el DEG]\n"
                 "       [--minutes MIN] [--step S] [--freq MHZ]\n";
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) { usage(); return 2; }
    std::string cmd = argv[1];
    std::map<std::string, std::string> opt;
    for (int i = 2; i + 1 < argc; i += 2) opt[argv[i]] = argv[i + 1];
    auto num = [&](const char* k, double dflt) {
        auto it = opt.find(k);
        return it == opt.end() ? dflt : std::atof(it->second.c_str());
    };
    if (!opt.count("--tle")) { usage(); return 2; }

    try {
        auto tles = load_tle_file(opt["--tle"]);
        if (tles.empty()) { std::cerr << "no TLEs in file\n"; return 1; }
        Tle tle = tles.front();
        if (opt.count("--sat")) {
            bool found = false;
            for (const auto& t : tles)
                if (t.name.find(opt["--sat"]) != std::string::npos || t.satnum == opt["--sat"]) {
                    tle = t; found = true; break;
                }
            if (!found) { std::cerr << "satellite not found\n"; return 1; }
        }
        J2Propagator prop(tle);

        double jd = jd_now();
        if (opt.count("--time") && !parse_iso_utc(opt["--time"], jd)) {
            std::cerr << "bad --time (use YYYY-MM-DDTHH:MM:SS)\n";
            return 2;
        }
        bool have_obs = opt.count("--lat") && opt.count("--lon");
        Geodetic obs = Geodetic::from_degrees(num("--lat", 0), num("--lon", 0), num("--alt", 0) / 1000.0);

        if (cmd == "position") {
            StateVector teme = prop.propagate_jd(jd);
            StateVector ecef = teme_to_ecef(teme, jd);
            Geodetic g = ecef_to_geodetic(ecef.r);
            std::printf("Satellite : %s (%s)\n", tle.name.c_str(), tle.satnum.c_str());
            std::printf("TLE epoch : %s UTC  (age %+.2f days)\n", format_utc(tle.epoch_jd).c_str(),
                        jd - tle.epoch_jd);
            std::printf("Time      : %s UTC\n", format_utc(jd).c_str());
            std::printf("TEME r    : %12.3f %12.3f %12.3f km\n", teme.r.x, teme.r.y, teme.r.z);
            std::printf("TEME v    : %12.6f %12.6f %12.6f km/s\n", teme.v.x, teme.v.y, teme.v.z);
            std::printf("Sub-point : lat %8.4f deg, lon %9.4f deg, alt %9.3f km\n", g.lat_deg(),
                        g.lon_deg(), g.alt);
            if (have_obs) {
                LookAngles la = look_angles(obs, ecef.r, ecef.v);
                std::printf("Observer  : az %7.2f deg, el %7.2f deg, range %9.2f km, range-rate %7.3f km/s\n",
                            la.azimuth * kRad2Deg, la.elevation * kRad2Deg, la.range_km, la.range_rate);
                if (opt.count("--freq")) {
                    double f = num("--freq", 0);
                    std::printf("Doppler   : %+.1f Hz at %g MHz\n", doppler_shift(f * 1e6, la.range_rate), f);
                }
            }
        } else if (cmd == "passes") {
            if (!have_obs) { std::cerr << "--lat and --lon are required\n"; return 2; }
            double hours = num("--hours", 24), min_el = num("--min-el", 10);
            auto ps = find_passes(prop, obs, jd, jd + hours / 24.0, min_el);
            std::printf("%zu passes of %s above %g deg in %g h\n", ps.size(), tle.name.c_str(), min_el, hours);
            std::printf("%-20s %6s %-20s %6s %-20s %6s %6s\n", "AOS (UTC)", "AZ", "TCA (UTC)", "MAXEL",
                        "LOS (UTC)", "AZ", "DUR");
            for (const auto& p : ps)
                std::printf("%-20s %6.1f %-20s %6.1f %-20s %6.1f %5.1fm\n", format_utc(p.aos_jd).c_str(),
                            p.aos_azimuth_deg, format_utc(p.tca_jd).c_str(), p.max_elevation_deg,
                            format_utc(p.los_jd).c_str(), p.los_azimuth_deg, p.duration_minutes());
        } else if (cmd == "track") {
            auto pts = ground_track(prop, jd, num("--minutes", 95), num("--step", 60));
            std::printf("utc,lat_deg,lon_deg,alt_km\n");
            for (const auto& p : pts)
                std::printf("%s,%.4f,%.4f,%.3f\n", format_utc(p.jd).c_str(), p.position.lat_deg(),
                            p.position.lon_deg(), p.position.alt);
        } else {
            usage();
            return 2;
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
