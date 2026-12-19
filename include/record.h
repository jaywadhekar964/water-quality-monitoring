#ifndef WATER_QUALITY_RECORD_H
#define WATER_QUALITY_RECORD_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_RECORDS 500
#define MAX_ID_LENGTH 15
#define MAX_LOCATION_LENGTH 40
#define MIN_SAMPLE_YEAR 2000
#define MAX_SAMPLE_YEAR 2100

#define PH_MIN 0.0
#define PH_MAX 14.0
#define TURBIDITY_MIN 0.0
#define TURBIDITY_MAX 1000.0
#define DISSOLVED_OXYGEN_MIN 0.0
#define DISSOLVED_OXYGEN_MAX 20.0
#define TEMPERATURE_MIN 0.0
#define TEMPERATURE_MAX 50.0
#define CHLORINE_MIN 0.0
#define CHLORINE_MAX 5.0

#define PH_SAFE_MIN 6.5
#define PH_SAFE_MAX 8.5
#define PH_WARNING_MIN 6.0
#define PH_WARNING_MAX 9.0
#define TURBIDITY_SAFE_MAX 1.0
#define TURBIDITY_WARNING_MAX 5.0
#define DO_SAFE_MIN 5.0
#define DO_WARNING_MIN 3.0
#define TEMPERATURE_SAFE_MAX 30.0
#define TEMPERATURE_WARNING_MAX 35.0
#define CHLORINE_SAFE_MIN 0.20
#define CHLORINE_SAFE_MAX 0.50
#define CHLORINE_WARNING_MIN 0.10
#define CHLORINE_WARNING_MAX 1.00

typedef struct {
    int day;
    int month;
    int year;
} SampleDate;

typedef struct {
    double ph;
    double turbidity_ntu;
    double dissolved_oxygen_mg_l;
    double temperature_c;
    double chlorine_mg_l;
} WaterParameters;

typedef struct {
    char id[MAX_ID_LENGTH + 1];
    char location[MAX_LOCATION_LENGTH + 1];
    SampleDate date;
    WaterParameters parameters;
} WaterSample;

typedef enum {
    QUALITY_SAFE = 0,
    QUALITY_WARNING,
    QUALITY_UNSAFE
} QualityStatus;

typedef enum {
    RECORD_OK = 0,
    RECORD_INVALID_ARGUMENT,
    RECORD_INVALID,
    RECORD_DUPLICATE_ID,
    RECORD_FULL,
    RECORD_NOT_FOUND
} RecordStatus;

typedef struct {
    size_t count;
    double average;
    double minimum;
    double maximum;
} ParameterStatistics;

typedef struct {
    size_t sample_count;
    ParameterStatistics ph;
    ParameterStatistics turbidity_ntu;
    ParameterStatistics dissolved_oxygen_mg_l;
    ParameterStatistics temperature_c;
    ParameterStatistics chlorine_mg_l;
} LocationStatistics;

typedef struct {
    WaterSample records[MAX_RECORDS];
    size_t count;
} WaterSampleStore;

/*
 * Initialise an empty store.
 * Parameters: store is the destination store; it must not be NULL.
 * Returns: RECORD_OK on success, otherwise RECORD_INVALID_ARGUMENT.
 */
RecordStatus record_store_init(WaterSampleStore *store);

/*
 * Append one sample after checking its fields, unique ID and store capacity.
 * Parameters: store is the target store; sample is the proposed record.
 * Returns: RECORD_OK, RECORD_INVALID_ARGUMENT, RECORD_INVALID,
 *          RECORD_DUPLICATE_ID or RECORD_FULL.
 */
RecordStatus record_add(WaterSampleStore *store, const WaterSample *sample);

/*
 * Find a record by exact, case-sensitive ID.
 * Parameters: store is the source store; id is the identifier to find.
 * Returns: pointer to the matching record, or NULL for invalid/not found.
 */
const WaterSample *record_find_by_id(const WaterSampleStore *store,
                                     const char *id);

/*
 * Replace the record identified by existing_id. The replacement may have a
 * different ID, provided that new ID is valid and unique.
 * Parameters: store is the target store; existing_id identifies the old row;
 *             replacement contains all fields for the new row.
 * Returns: RECORD_OK, RECORD_INVALID_ARGUMENT, RECORD_INVALID,
 *          RECORD_DUPLICATE_ID or RECORD_NOT_FOUND.
 */
RecordStatus record_update(WaterSampleStore *store, const char *existing_id,
                           const WaterSample *replacement);

/*
 * Remove the record with id and compact the array.
 * Parameters: store is the target store; id is the exact identifier.
 * Returns: RECORD_OK, RECORD_NOT_FOUND or RECORD_INVALID_ARGUMENT.
 */
RecordStatus record_delete(WaterSampleStore *store, const char *id);

/*
 * Derive status from the five measurements; no data is modified.
 * Parameters: sample is the record to classify.
 * Returns: QUALITY_SAFE, QUALITY_WARNING or QUALITY_UNSAFE; NULL is UNSAFE.
 */
QualityStatus record_get_quality_status(const WaterSample *sample);

/*
 * Convert a quality enum to its printable name.
 * Parameters: status is the status to display.
 * Returns: constant string SAFE, WARNING, UNSAFE or UNKNOWN.
 */
const char *record_status_name(QualityStatus status);

/*
 * Calculate count, arithmetic mean, minimum and maximum per parameter.
 * Parameters: store is the source store; location is a case-insensitive exact
 *             location name; statistics receives the calculated values.
 * Returns: RECORD_OK, RECORD_NOT_FOUND or RECORD_INVALID_ARGUMENT.
 */
RecordStatus record_calculate_location_statistics(
    const WaterSampleStore *store, const char *location,
    LocationStatistics *statistics);

#ifdef __cplusplus
}
#endif

#endif
