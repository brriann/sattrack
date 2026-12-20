#include "sattrack/sattrack.hpp"
#include "test_common.hpp"
#include "test_framework.hpp"

using namespace sattrack;
using namespace testdata;

TEST_CASE("tle: checksum") {
    CHECK(tle_checksum(kIssL1) == 7);
    CHECK(tle_checksum(kIssL2) == 7);
}

TEST_CASE("tle: parse fields") {
    Tle t = parse_tle(kIssL1, kIssL2, "ISS");
    CHECK(t.satnum == "25544");
    CHECK(t.name == "ISS");
    CHECK_NEAR(t.inclination * kRad2Deg, 51.6416, 1e-9);
    CHECK_NEAR(t.raan * kRad2Deg, 247.4627, 1e-9);
    CHECK_NEAR(t.eccentricity, 0.0006703, 1e-12);
    CHECK_NEAR(t.bstar, -0.11606e-4, 1e-15);
    CHECK_NEAR(t.ndot, -0.00002182, 1e-15);
    CHECK_NEAR(t.period_minutes(), 1440.0 / 15.72125391, 1e-6);
}

TEST_CASE("tle: bad checksum rejected") {
    std::string bad = kIssL1.substr(0, 68) + "0";
    CHECK_THROWS(parse_tle(bad, kIssL2));
    parse_tle(bad, kIssL2, "", false);  // allowed when verification disabled
}

TEST_CASE("tle: mismatched satellite numbers rejected") {
    std::string l2 = kIssL2;
    l2.replace(2, 5, "25545");
    CHECK_THROWS(parse_tle(kIssL1, l2, "", false));
}

TEST_CASE("tle: load 3LE file") {
    auto tles = load_tle_file(std::string(SATTRACK_DATA_DIR) + "/sample.tle");
    CHECK(tles.size() == 1);
    if (!tles.empty()) CHECK(tles[0].name == "ISS (ZARYA)");
}
