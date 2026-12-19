#include "ui.h"

#include "file_handler.h"
#include "report.h"
#include "validation.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

typedef enum {
    INPUT_RESULT_OK = 0,
    INPUT_RESULT_EOF,
    INPUT_RESULT_TOO_LONG
} InputResult;

enum {
    MENU_EXIT = 0,
    MENU_ADD_SAMPLE = 1,
    MENU_LIST_SAMPLES = 2,
    MENU_SEARCH_ID = 3,
    MENU_SEARCH_LOCATION = 4,
    MENU_UPDATE_SAMPLE = 5,
    MENU_DELETE_SAMPLE = 6,
    MENU_LOCATION_STATISTICS = 7,
    MENU_SORT_RECORDS = 8,
    MENU_GENERATE_REPORT = 9,
    MENU_MIN_CHOICE = MENU_EXIT,
    MENU_MAX_CHOICE = MENU_GENERATE_REPORT,
    SORT_CHOICE_ID = 1,
    SORT_CHOICE_DATE = 2
};

#define MENU_INPUT_CAPACITY 32
#define NUMERIC_INPUT_CAPACITY 64
#define SEARCH_ID_INPUT_CAPACITY 64
#define LOCATION_INPUT_CAPACITY 128
#define DATE_INPUT_CAPACITY 32
#define CONFIRMATION_INPUT_CAPACITY 16

static InputResult read_line(const char *prompt, char *buffer, size_t capacity)
{
    char *newline;
    size_t length;

    if (prompt == NULL || buffer == NULL || capacity < 2U) {
        return INPUT_RESULT_EOF;
    }
    printf("%s", prompt);
    if (fgets(buffer, (int)capacity, stdin) == NULL) {
        return INPUT_RESULT_EOF;
    }
    newline = strchr(buffer, '\n');
    if (newline != NULL) {
        *newline = '\0';
    } else if (feof(stdin) == 0) {
        int character;
        do {
            character = getchar();
        } while (character != '\n' && character != EOF);
        buffer[0] = '\0';
        return INPUT_RESULT_TOO_LONG;
    }
    length = strlen(buffer);
    if (length > 0U && buffer[length - 1U] == '\r') {
        buffer[length - 1U] = '\0';
    }
    return INPUT_RESULT_OK;
}

static int prompt_text(const char *prompt, char *buffer, size_t capacity)
{
    InputResult result = read_line(prompt, buffer, capacity);
    if (result == INPUT_RESULT_TOO_LONG) {
        puts("Input is too long. Please try the operation again.");
        return 0;
    }
    return result == INPUT_RESULT_OK;
}

static int prompt_parameters(WaterParameters *parameters)
{
    char input[NUMERIC_INPUT_CAPACITY];
    ValidationStatus status;

    if (parameters == NULL) {
        return 0;
    }
    if (!prompt_text("pH (0-14): ", input, sizeof(input))) {
        return 0;
    }
    status = validation_parse_double(input, &parameters->ph);
    if (status != VALIDATION_OK) {
        printf("Invalid pH: %s.\n", validation_status_message(status));
        return 0;
    }
    if (!prompt_text("Turbidity NTU (0-1000): ", input, sizeof(input))) {
        return 0;
    }
    status = validation_parse_double(input, &parameters->turbidity_ntu);
    if (status != VALIDATION_OK) {
        printf("Invalid turbidity: %s.\n", validation_status_message(status));
        return 0;
    }
    if (!prompt_text("Dissolved oxygen mg/L (0-20): ", input, sizeof(input))) {
        return 0;
    }
    status = validation_parse_double(input, &parameters->dissolved_oxygen_mg_l);
    if (status != VALIDATION_OK) {
        printf("Invalid dissolved oxygen: %s.\n", validation_status_message(status));
        return 0;
    }
    if (!prompt_text("Temperature C (0-50): ", input, sizeof(input))) {
        return 0;
    }
    status = validation_parse_double(input, &parameters->temperature_c);
    if (status != VALIDATION_OK) {
        printf("Invalid temperature: %s.\n", validation_status_message(status));
        return 0;
    }
    if (!prompt_text("Chlorine residual mg/L (0-5): ", input, sizeof(input))) {
        return 0;
    }
    status = validation_parse_double(input, &parameters->chlorine_mg_l);
    if (status != VALIDATION_OK) {
        printf("Invalid chlorine residual: %s.\n",
               validation_status_message(status));
        return 0;
    }
    status = validation_validate_parameters(parameters);
    if (status != VALIDATION_OK) {
        printf("Parameter validation failed: %s.\n",
               validation_status_message(status));
        return 0;
    }
    return 1;
}

