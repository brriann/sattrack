#include "sattrack/tle.hpp"

#include <cctype>
#include <cmath>
#include <fstream>

#include "sattrack/constants.hpp"
#include "sattrack/timeutil.hpp"

namespace sattrack {
namespace {

std::string trim(const std::string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

double to_double(const std::string& field, const char* what) {
    try {
        return std::stod(trim(field));
    } catch (const std::exception&) {
        throw TleError(std::string("cannot parse field: ") + what);
    }
}

// Fields like " 12345-3" meaning 0.12345e-3
double implied_decimal(const std::string& raw) {
    std::string f = trim(raw);
    if (f.empty()) return 0.0;
    double sign = 1.0;
    if (f[0] == '-' || f[0] == '+') {
        if (f[0] == '-') sign = -1.0;
        f = f.substr(1);
    }
    if (f.size() < 2) return 0.0;
    std::string mantissa = f.substr(0, f.size() - 2);
    char exp_sign = f[f.size() - 2];
    int exponent = f.back() - '0';
    for (char& c : mantissa) if (c == ' ') c = '0';
    double value = mantissa.empty() ? 0.0 : std::stod("0." + mantissa);
    return sign * value * std::pow(10.0, exp_sign == '-' ? -exponent : exponent);
}

}  // namespace

double Tle::period_minutes() const { return kTwoPi / mean_motion; }

int tle_checksum(const std::string& line) {
    int total = 0;
    for (size_t i = 0; i < 68 && i < line.size(); ++i) {
        char c = line[i];
        if (std::isdigit(static_cast<unsigned char>(c))) total += c - '0';
        else if (c == '-') total += 1;
    }
    return total % 10;
}

Tle parse_tle(const std::string& l1_in, const std::string& l2_in, const std::string& name,
              bool verify_checksum) {
    std::string l1 = l1_in, l2 = l2_in;
    while (!l1.empty() && std::isspace(static_cast<unsigned char>(l1.back()))) l1.pop_back();
    while (!l2.empty() && std::isspace(static_cast<unsigned char>(l2.back()))) l2.pop_back();
    if (l1.size() < 69 || l2.size() < 69) throw TleError("TLE lines must be at least 69 characters");
    if (l1[0] != '1' || l2[0] != '2') throw TleError("TLE line numbers must be '1' and '2'");
    if (verify_checksum) {
        if (tle_checksum(l1) != l1[68] - '0') throw TleError("checksum mismatch on line 1");
        if (tle_checksum(l2) != l2[68] - '0') throw TleError("checksum mismatch on line 2");
    }
    Tle t;
    t.satnum = trim(l1.substr(2, 5));
    if (trim(l2.substr(2, 5)) != t.satnum) throw TleError("satellite number differs between lines");
    t.name = trim(name).empty() ? t.satnum : trim(name);

    int epoch_year = static_cast<int>(to_double(l1.substr(18, 2), "epoch year"));
    double epoch_day = to_double(l1.substr(20, 12), "epoch day");
    t.epoch_jd = tle_epoch_to_jd(epoch_year, epoch_day);
    t.ndot = to_double(l1.substr(33, 10), "ndot");
    t.nddot = implied_decimal(l1.substr(44, 8));
    t.bstar = implied_decimal(l1.substr(53, 8));

    t.inclination = to_double(l2.substr(8, 8), "inclination") * kDeg2Rad;
    t.raan = to_double(l2.substr(17, 8), "raan") * kDeg2Rad;
    t.eccentricity = to_double("0." + trim(l2.substr(26, 7)), "eccentricity");
    t.arg_perigee = to_double(l2.substr(34, 8), "arg perigee") * kDeg2Rad;
    t.mean_anomaly = to_double(l2.substr(43, 8), "mean anomaly") * kDeg2Rad;
    t.mean_motion = to_double(l2.substr(52, 11), "mean motion") * kTwoPi / kMinPerDay;
    t.line1 = l1;
    t.line2 = l2;
    return t;
}

std::vector<Tle> load_tle_file(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw TleError("cannot open " + path);
    std::vector<std::string> lines;
    std::string ln;
    while (std::getline(in, ln)) {
        while (!ln.empty() && (ln.back() == '\r' || ln.back() == ' ')) ln.pop_back();
        if (!trim(ln).empty()) lines.push_back(ln);
    }
    std::vector<Tle> out;
    std::string name;
    for (size_t i = 0; i < lines.size();) {
        const std::string& cur = lines[i];
        if (cur.rfind("1 ", 0) == 0 && i + 1 < lines.size() && lines[i + 1].rfind("2 ", 0) == 0) {
            out.push_back(parse_tle(cur, lines[i + 1], name));
            name.clear();
            i += 2;
        } else {
            name = cur.rfind("0 ", 0) == 0 ? cur.substr(2) : cur;
            ++i;
        }
    }
    return out;
}

}  // namespace sattrack
