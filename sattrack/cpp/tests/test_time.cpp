#include "sattrack/sattrack.hpp"
#include "test_framework.hpp"

using namespace sattrack;

TEST_CASE("time: J2000 epoch") {
    CHECK_NEAR(jd_from_calendar(2000, 1, 1, 12), 2451545.0, 1e-9);
}

TEST_CASE("time: GMST Vallado example 3-5") {
    double jd = jd_from_calendar(1992, 8, 20, 12, 14, 0);
    CHECK_NEAR(gmst(jd) * kRad2Deg, 152.578787886, 1e-6);
}

TEST_CASE("time: TLE epoch conversion") {
    CHECK_NEAR(tle_epoch_to_jd(8, 264.51782528), jd_from_calendar(2008, 9, 20, 12, 25, 40.104), 1e-7);
    CHECK_NEAR(tle_epoch_to_jd(99, 1.0), jd_from_calendar(1999, 1, 1), 1e-9);
}

TEST_CASE("time: calendar round trip") {
    double jd = jd_from_calendar(2024, 2, 29, 23, 59, 58.5);
    CalendarTime c = calendar_from_jd(jd);
    CHECK(c.year == 2024 && c.month == 2 && c.day == 29 && c.hour == 23 && c.minute == 59);
    CHECK_NEAR(c.second, 58.5, 1e-3);
    CHECK(format_utc(jd_from_calendar(2026, 12, 20, 6, 5, 4)) == "2026-12-20 06:05:04");
}

TEST_CASE("time: ISO parsing") {
    double jd = 0;
    CHECK(parse_iso_utc("2008-09-20T12:25:40", jd));
    CHECK_NEAR(jd, jd_from_calendar(2008, 9, 20, 12, 25, 40), 1e-9);
    CHECK(!parse_iso_utc("garbage", jd));
}
