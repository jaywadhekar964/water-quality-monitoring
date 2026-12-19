#include "file_handler.h"
#include "record.h"
#include "ui.h"

#include <stdio.h>

#define DATA_FILE_PATH "data/sample_data.txt"
#define REPORT_FILE_PATH "summary_report.txt"

int main(void)
{
    WaterSampleStore store;
    FileStatus load_status;
    FileStatus save_status;
    size_t loaded_count = 0U;
    size_t error_line = 0U;

    if (record_store_init(&store) != RECORD_OK) {
        fputs("Could not initialise the record store.\n", stderr);
        return 1;
    }
    load_status = file_load(DATA_FILE_PATH, &store, &loaded_count, &error_line);
    if (load_status == FILE_STATUS_NOT_FOUND) {
        puts("No existing data file; starting with an empty record store.");
    } else if (load_status != FILE_STATUS_OK) {
        fprintf(stderr, "Could not load %s: %s", DATA_FILE_PATH,
                file_status_message(load_status));
        if (error_line > 0U) {
            fprintf(stderr, " at line %zu", error_line);
        }
        fputc('.' , stderr);
        fputc('\n', stderr);
        return 1;
    } else {
        printf("Loaded %zu sample record(s) from %s.\n", loaded_count,
               DATA_FILE_PATH);
    }

    ui_run_menu(&store, DATA_FILE_PATH, REPORT_FILE_PATH);

    save_status = file_save(DATA_FILE_PATH, &store);
    if (save_status != FILE_STATUS_OK) {
        fprintf(stderr, "Final save failed: %s.\n",
                file_status_message(save_status));
        return 1;
    }
    puts("Data saved. Goodbye.");
    return 0;
}
