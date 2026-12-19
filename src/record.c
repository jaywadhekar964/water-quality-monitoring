#include "record.h"

#include "validation.h"

#include <ctype.h>
#include <string.h>

static int locations_equal(const char *left, const char *right)
{
    while (*left != '\0' && *right != '\0') {
        unsigned char left_character = (unsigned char)*left;
        unsigned char right_character = (unsigned char)*right;
        if (tolower(left_character) != tolower(right_character)) {
            return 0;
        }
        ++left;
        ++right;
    }
    return *left == '\0' && *right == '\0';
}

static RecordStatus validate_sample(const WaterSample *sample)
{
    if (sample == NULL) {
        return RECORD_INVALID_ARGUMENT;
    }
    if (validation_validate_id(sample->id) != VALIDATION_OK ||
        validation_validate_location(sample->location) != VALIDATION_OK ||
        validation_validate_date(&sample->date) != VALIDATION_OK ||
        validation_validate_parameters(&sample->parameters) != VALIDATION_OK) {
        return RECORD_INVALID;
    }
    return RECORD_OK;
}

RecordStatus record_store_init(WaterSampleStore *store)
{
    if (store == NULL) {
        return RECORD_INVALID_ARGUMENT;
    }
    memset(store, 0, sizeof(*store));
    return RECORD_OK;
}

RecordStatus record_add(WaterSampleStore *store, const WaterSample *sample)
{
    if (store == NULL || sample == NULL) {
        return RECORD_INVALID_ARGUMENT;
    }
    if (store->count > (size_t)MAX_RECORDS) {
        return RECORD_INVALID_ARGUMENT;
    }
    if (validate_sample(sample) != RECORD_OK) {
        return RECORD_INVALID;
    }
    if (record_find_by_id(store, sample->id) != NULL) {
        return RECORD_DUPLICATE_ID;
    }
    if (store->count >= (size_t)MAX_RECORDS) {
        return RECORD_FULL;
    }
    store->records[store->count] = *sample;
    ++store->count;
    return RECORD_OK;
}

const WaterSample *record_find_by_id(const WaterSampleStore *store,
                                     const char *id)
{
    size_t index;

    if (store == NULL || id == NULL || store->count > (size_t)MAX_RECORDS) {
        return NULL;
    }
    for (index = 0U; index < store->count; ++index) {
        if (strcmp(store->records[index].id, id) == 0) {
            return &store->records[index];
        }
    }
    return NULL;
}

RecordStatus record_update(WaterSampleStore *store, const char *existing_id,
                           const WaterSample *replacement)
{
    size_t index;
    size_t target_index = MAX_RECORDS;

    if (store == NULL || existing_id == NULL || replacement == NULL) {
        return RECORD_INVALID_ARGUMENT;
    }
    if (store->count > (size_t)MAX_RECORDS) {
        return RECORD_INVALID_ARGUMENT;
    }
    if (validate_sample(replacement) != RECORD_OK) {
        return RECORD_INVALID;
    }
    for (index = 0U; index < store->count; ++index) {
        if (strcmp(store->records[index].id, existing_id) == 0) {
            target_index = index;
            break;
        }
    }
    if (target_index == (size_t)MAX_RECORDS) {
        return RECORD_NOT_FOUND;
    }
    for (index = 0U; index < store->count; ++index) {
        if (index != target_index &&
            strcmp(store->records[index].id, replacement->id) == 0) {
            return RECORD_DUPLICATE_ID;
        }
    }
    store->records[target_index] = *replacement;
    return RECORD_OK;
}

RecordStatus record_delete(WaterSampleStore *store, const char *id)
{
    size_t index;

    if (store == NULL || id == NULL) {
        return RECORD_INVALID_ARGUMENT;
    }
    if (store->count > (size_t)MAX_RECORDS) {
        return RECORD_INVALID_ARGUMENT;
    }
    for (index = 0U; index < store->count; ++index) {
        if (strcmp(store->records[index].id, id) == 0) {
            size_t remaining = store->count - index - 1U;
            if (remaining > 0U) {
                memmove(&store->records[index], &store->records[index + 1U],
                        remaining * sizeof(store->records[0]));
            }
            --store->count;
            memset(&store->records[store->count], 0,
                   sizeof(store->records[store->count]));
            return RECORD_OK;
        }
    }
    return RECORD_NOT_FOUND;
}

