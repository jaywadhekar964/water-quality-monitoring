#include "validation.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static int is_ascii_alphanumeric(unsigned char character)
{
    return (character >= (unsigned char)'A' && character <= (unsigned char)'Z') ||
           (character >= (unsigned char)'a' && character <= (unsigned char)'z') ||
           (character >= (unsigned char)'0' && character <= (unsigned char)'9');
}

static int is_leap_year(int year)
{
    return (year % 400 == 0) || ((year % 4 == 0) && (year % 100 != 0));
}

static int days_in_month(int month, int year)
{
    static const int month_days[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };

    if (month < 1 || month > 12) {
        return 0;
    }
    if (month == 2 && is_leap_year(year)) {
        return 29;
    }
    return month_days[month - 1];
}

static const char *skip_leading_space(const char *text)
{
    while (isspace((unsigned char)*text) != 0) {
        ++text;
    }
    return text;
}

ValidationStatus validation_validate_id(const char *id)
{
    size_t length;
    size_t index;

    if (id == NULL) {
        return VALIDATION_NULL_ARGUMENT;
    }
    length = strlen(id);
    if (length == 0U) {
        return VALIDATION_EMPTY;
    }
    if (length > (size_t)MAX_ID_LENGTH) {
        return VALIDATION_TOO_LONG;
    }
    for (index = 0U; index < length; ++index) {
        unsigned char character = (unsigned char)id[index];
        if (is_ascii_alphanumeric(character) == 0 && character != (unsigned char)'-') {
            return VALIDATION_INVALID_CHARACTERS;
        }
    }
    return VALIDATION_OK;
}

ValidationStatus validation_validate_location(const char *location)
{
    size_t length;
    size_t index;

    if (location == NULL) {
        return VALIDATION_NULL_ARGUMENT;
    }
    length = strlen(location);
    if (length == 0U) {
        return VALIDATION_EMPTY;
    }
    if (length > (size_t)MAX_LOCATION_LENGTH) {
        return VALIDATION_TOO_LONG;
    }
    if (isspace((unsigned char)location[0]) != 0 ||
        isspace((unsigned char)location[length - 1U]) != 0) {
        return VALIDATION_INVALID_CHARACTERS;
    }
    for (index = 0U; index < length; ++index) {
        unsigned char character = (unsigned char)location[index];
        if (isprint(character) == 0 || character == (unsigned char)'|') {
            return VALIDATION_INVALID_CHARACTERS;
        }
    }
    return VALIDATION_OK;
}

ValidationStatus validation_validate_date(const SampleDate *date)
{
    int maximum_day;

    if (date == NULL) {
        return VALIDATION_NULL_ARGUMENT;
    }
    if (date->year < MIN_SAMPLE_YEAR || date->year > MAX_SAMPLE_YEAR ||
        date->month < 1 || date->month > 12) {
        return VALIDATION_INVALID_DATE;
    }
    maximum_day = days_in_month(date->month, date->year);
    if (date->day < 1 || date->day > maximum_day) {
        return VALIDATION_INVALID_DATE;
    }
    return VALIDATION_OK;
}

ValidationStatus validation_validate_parameters(const WaterParameters *parameters)
{
    if (parameters == NULL) {
        return VALIDATION_NULL_ARGUMENT;
    }
    if (!isfinite(parameters->ph) ||
        !isfinite(parameters->turbidity_ntu) ||
        !isfinite(parameters->dissolved_oxygen_mg_l) ||
        !isfinite(parameters->temperature_c) ||
        !isfinite(parameters->chlorine_mg_l)) {
        return VALIDATION_INVALID_NUMBER;
    }
    if (parameters->ph < PH_MIN || parameters->ph > PH_MAX ||
        parameters->turbidity_ntu < TURBIDITY_MIN ||
        parameters->turbidity_ntu > TURBIDITY_MAX ||
        parameters->dissolved_oxygen_mg_l < DISSOLVED_OXYGEN_MIN ||
        parameters->dissolved_oxygen_mg_l > DISSOLVED_OXYGEN_MAX ||
        parameters->temperature_c < TEMPERATURE_MIN ||
        parameters->temperature_c > TEMPERATURE_MAX ||
        parameters->chlorine_mg_l < CHLORINE_MIN ||
        parameters->chlorine_mg_l > CHLORINE_MAX) {
        return VALIDATION_OUT_OF_RANGE;
    }
    return VALIDATION_OK;
}

