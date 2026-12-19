#ifndef WATER_QUALITY_REPORT_H
#define WATER_QUALITY_REPORT_H

#include "record.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SORT_BY_ID = 0,
    SORT_BY_DATE
} SortOrder;

typedef enum {
    REPORT_OK = 0,
    REPORT_INVALID_ARGUMENT,
    REPORT_INVALID_ORDER,
    REPORT_IO_ERROR
} ReportStatus;

/*
 * Sort the store in place by ID or chronological date (ID breaks date ties).
 * Parameters: store is the record store; order is SORT_BY_ID or SORT_BY_DATE.
 * Returns: REPORT_OK, REPORT_INVALID_ARGUMENT or REPORT_INVALID_ORDER.
 */
ReportStatus report_sort_records(WaterSampleStore *store, SortOrder order);

/*
 * Write total sample count, counts by quality status and unsafe sample IDs.
 * Parameters: store is the source record store; path is the report destination.
 * Returns: REPORT_OK, REPORT_INVALID_ARGUMENT or REPORT_IO_ERROR.
 */
ReportStatus report_generate_summary(const WaterSampleStore *store,
                                     const char *path);

/* Return a readable message for a report operation result. */
const char *report_status_message(ReportStatus status);

#ifdef __cplusplus
}
#endif

#endif