QualityStatus record_get_quality_status(const WaterSample *sample)
{
    const WaterParameters *parameters;
    int has_warning = 0;

    if (sample == NULL) {
        return QUALITY_UNSAFE;
    }
    parameters = &sample->parameters;
    if (validation_validate_parameters(parameters) != VALIDATION_OK) {
        return QUALITY_UNSAFE;
    }

    if (parameters->ph < PH_WARNING_MIN || parameters->ph > PH_WARNING_MAX ||
        parameters->turbidity_ntu > TURBIDITY_WARNING_MAX ||
        parameters->dissolved_oxygen_mg_l < DO_WARNING_MIN ||
        parameters->temperature_c > TEMPERATURE_WARNING_MAX ||
        parameters->chlorine_mg_l < CHLORINE_WARNING_MIN ||
        parameters->chlorine_mg_l > CHLORINE_WARNING_MAX) {
        return QUALITY_UNSAFE;
    }
    if (parameters->ph < PH_SAFE_MIN || parameters->ph > PH_SAFE_MAX ||
        parameters->turbidity_ntu > TURBIDITY_SAFE_MAX ||
        parameters->dissolved_oxygen_mg_l < DO_SAFE_MIN ||
        parameters->temperature_c > TEMPERATURE_SAFE_MAX ||
        parameters->chlorine_mg_l < CHLORINE_SAFE_MIN ||
        parameters->chlorine_mg_l > CHLORINE_SAFE_MAX) {
        has_warning = 1;
    }
    return has_warning != 0 ? QUALITY_WARNING : QUALITY_SAFE;
}

const char *record_status_name(QualityStatus status)
{
    switch (status) {
    case QUALITY_SAFE:
        return "SAFE";
    case QUALITY_WARNING:
        return "WARNING";
    case QUALITY_UNSAFE:
        return "UNSAFE";
    default:
        return "UNKNOWN";
    }
}

static void statistics_add(ParameterStatistics *statistics, double value)
{
    if (statistics->count == 0U) {
        statistics->minimum = value;
        statistics->maximum = value;
        statistics->average = value;
    } else {
        if (value < statistics->minimum) {
            statistics->minimum = value;
        }
        if (value > statistics->maximum) {
            statistics->maximum = value;
        }
        statistics->average += value;
    }
    ++statistics->count;
}

RecordStatus record_calculate_location_statistics(
    const WaterSampleStore *store, const char *location,
    LocationStatistics *statistics)
{
    size_t index;

    if (store == NULL || location == NULL || statistics == NULL) {
        return RECORD_INVALID_ARGUMENT;
    }
    if (validation_validate_location(location) != VALIDATION_OK ||
        store->count > (size_t)MAX_RECORDS) {
        return RECORD_INVALID_ARGUMENT;
    }
    memset(statistics, 0, sizeof(*statistics));
    for (index = 0U; index < store->count; ++index) {
        const WaterSample *sample = &store->records[index];
        if (locations_equal(sample->location, location) != 0) {
            statistics_add(&statistics->ph, sample->parameters.ph);
            statistics_add(&statistics->turbidity_ntu,
                           sample->parameters.turbidity_ntu);
            statistics_add(&statistics->dissolved_oxygen_mg_l,
                           sample->parameters.dissolved_oxygen_mg_l);
            statistics_add(&statistics->temperature_c,
                           sample->parameters.temperature_c);
            statistics_add(&statistics->chlorine_mg_l,
                           sample->parameters.chlorine_mg_l);
            ++statistics->sample_count;
        }
    }
    if (statistics->sample_count == 0U) {
        return RECORD_NOT_FOUND;
    }
    statistics->ph.average /= (double)statistics->ph.count;
    statistics->turbidity_ntu.average /=
        (double)statistics->turbidity_ntu.count;
    statistics->dissolved_oxygen_mg_l.average /=
        (double)statistics->dissolved_oxygen_mg_l.count;
    statistics->temperature_c.average /=
        (double)statistics->temperature_c.count;
    statistics->chlorine_mg_l.average /=
        (double)statistics->chlorine_mg_l.count;
    return RECORD_OK;
}
