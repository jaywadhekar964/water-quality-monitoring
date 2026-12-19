#ifndef WATER_QUALITY_FILE_HANDLER_H
#define WATER_QUALITY_FILE_HANDLER_H

#include "record.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_DATA_LINE_LENGTH 256
#define MAX_FILE_PATH_LENGTH 512

typedef enum {
    FILE_STATUS_OK = 0,
    FILE_STATUS_NOT_FOUND,
    FILE_STATUS_INVALID_ARGUMENT,
    FILE_STATUS_IO_ERROR,
    FILE_STATUS_INVALID_DATA,
    FILE_STATUS_TOO_MANY_RECORDS
} FileStatus;

/*
 * Load all records transactionally from path.
 * Parameters: path is the text file; store is replaced only after full success;
 *             loaded_count and error_line are optional output pointers.
 * Returns: FILE_STATUS_OK, FILE_STATUS_NOT_FOUND, FILE_STATUS_INVALID_ARGUMENT,
 *          FILE_STATUS_IO_ERROR, FILE_STATUS_INVALID_DATA or
 *          FILE_STATUS_TOO_MANY_RECORDS. error_line is one-based on bad rows.
 */
FileStatus file_load(const char *path, WaterSampleStore *store,
                     size_t *loaded_count, size_t *error_line);

/*
 * Save all records to path using a temporary sibling file and backup/rename.
 * Parameters: path is the destination; store is the source record store.
 * Returns: FILE_STATUS_OK, FILE_STATUS_INVALID_ARGUMENT,
 *          FILE_STATUS_INVALID_DATA or FILE_STATUS_IO_ERROR.
 */
FileStatus file_save(const char *path, const WaterSampleStore *store);

/* Return a readable message for a file operation result. */
const char *file_status_message(FileStatus status);

#ifdef __cplusplus
}
#endif

#endif