static int prompt_sample(WaterSample *sample)
{
    char id_text[MAX_ID_LENGTH + 2];
    char location_text[MAX_LOCATION_LENGTH + 2];
    char date_text[DATE_INPUT_CAPACITY];
    ValidationStatus validation_status;

    if (sample == NULL) {
        return 0;
    }
    if (!prompt_text("Sample ID (1-15 letters/digits/hyphens): ",
                     id_text, sizeof(id_text))) {
        return 0;
    }
    validation_status = validation_validate_id(id_text);
    if (validation_status != VALIDATION_OK) {
        printf("Invalid sample ID: %s.\n",
               validation_status_message(validation_status));
        return 0;
    }
    memcpy(sample->id, id_text, strlen(id_text) + 1U);
    if (!prompt_text("Location (1-40 characters): ", location_text,
                     sizeof(location_text))) {
        return 0;
    }
    validation_status = validation_validate_location(location_text);
    if (validation_status != VALIDATION_OK) {
        printf("Invalid location: %s.\n",
               validation_status_message(validation_status));
        return 0;
    }
    memcpy(sample->location, location_text, strlen(location_text) + 1U);
    if (!prompt_text("Date (YYYY-MM-DD): ", date_text, sizeof(date_text))) {
        return 0;
    }
    validation_status = validation_parse_date(date_text, &sample->date);
    if (validation_status != VALIDATION_OK) {
        printf("Invalid date: %s.\n", validation_status_message(validation_status));
        return 0;
    }
    return prompt_parameters(&sample->parameters);
}

static void print_sample(const WaterSample *sample)
{
    if (sample == NULL) {
        return;
    }
    printf("ID: %s | Location: %s | Date: %04d-%02d-%02d\n",
           sample->id, sample->location, sample->date.year,
           sample->date.month, sample->date.day);
    printf("  pH %.2f | Turbidity %.2f NTU | DO %.2f mg/L | "
           "Temperature %.2f C | Chlorine %.2f mg/L\n",
           sample->parameters.ph, sample->parameters.turbidity_ntu,
           sample->parameters.dissolved_oxygen_mg_l,
           sample->parameters.temperature_c, sample->parameters.chlorine_mg_l);
    printf("  Quality status: %s\n",
           record_status_name(record_get_quality_status(sample)));
}

static void save_after_change(const WaterSampleStore *store,
                              const char *data_path)
{
    FileStatus status = file_save(data_path, store);
    if (status == FILE_STATUS_OK) {
        puts("Changes saved.");
    } else {
        printf("Warning: %s. Changes remain in memory until a save succeeds.\n",
               file_status_message(status));
    }
}

static void add_sample(WaterSampleStore *store, const char *data_path)
{
    WaterSample sample = {0};
    RecordStatus status;

    if (!prompt_sample(&sample)) {
        puts("Add operation cancelled.");
        return;
    }
    status = record_add(store, &sample);
    if (status != RECORD_OK) {
        if (status == RECORD_DUPLICATE_ID) {
            puts("A sample with that ID already exists.");
        } else if (status == RECORD_FULL) {
            puts("The record store is full.");
        } else {
            puts("The sample could not be added; check its fields.");
        }
        return;
    }
    puts("Sample added successfully.");
    printf("Derived status: %s\n", record_status_name(record_get_quality_status(&sample)));
    save_after_change(store, data_path);
}

static void list_samples(const WaterSampleStore *store)
{
    size_t index;

    if (store->count == 0U) {
        puts("No sample records are available.");
        return;
    }
    for (index = 0U; index < store->count; ++index) {
        print_sample(&store->records[index]);
    }
    printf("Displayed %zu sample(s).\n", store->count);
}

