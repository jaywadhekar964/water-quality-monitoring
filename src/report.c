#include "report.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int compare_by_id(const void *left_pointer, const void *right_pointer)
{
    const WaterSample *left = (const WaterSample *)left_pointer;
    const WaterSample *right = (const WaterSample *)right_pointer;
    return strcmp(left->id, right->id);
}

static int compare_by_date(const void *left_pointer, const void *right_pointer)
{
    const WaterSample *left = (const WaterSample *)left_pointer;
    const WaterSample *right = (const WaterSample *)right_pointer;

    if (left->date.year != right->date.year) {
        return left->date.year < right->date.year ? -1 : 1;
    }
    if (left->date.month != right->date.month) {
        return left->date.month < right->date.month ? -1 : 1;
    }
    if (left->date.day != right->date.day) {
        return left->date.day < right->date.day ? -1 : 1;
    }
    return strcmp(left->id, right->id);
}

ReportStatus report_sort_records(WaterSampleStore *store, SortOrder order)
{
    int (*comparator)(const void *, const void *);

    if (store == NULL || store->count > (size_t)MAX_RECORDS) {
        return REPORT_INVALID_ARGUMENT;
    }
    if (order == SORT_BY_ID) {
        comparator = compare_by_id;
    } else if (order == SORT_BY_DATE) {
        comparator = compare_by_date;
    } else {
        return REPORT_INVALID_ORDER;
    }
    qsort(store->records, store->count, sizeof(store->records[0]), comparator);
    return REPORT_OK;
}

ReportStatus report_generate_summary(const WaterSampleStore *store,
                                     const char *path)
{
    FILE *file;
    size_t index;
    size_t safe_count = 0U;
    size_t warning_count = 0U;
    size_t unsafe_count = 0U;
    int write_ok = 1;

    if (store == NULL || path == NULL || store->count > (size_t)MAX_RECORDS) {
        return REPORT_INVALID_ARGUMENT;
    }
    for (index = 0U; index < store->count; ++index) {
        QualityStatus status = record_get_quality_status(&store->records[index]);
        if (status == QUALITY_SAFE) {
            ++safe_count;
        } else if (status == QUALITY_WARNING) {
            ++warning_count;
        } else {
            ++unsafe_count;
        }
    }
    file = fopen(path, "w");
    if (file == NULL) {
        return REPORT_IO_ERROR;
    }
    if (fprintf(file,
                "WATER QUALITY MONITORING - SUMMARY REPORT\n"
                "===========================================\n"
                "Total samples : %zu\n"
                "SAFE          : %zu\n"
                "WARNING       : %zu\n"
                "UNSAFE        : %zu\n\n"
                "UNSAFE SAMPLE LIST\n"
                "------------------\n",
                store->count, safe_count, warning_count, unsafe_count) < 0) {
        write_ok = 0;
    }
    if (write_ok != 0 && unsafe_count == 0U &&
        fprintf(file, "No unsafe samples.\n") < 0) {
        write_ok = 0;
    }
    for (index = 0U; write_ok != 0 && index < store->count; ++index) {
        const WaterSample *sample = &store->records[index];
        if (record_get_quality_status(sample) == QUALITY_UNSAFE &&
            fprintf(file, "%s | %s | %04d-%02d-%02d\n", sample->id,
                    sample->location, sample->date.year, sample->date.month,
                    sample->date.day) < 0) {
            write_ok = 0;
        }
    }
    if (fclose(file) != 0) {
        write_ok = 0;
    }
    return write_ok != 0 ? REPORT_OK : REPORT_IO_ERROR;
}

const char *report_status_message(ReportStatus status)
{
    switch (status) {
    case REPORT_OK:
        return "success";
    case REPORT_INVALID_ARGUMENT:
        return "invalid report argument";
    case REPORT_INVALID_ORDER:
        return "unsupported sort order";
    case REPORT_IO_ERROR:
        return "could not write the report file";
    default:
        return "unknown report result";
    }
}
