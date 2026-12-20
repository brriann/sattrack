#pragma once
#include <stdexcept>
#include <string>
#include <vector>

namespace sattrack {

class TleError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct Tle {
    std::string name;
    std::string satnum;
    double epoch_jd = 0.0;
    double ndot = 0.0;          // rev/day^2 (as given: ndot/2)
    double nddot = 0.0;         // rev/day^3 (as given: nddot/6)
    double bstar = 0.0;         // 1/earth radii
    double inclination = 0.0;   // rad
    double raan = 0.0;          // rad
    double eccentricity = 0.0;
    double arg_perigee = 0.0;   // rad
    double mean_anomaly = 0.0;  // rad
    double mean_motion = 0.0;   // rad/min (Kozai)
    std::string line1, line2;

    double period_minutes() const;
};

int tle_checksum(const std::string& line);
Tle parse_tle(const std::string& line1, const std::string& line2, const std::string& name = "",
              bool verify_checksum = true);
std::vector<Tle> load_tle_file(const std::string& path);

}  // namespace sattrack
