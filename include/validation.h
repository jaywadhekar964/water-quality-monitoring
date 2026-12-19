#ifndef WATER_QUALITY_VALIDATION_H
#define WATER_QUALITY_VALIDATION_H

#include "record.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    VALIDATION_OK = 0,
    VALIDATION_NULL_ARGUMENT,
    VALIDATION_EMPTY,
    VALIDATION_TOO_LONG,
    VALIDATION_INVALID_CHARACTERS,
    VALIDATION_OUT_OF_RANGE,
    VALIDATION_INVALID_DATE,
    VALIDATION_INVALID_NUMBER,
    VALIDATION_INVALID_FORMAT,
    VALIDATION_INVALID_ARGUMENT
} ValidationStatus;

/* Validate a 1-15 character ASCII ID (letters, digits and hyphens only). */
ValidationStatus validation_validate_id(const char *id);
/* Validate a printable 1-40 character location; pipe and edge spaces are barred. */
ValidationStatus validation_validate_location(const char *location);
/* Validate a real calendar date with a year from MIN_SAMPLE_YEAR to MAX_SAMPLE_YEAR. */
ValidationStatus validation_validate_date(const SampleDate *date);
/* Validate finite parameter values against the physical input ranges. */
ValidationStatus validation_validate_parameters(const WaterParameters *parameters);
/* Parse one complete finite decimal string into value. */
ValidationStatus validation_parse_double(const char *text, double *value);
/* Parse one complete integer string in the inclusive [minimum, maximum] range. */
ValidationStatus validation_parse_int_range(const char *text, int minimum,
                                            int maximum, int *value);
/* Parse exactly YYYY-MM-DD and validate its calendar date. */
ValidationStatus validation_parse_date(const char *text, SampleDate *date);
/* Return a readable message for a validation result. */
const char *validation_status_message(ValidationStatus status);

#ifdef __cplusplus
}
#endif

#endif
