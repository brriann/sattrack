#pragma once
// Julian dates and sidereal time. UTC is used as an approximation of UT1.
#include <string>

namespace sattrack {

constexpr double kJdJ2000 = 2451545.0;
constexpr double kJdUnixEpoch = 2440587.5;

struct CalendarTime {
    int year = 2000, month = 1, day = 1, hour = 0, minute = 0;
    double second = 0.0;
};

double jd_from_calendar(int year, int month, int day, int hour = 0, int minute = 0, double second = 0.0);
double jd_from_calendar(const CalendarTime& t);
CalendarTime calendar_from_jd(double jd);
double jd_now();                                  // current UTC from the system clock
double gmst(double jd_ut1);                       // IAU-82 GMST [rad]
double tle_epoch_to_jd(int two_digit_year, double day_of_year);
std::string format_utc(double jd);                // "YYYY-MM-DD HH:MM:SS"
bool parse_iso_utc(const std::string& s, double& jd);  // "YYYY-MM-DDTHH:MM[:SS]"

}  // namespace sattrack
