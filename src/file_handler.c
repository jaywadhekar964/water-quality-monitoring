#include "file_handler.h"

#include "validation.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#define DATA_FIELD_COUNT 8

static int split_fields(char *line, char *fields[DATA_FIELD_COUNT])
{
    size_t field_count = 0U;
    char *cursor = line;

    if (line == NULL || fields == NULL) {
        return 0;
    }
    fields[field_count++] = cursor;
    while (*cursor != '\0') {
        if (*cursor == '|') {
            *cursor = '\0';
            if (field_count >= (size_t)DATA_FIELD_COUNT) {
                return 0;
            }
            fields[field_count++] = cursor + 1;
        }
        ++cursor;
    }
    return field_count == (size_t)DATA_FIELD_COUNT;
}

static FileStatus parse_record_line(char *line, WaterSample *sample)
{
    char *fields[DATA_FIELD_COUNT];

    if (line == NULL || sample == NULL || split_fields(line, fields) == 0) {
        return FILE_STATUS_INVALID_DATA;
    }
    if (strlen(fields[0]) > (size_t)MAX_ID_LENGTH ||
        strlen(fields[1]) > (size_t)MAX_LOCATION_LENGTH) {
        return FILE_STATUS_INVALID_DATA;
    }
    if (validation_validate_id(fields[0]) != VALIDATION_OK ||
        validation_validate_location(fields[1]) != VALIDATION_OK ||
        validation_parse_date(fields[2], &sample->date) != VALIDATION_OK ||
        validation_parse_double(fields[3], &sample->parameters.ph) != VALIDATION_OK ||
        validation_parse_double(fields[4], &sample->parameters.turbidity_ntu) != VALIDATION_OK ||
        validation_parse_double(fields[5], &sample->parameters.dissolved_oxygen_mg_l) != VALIDATION_OK ||
        validation_parse_double(fields[6], &sample->parameters.temperature_c) != VALIDATION_OK ||
        validation_parse_double(fields[7], &sample->parameters.chlorine_mg_l) != VALIDATION_OK) {
        return FILE_STATUS_INVALID_DATA;
    }
    if (validation_validate_parameters(&sample->parameters) != VALIDATION_OK) {
        return FILE_STATUS_INVALID_DATA;
    }
    memcpy(sample->id, fields[0], strlen(fields[0]) + 1U);
    memcpy(sample->location, fields[1], strlen(fields[1]) + 1U);
    return FILE_STATUS_OK;
}

static void drain_line(FILE *file)
{
    int character;
    do {
        character = fgetc(file);
    } while (character != '\n' && character != EOF);
}

FileStatus file_load(const char *path, WaterSampleStore *store,
                     size_t *loaded_count, size_t *error_line)
{
    FILE *file;
    WaterSampleStore temporary_store;
    char line[MAX_DATA_LINE_LENGTH];
    size_t line_number = 0U;
    FileStatus result = FILE_STATUS_OK;

    if (path == NULL || store == NULL) {
        return FILE_STATUS_INVALID_ARGUMENT;
    }
    if (loaded_count != NULL) {
        *loaded_count = 0U;
    }
    if (error_line != NULL) {
        *error_line = 0U;
    }
    file = fopen(path, "rb");
    if (file == NULL) {
        return errno == ENOENT ? FILE_STATUS_NOT_FOUND : FILE_STATUS_IO_ERROR;
    }
    if (record_store_init(&temporary_store) != RECORD_OK) {
        if (fclose(file) != 0) {
            return FILE_STATUS_IO_ERROR;
        }
        return FILE_STATUS_INVALID_ARGUMENT;
    }

    while (1) {
        long start_position = ftell(file);
        long end_position;
        size_t bytes_read;
        size_t length;
        char *content;

        if (start_position < 0) {
            result = FILE_STATUS_IO_ERROR;
            break;
        }
        if (fgets(line, (int)sizeof(line), file) == NULL) {
            break;
        }
        end_position = ftell(file);
        if (end_position < start_position) {
            result = FILE_STATUS_IO_ERROR;
            break;
        }
        bytes_read = (size_t)(end_position - start_position);
        ++line_number;
        if (bytes_read >= sizeof(line) ||
            memchr(line, '\0', bytes_read) != NULL) {
            drain_line(file);
            result = FILE_STATUS_INVALID_DATA;
            break;
        }
        length = strlen(line);
        if (length > 0U && line[length - 1U] != '\n' && feof(file) == 0) {
            drain_line(file);
            result = FILE_STATUS_INVALID_DATA;
            break;
        }
        if (length > 0U && line[length - 1U] == '\n') {
            line[--length] = '\0';
        }
        if (length > 0U && line[length - 1U] == '\r') {
            line[--length] = '\0';
        }
        content = line;
        while (isspace((unsigned char)*content) != 0) {
            ++content;
        }
        if (*content == '\0' || *content == '#') {
            continue;
        }
        {
            WaterSample sample = {0};
            RecordStatus add_status;
            result = parse_record_line(content, &sample);
            if (result != FILE_STATUS_OK) {
                break;
            }
            add_status = record_add(&temporary_store, &sample);
            if (add_status == RECORD_FULL) {
                result = FILE_STATUS_TOO_MANY_RECORDS;
                break;
            }
            if (add_status != RECORD_OK) {
                result = FILE_STATUS_INVALID_DATA;
                break;
            }
        }
    }
    if (result == FILE_STATUS_OK && ferror(file) != 0) {
        result = FILE_STATUS_IO_ERROR;
    }
    if (fclose(file) != 0 && result == FILE_STATUS_OK) {
        result = FILE_STATUS_IO_ERROR;
    }
    if (result != FILE_STATUS_OK) {
        if (error_line != NULL &&
            (result == FILE_STATUS_INVALID_DATA ||
             result == FILE_STATUS_TOO_MANY_RECORDS)) {
            *error_line = line_number;
        }
        return result;
    }
    *store = temporary_store;
    if (loaded_count != NULL) {
        *loaded_count = temporary_store.count;
    }
    return FILE_STATUS_OK;
}

