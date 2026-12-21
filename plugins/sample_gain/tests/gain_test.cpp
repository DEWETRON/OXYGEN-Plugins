#include "mini_test.h"

#include "../src/gain.h"

#include <limits>

using namespace sample_gain;

namespace
{
    const double NOT_A_NUMBER = std::numeric_limits<double>::quiet_NaN();
    const double INF = std::numeric_limits<double>::infinity();
}

// GAIN-2
TEST_CASE(applies_gain_then_offset)
{
    CHECK_EQUAL(apply(3.0, 2.0, 1.0), 7.0);
    CHECK_EQUAL(apply(3.0, -2.0, 1.0), -5.0);
    CHECK_EQUAL(apply(3.0, 0.0, 4.0), 4.0);
}

// GAIN-3
TEST_CASE(defaults_leave_the_input_unchanged)
{
    CHECK_EQUAL(DEFAULT_GAIN, 1.0);
    CHECK_EQUAL(DEFAULT_OFFSET, 0.0);
    CHECK_EQUAL(apply(-12.5, DEFAULT_GAIN, DEFAULT_OFFSET), -12.5);
}

// GAIN-3
TEST_CASE(setting_limits_include_all_finite_numbers)
{
    CHECK(isValidSetting(SETTING_MIN));
    CHECK(isValidSetting(SETTING_MAX));
    CHECK_LT(SETTING_MIN, -1e300);
    CHECK_GT(SETTING_MAX, 1e300);
}

// GAIN-3, GAIN-4
TEST_CASE(only_finite_settings_are_valid)
{
    CHECK(isValidSetting(0.0));
    CHECK(isValidSetting(-1e300));
    CHECK(!isValidSetting(NOT_A_NUMBER));
    CHECK(!isValidSetting(INF));
    CHECK(!isValidSetting(-INF));
}

// GAIN-4
TEST_CASE(invalid_setting_keeps_the_previous_value)
{
    CHECK_EQUAL(acceptSetting(5.0, 2.0), 5.0);
    CHECK_EQUAL(acceptSetting(NOT_A_NUMBER, 2.0), 2.0);
    CHECK_EQUAL(acceptSetting(INF, 2.0), 2.0);
}

// GAIN-5
TEST_CASE(non_finite_input_follows_floating_point_arithmetic)
{
    CHECK(std::isnan(apply(NOT_A_NUMBER, 2.0, 1.0)));
    CHECK_EQUAL(apply(INF, 2.0, 1.0), INF);
    CHECK_EQUAL(apply(INF, -2.0, 1.0), -INF);
    CHECK(std::isnan(apply(INF, 0.0, 1.0)));
}
