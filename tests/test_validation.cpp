#include <gtest/gtest.h>

#include <limits>

extern "C" {
#include "validation.h"
}

TEST(ValidationTest, AcceptsValidIds)
{
    EXPECT_EQ(validation_validate_id("WQ-123"), VALIDATION_OK);
    EXPECT_EQ(validation_validate_id("A"), VALIDATION_OK);
}

TEST(ValidationTest, EnforcesIdLengthAndCharacters)
{
    EXPECT_EQ(validation_validate_id("123456789012345"), VALIDATION_OK);
    EXPECT_EQ(validation_validate_id("1234567890123456"), VALIDATION_TOO_LONG);
    EXPECT_EQ(validation_validate_id("WQ_12"), VALIDATION_INVALID_CHARACTERS);
}

TEST(ValidationTest, RejectsEmptyAndNullIds)
{
    EXPECT_EQ(validation_validate_id(""), VALIDATION_EMPTY);
    EXPECT_EQ(validation_validate_id(nullptr), VALIDATION_NULL_ARGUMENT);
}

TEST(ValidationTest, ValidatesLeapDayAndYearBounds)
{
    SampleDate leap_day{29, 2, 2024};
    SampleDate century_leap_day{29, 2, 2000};
    SampleDate invalid_century_day{29, 2, 2100};
    EXPECT_EQ(validation_validate_date(&leap_day), VALIDATION_OK);
    EXPECT_EQ(validation_validate_date(&century_leap_day), VALIDATION_OK);
    EXPECT_EQ(validation_validate_date(&invalid_century_day), VALIDATION_INVALID_DATE);
}

TEST(ValidationTest, ParsesStrictCalendarDateAndRejectsBadDate)
{
    SampleDate date{};
    EXPECT_EQ(validation_parse_date("2026-12-19", &date), VALIDATION_OK);
    EXPECT_EQ(date.year, 2026);
    EXPECT_EQ(date.month, 12);
    EXPECT_EQ(date.day, 19);
    EXPECT_EQ(validation_parse_date("2023-02-29", &date), VALIDATION_INVALID_DATE);
    EXPECT_EQ(validation_parse_date("19/12/2026", &date), VALIDATION_INVALID_FORMAT);
}

TEST(ValidationTest, AcceptsPhysicalParameterBoundaries)
{
    WaterParameters parameters{PH_MIN, TURBIDITY_MIN, DISSOLVED_OXYGEN_MIN,
                               TEMPERATURE_MIN, CHLORINE_MIN};
    EXPECT_EQ(validation_validate_parameters(&parameters), VALIDATION_OK);
    parameters = {PH_MAX, TURBIDITY_MAX, DISSOLVED_OXYGEN_MAX,
                  TEMPERATURE_MAX, CHLORINE_MAX};
    EXPECT_EQ(validation_validate_parameters(&parameters), VALIDATION_OK);
}

TEST(ValidationTest, RejectsNonFiniteAndOutOfRangeMeasurements)
{
    WaterParameters parameters{7.0, 0.5, 6.0, 20.0, 0.3};
    parameters.ph = std::numeric_limits<double>::quiet_NaN();
    EXPECT_EQ(validation_validate_parameters(&parameters), VALIDATION_INVALID_NUMBER);
    parameters.ph = 7.0;
    parameters.turbidity_ntu = 1000.01;
    EXPECT_EQ(validation_validate_parameters(&parameters), VALIDATION_OUT_OF_RANGE);
}

TEST(ValidationTest, ParsesNumbersWithoutAcceptingTrailingGarbage)
{
    double parsed = 0.0;
    int choice = 0;
    EXPECT_EQ(validation_parse_double(" 12.5 ", &parsed), VALIDATION_OK);
    EXPECT_DOUBLE_EQ(parsed, 12.5);
    EXPECT_EQ(validation_parse_double("12.5mg", &parsed), VALIDATION_INVALID_FORMAT);
    EXPECT_EQ(validation_parse_int_range("3", 0, 9, &choice), VALIDATION_OK);
    EXPECT_EQ(choice, 3);
    EXPECT_EQ(validation_parse_int_range("10", 0, 9, &choice), VALIDATION_OUT_OF_RANGE);
}
