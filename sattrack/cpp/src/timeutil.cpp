#include "sattrack/timeutil.hpp"

#include <chrono>
#include <cmath>
#include <cstdio>

#include "sattrack/constants.hpp"

namespace sattrack {

double jd_from_calendar(int year, int month, int day, int hour, int minute, double second) {
    // Vallado Algorithm 14 (valid 1900-2100)
    return 367.0 * year - std::floor(7 * (year + std::floor((month + 9) / 12.0)) * 0.25) +
           std::floor(275 * month / 9.0) + day + 1721013.5 +
           ((second / 60.0 + minute) / 60.0 + hour) / 24.0;
}

double jd_from_calendar(const CalendarTime& t) {
    return jd_from_calendar(t.year, t.month, t.day, t.hour, t.minute, t.second);
}

CalendarTime calendar_from_jd(double jd) {
    // days since 1970-01-01 -> civil date (H. Hinnant's algorithm)
    double days_f = jd - kJdUnixEpoch;
    long long days = static_cast<long long>(std::floor(days_f));
    double secs = (days_f - static_cast<double>(days)) * kSecPerDay;
    secs = std::round(secs * 1000.0) / 1000.0;  // millisecond rounding
    if (secs >= kSecPerDay) { secs -= kSecPerDay; ++days; }

    long long z = days + 719468;
    long long era = (z >= 0 ? z : z - 146096) / 146097;
    long long doe = z - era * 146097;
    long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long long y = yoe + era * 400;
    long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    long long mp = (5 * doy + 2) / 153;
    long long d = doy - (153 * mp + 2) / 5 + 1;
    long long m = mp < 10 ? mp + 3 : mp - 9;

    CalendarTime t;
    t.year = static_cast<int>(y + (m <= 2 ? 1 : 0));
    t.month = static_cast<int>(m);
    t.day = static_cast<int>(d);
    t.hour = static_cast<int>(secs / 3600.0);
    t.minute = static_cast<int>((secs - t.hour * 3600.0) / 60.0);
    t.second = secs - t.hour * 3600.0 - t.minute * 60.0;
    return t;
}

double jd_now() {
    using namespace std::chrono;
    double s = duration<double>(system_clock::now().time_since_epoch()).count();
    return kJdUnixEpoch + s / kSecPerDay;
}

double gmst(double jd_ut1) {
    double tut1 = (jd_ut1 - kJdJ2000) / 36525.0;
    double temp = -6.2e-6 * tut1 * tut1 * tut1 + 0.093104 * tut1 * tut1 +
                  (876600.0 * 3600.0 + 8640184.812866) * tut1 + 67310.54841;  // seconds
    temp = std::fmod(temp * kDeg2Rad / 240.0, kTwoPi);
    if (temp < 0.0) temp += kTwoPi;
    return temp;
}

double tle_epoch_to_jd(int two_digit_year, double day_of_year) {
    int year = two_digit_year + (two_digit_year < 57 ? 2000 : 1900);
    return jd_from_calendar(year, 1, 1) + day_of_year - 1.0;
}

std::string format_utc(double jd) {
    CalendarTime t = calendar_from_jd(jd);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d", t.year, t.month, t.day, t.hour,
                  t.minute, static_cast<int>(t.second));
    return buf;
}

bool parse_iso_utc(const std::string& s, double& jd) {
    int Y = 0, M = 0, D = 0, h = 0, m = 0;
    double sec = 0.0;
    int n = std::sscanf(s.c_str(), "%d-%d-%dT%d:%d:%lf", &Y, &M, &D, &h, &m, &sec);
    if (n < 3) n = std::sscanf(s.c_str(), "%d-%d-%d %d:%d:%lf", &Y, &M, &D, &h, &m, &sec);
    if (n < 3) return false;
    jd = jd_from_calendar(Y, M, D, h, m, sec);
    return true;
}

}  // namespace sattrack