static void search_by_id(const WaterSampleStore *store)
{
    char id[SEARCH_ID_INPUT_CAPACITY];
    const WaterSample *sample;
    ValidationStatus status;

    if (!prompt_text("Enter sample ID: ", id, sizeof(id))) {
        return;
    }
    status = validation_validate_id(id);
    if (status != VALIDATION_OK) {
        printf("Invalid ID: %s.\n", validation_status_message(status));
        return;
    }
    sample = record_find_by_id(store, id);
    if (sample == NULL) {
        puts("No sample found with that ID.");
    } else {
        print_sample(sample);
    }
}

static int location_matches(const char *left, const char *right)
{
    while (*left != '\0' && *right != '\0') {
        if (tolower((unsigned char)*left) != tolower((unsigned char)*right)) {
            return 0;
        }
        ++left;
        ++right;
    }
    return *left == '\0' && *right == '\0';
}

static void search_by_location(const WaterSampleStore *store)
{
    char location[LOCATION_INPUT_CAPACITY];
    size_t index;
    size_t matches = 0U;

    if (!prompt_text("Enter location: ", location, sizeof(location))) {
        return;
    }
    if (validation_validate_location(location) != VALIDATION_OK) {
        puts("Invalid location text.");
        return;
    }
    for (index = 0U; index < store->count; ++index) {
        if (location_matches(store->records[index].location, location) != 0) {
            print_sample(&store->records[index]);
            ++matches;
        }
    }
    printf("Found %zu sample(s) for location '%s'.\n", matches, location);
}

static void update_sample(WaterSampleStore *store, const char *data_path)
{
    char existing_id[SEARCH_ID_INPUT_CAPACITY];
    WaterSample replacement = {0};
    RecordStatus status;

    if (!prompt_text("ID of sample to modify: ", existing_id,
                     sizeof(existing_id))) {
        return;
    }
    if (record_find_by_id(store, existing_id) == NULL) {
        puts("No sample found with that ID.");
        return;
    }
    puts("Enter the complete replacement record (the sample ID may be changed).");
    if (!prompt_sample(&replacement)) {
        puts("Update operation cancelled.");
        return;
    }
    status = record_update(store, existing_id, &replacement);
    if (status == RECORD_OK) {
        puts("Sample updated successfully.");
        save_after_change(store, data_path);
    } else if (status == RECORD_DUPLICATE_ID) {
        puts("The replacement ID belongs to another sample.");
    } else if (status == RECORD_NOT_FOUND) {
        puts("The original sample was not found.");
    } else {
        puts("The replacement record is invalid.");
    }
}

static void delete_sample(WaterSampleStore *store, const char *data_path)
{
    char id[SEARCH_ID_INPUT_CAPACITY];
    char confirmation[CONFIRMATION_INPUT_CAPACITY];
    RecordStatus status;

    if (!prompt_text("ID of sample to delete: ", id, sizeof(id))) {
        return;
    }
    if (record_find_by_id(store, id) == NULL) {
        puts("No sample found with that ID.");
        return;
    }
    if (!prompt_text("Confirm deletion? (y/N): ", confirmation,
                     sizeof(confirmation))) {
        return;
    }
    if (strcmp(confirmation, "y") != 0 && strcmp(confirmation, "Y") != 0) {
        puts("Deletion cancelled.");
        return;
    }
    status = record_delete(store, id);
    if (status == RECORD_OK) {
        puts("Sample deleted.");
        save_after_change(store, data_path);
    } else {
        puts("The sample could not be deleted.");
    }
}

static void print_parameter_statistics(const char *name,
                                       const ParameterStatistics *statistics,
                                       const char *unit)
{
    printf("%-24s count=%zu average=%.3f %s min=%.3f max=%.3f\n",
           name, statistics->count, statistics->average, unit,
           statistics->minimum, statistics->maximum);
}