FileStatus file_save(const char *path, const WaterSampleStore *store)
{
    char temporary_path[MAX_FILE_PATH_LENGTH];
    char backup_path[MAX_FILE_PATH_LENGTH];
    FILE *file;
    WaterSampleStore verified_store;
    size_t index;
    int written;
    int write_ok = 1;
    int had_original = 0;

    if (path == NULL || store == NULL || store->count > (size_t)MAX_RECORDS) {
        return FILE_STATUS_INVALID_ARGUMENT;
    }
    if (record_store_init(&verified_store) != RECORD_OK) {
        return FILE_STATUS_INVALID_ARGUMENT;
    }
    for (index = 0U; index < store->count; ++index) {
        if (record_add(&verified_store, &store->records[index]) != RECORD_OK) {
            return FILE_STATUS_INVALID_DATA;
        }
    }
    written = snprintf(temporary_path, sizeof(temporary_path), "%s.tmp", path);
    if (written < 0 || (size_t)written >= sizeof(temporary_path)) {
        return FILE_STATUS_INVALID_ARGUMENT;
    }
    written = snprintf(backup_path, sizeof(backup_path), "%s.bak", path);
    if (written < 0 || (size_t)written >= sizeof(backup_path)) {
        return FILE_STATUS_INVALID_ARGUMENT;
    }
    file = fopen(temporary_path, "w");
    if (file == NULL) {
        return FILE_STATUS_IO_ERROR;
    }
    for (index = 0U; index < store->count; ++index) {
        const WaterSample *sample = &store->records[index];
        if (fprintf(file, "%s|%s|%04d-%02d-%02d|%.6f|%.6f|%.6f|%.6f|%.6f\n",
                    sample->id, sample->location, sample->date.year,
                    sample->date.month, sample->date.day,
                    sample->parameters.ph, sample->parameters.turbidity_ntu,
                    sample->parameters.dissolved_oxygen_mg_l,
                    sample->parameters.temperature_c,
                    sample->parameters.chlorine_mg_l) < 0) {
            write_ok = 0;
            break;
        }
    }
    if (fclose(file) != 0) {
        write_ok = 0;
    }
    if (write_ok == 0) {
        if (remove(temporary_path) != 0 && errno != ENOENT) {
            return FILE_STATUS_IO_ERROR;
        }
        return FILE_STATUS_IO_ERROR;
    }

    /* Move the old file aside first: this also works on Windows, where
       rename() generally cannot replace an existing destination. */
    if (remove(backup_path) != 0 && errno != ENOENT) {
        if (remove(temporary_path) != 0 && errno != ENOENT) {
            return FILE_STATUS_IO_ERROR;
        }
        return FILE_STATUS_IO_ERROR;
    }
    if (rename(path, backup_path) == 0) {
        had_original = 1;
    } else if (errno != ENOENT) {
        if (remove(temporary_path) != 0 && errno != ENOENT) {
            return FILE_STATUS_IO_ERROR;
        }
        return FILE_STATUS_IO_ERROR;
    }
    if (rename(temporary_path, path) != 0) {
        if (had_original != 0 && rename(backup_path, path) != 0) {
            return FILE_STATUS_IO_ERROR;
        }
        if (remove(temporary_path) != 0 && errno != ENOENT) {
            return FILE_STATUS_IO_ERROR;
        }
        return FILE_STATUS_IO_ERROR;
    }
    if (had_original != 0 && remove(backup_path) != 0) {
        return FILE_STATUS_IO_ERROR;
    }
    return FILE_STATUS_OK;
}

const char *file_status_message(FileStatus status)
{
    switch (status) {
    case FILE_STATUS_OK:
        return "success";
    case FILE_STATUS_NOT_FOUND:
        return "data file does not exist";
    case FILE_STATUS_INVALID_ARGUMENT:
        return "invalid file operation argument";
    case FILE_STATUS_IO_ERROR:
        return "file input/output operation failed";
    case FILE_STATUS_INVALID_DATA:
        return "data file contains an invalid record";
    case FILE_STATUS_TOO_MANY_RECORDS:
        return "data file exceeds the maximum record count";
    default:
        return "unknown file operation result";
    }
}