ValidationStatus validation_parse_double(const char *text, double *value)
{
    char *end_pointer = NULL;
    double parsed_value;

    if (text == NULL || value == NULL) {
        return VALIDATION_NULL_ARGUMENT;
    }
    if (*skip_leading_space(text) == '\0') {
        return VALIDATION_EMPTY;
    }
    errno = 0;
    parsed_value = strtod(text, &end_pointer);
    if (end_pointer == text || errno == ERANGE || !isfinite(parsed_value)) {
        return VALIDATION_INVALID_NUMBER;
    }
    while (isspace((unsigned char)*end_pointer) != 0) {
        ++end_pointer;
    }
    if (*end_pointer != '\0') {
        return VALIDATION_INVALID_FORMAT;
    }
    *value = parsed_value;
    return VALIDATION_OK;
}

ValidationStatus validation_parse_int_range(const char *text, int minimum,
                                            int maximum, int *value)
{
    char *end_pointer = NULL;
    long parsed_value;

    if (text == NULL || value == NULL) {
        return VALIDATION_NULL_ARGUMENT;
    }
    if (minimum > maximum) {
        return VALIDATION_INVALID_ARGUMENT;
    }
    if (*skip_leading_space(text) == '\0') {
        return VALIDATION_EMPTY;
    }
    errno = 0;
    parsed_value = strtol(text, &end_pointer, 10);
    if (end_pointer == text || errno == ERANGE) {
        return VALIDATION_INVALID_NUMBER;
    }
    while (isspace((unsigned char)*end_pointer) != 0) {
        ++end_pointer;
    }
    if (*end_pointer != '\0') {
        return VALIDATION_INVALID_FORMAT;
    }
    if (parsed_value < (long)minimum || parsed_value > (long)maximum) {
        return VALIDATION_OUT_OF_RANGE;
    }
    *value = (int)parsed_value;
    return VALIDATION_OK;
}

ValidationStatus validation_parse_date(const char *text, SampleDate *date)
{
    size_t index;
    int year;
    int month;
    int day;

    if (text == NULL || date == NULL) {
        return VALIDATION_NULL_ARGUMENT;
    }
    if (strlen(text) != 10U || text[4] != '-' || text[7] != '-') {
        return VALIDATION_INVALID_FORMAT;
    }
    for (index = 0U; index < 10U; ++index) {
        if (index != 4U && index != 7U &&
            isdigit((unsigned char)text[index]) == 0) {
            return VALIDATION_INVALID_FORMAT;
        }
    }
    year = (text[0] - '0') * 1000 + (text[1] - '0') * 100 +
           (text[2] - '0') * 10 + (text[3] - '0');
    month = (text[5] - '0') * 10 + (text[6] - '0');
    day = (text[8] - '0') * 10 + (text[9] - '0');
    date->year = year;
    date->month = month;
    date->day = day;
    return validation_validate_date(date);
}

const char *validation_status_message(ValidationStatus status)
{
    switch (status) {
    case VALIDATION_OK:
        return "valid";
    case VALIDATION_NULL_ARGUMENT:
        return "missing input";
    case VALIDATION_EMPTY:
        return "value cannot be empty";
    case VALIDATION_TOO_LONG:
        return "value exceeds the maximum length";
    case VALIDATION_INVALID_CHARACTERS:
        return "value contains unsupported characters or whitespace";
    case VALIDATION_OUT_OF_RANGE:
        return "value is outside the permitted range";
    case VALIDATION_INVALID_DATE:
        return "date is not a valid calendar date or year range";
    case VALIDATION_INVALID_NUMBER:
        return "value is not a finite valid number";
    case VALIDATION_INVALID_FORMAT:
        return "value has an invalid format or trailing characters";
    case VALIDATION_INVALID_ARGUMENT:
        return "invalid validation argument";
    default:
        return "unknown validation result";
    }
}