static void location_statistics(const WaterSampleStore *store)
{
    char location[LOCATION_INPUT_CAPACITY];
    LocationStatistics statistics;
    RecordStatus status;

    if (!prompt_text("Enter location for statistics: ", location,
                     sizeof(location))) {
        return;
    }
    status = record_calculate_location_statistics(store, location, &statistics);
    if (status == RECORD_NOT_FOUND) {
        puts("No records were found for that location.");
        return;
    }
    if (status != RECORD_OK) {
        puts("Could not calculate statistics; check the location.");
        return;
    }
    printf("Statistics for %s (%zu sample(s))\n", location,
           statistics.sample_count);
    print_parameter_statistics("pH", &statistics.ph, "");
    print_parameter_statistics("Turbidity", &statistics.turbidity_ntu, "NTU");
    print_parameter_statistics("Dissolved oxygen", &statistics.dissolved_oxygen_mg_l,
                                "mg/L");
    print_parameter_statistics("Temperature", &statistics.temperature_c, "C");
    print_parameter_statistics("Chlorine residual", &statistics.chlorine_mg_l,
                                "mg/L");
}

static void sort_records(WaterSampleStore *store, const char *data_path)
{
    char choice_text[MENU_INPUT_CAPACITY];
    int choice;
    ReportStatus status;
    SortOrder order;

    if (!prompt_text("Sort by 1) ID  2) Date: ", choice_text,
                     sizeof(choice_text))) {
        return;
    }
    if (validation_parse_int_range(choice_text, SORT_CHOICE_ID, SORT_CHOICE_DATE, &choice) != VALIDATION_OK) {
        puts("Invalid sort choice. Enter 1 or 2.");
        return;
    }
    order = choice == SORT_CHOICE_ID ? SORT_BY_ID : SORT_BY_DATE;
    status = report_sort_records(store, order);
    if (status == REPORT_OK) {
        puts("Records sorted.");
        save_after_change(store, data_path);
        list_samples(store);
    } else {
        printf("Sort failed: %s.\n", report_status_message(status));
    }
}

static void generate_report(const WaterSampleStore *store,
                            const char *report_path)
{
    ReportStatus status = report_generate_summary(store, report_path);
    if (status == REPORT_OK) {
        printf("Summary report generated: %s\n", report_path);
    } else {
        printf("Report generation failed: %s.\n", report_status_message(status));
    }
}

static void print_menu(void)
{
    puts("\n==== WATER QUALITY MONITORING SYSTEM ====");
    puts("1. Add sample");
    puts("2. List all samples");
    puts("3. Search sample by ID");
    puts("4. Search samples by location");
    puts("5. Modify sample");
    puts("6. Delete sample");
    puts("7. Location statistics");
    puts("8. Sort records");
    puts("9. Generate summary report");
    puts("0. Save and exit");
}

void ui_run_menu(WaterSampleStore *store, const char *data_path,
                 const char *report_path)
{
    char choice_text[MENU_INPUT_CAPACITY];
    int running = 1;

    if (store == NULL || data_path == NULL || report_path == NULL) {
        return;
    }
    while (running != 0) {
        int choice;
        InputResult input_result;

        print_menu();
        input_result = read_line("Select an option: ", choice_text,
                                 sizeof(choice_text));
        if (input_result == INPUT_RESULT_EOF) {
            puts("\nInput ended; returning to application shutdown.");
            break;
        }
        if (input_result == INPUT_RESULT_TOO_LONG ||
            validation_parse_int_range(choice_text, MENU_MIN_CHOICE, MENU_MAX_CHOICE, &choice) != VALIDATION_OK) {
            puts("Invalid menu choice. Enter a number from 0 to 9.");
            continue;
        }
        switch (choice) {
        case MENU_ADD_SAMPLE:
            add_sample(store, data_path);
            break;
        case MENU_LIST_SAMPLES:
            list_samples(store);
            break;
        case MENU_SEARCH_ID:
            search_by_id(store);
            break;
        case MENU_SEARCH_LOCATION:
            search_by_location(store);
            break;
        case MENU_UPDATE_SAMPLE:
            update_sample(store, data_path);
            break;
        case MENU_DELETE_SAMPLE:
            delete_sample(store, data_path);
            break;
        case MENU_LOCATION_STATISTICS:
            location_statistics(store);
            break;
        case MENU_SORT_RECORDS:
            sort_records(store, data_path);
            break;
        case MENU_GENERATE_REPORT:
            generate_report(store, report_path);
            break;
        case MENU_EXIT:
            running = 0;
            puts("Saving and exiting...");
            break;
        default:
            puts("Invalid menu choice.");
            break;
        }
    }
}
