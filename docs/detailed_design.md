# Detailed Design: Water Quality Monitoring and Record Management System

## 1. Design Overview

The program is a C11 console application. `main.c` controls lifecycle only. `ui.c` owns console interaction. Core business logic is in `record.c`; validation is centralised in `validation.c`; persistence is handled by `file_handler.c`; sorting and report output are handled by `report.c`.

The store is an in-memory fixed-size array of at most `MAX_RECORDS` samples. A sample's quality status is derived from its measurements and is not persisted as a separate field. This prevents a stored status from becoming stale if thresholds are updated in a future version.

## 2. Threshold Policy

These are **illustrative project screening thresholds** chosen to demonstrate deterministic classification. They are not a legal drinking-water compliance specification. A real plant must configure limits against the applicable current national, state and local standards, sampling method and intended use.

| Parameter | SAFE | WARNING | UNSAFE |
|---|---|---|---|
| pH | 6.5 through 8.5 inclusive | 6.0 to below 6.5; above 8.5 through 9.0 | Below 6.0 or above 9.0 |
| Turbidity | 0 through 1.0 NTU inclusive | Above 1.0 through 5.0 NTU | Above 5.0 NTU |
| Dissolved oxygen | 5.0 through 20.0 mg/L | 3.0 to below 5.0 mg/L | Below 3.0 mg/L |
| Temperature | 0 through 30.0 °C | Above 30.0 through 35.0 °C | Above 35.0 °C |
| Free chlorine residual | 0.20 through 0.50 mg/L inclusive | 0.10 to below 0.20; above 0.50 through 1.00 mg/L | Below 0.10 or above 1.00 mg/L |

**Aggregation rule:** UNSAFE takes precedence over WARNING, and WARNING takes precedence over SAFE. A sample is UNSAFE if any parameter is UNSAFE; otherwise it is WARNING if any parameter is WARNING; otherwise it is SAFE.

**Input ranges** (which are separate from status thresholds): pH 0–14; turbidity 0–1000 NTU; dissolved oxygen 0–20 mg/L; temperature 0–50 °C; chlorine residual 0–5 mg/L. All values must be finite numbers.

## 3. Data Dictionary

| Field / type | Definition | Constraints |
|---|---|---|
| `id` / `char[16]` | Sample identifier | 1–15 ASCII letters, digits or hyphens; unique; case-sensitive. |
| `location` / `char[41]` | Sampling location | 1–40 printable characters; pipe (`|`) and control characters prohibited. Location filtering is case-insensitive exact match. |
| `date.day` / `int` | Calendar day | Must form a real date. |
| `date.month` / `int` | Calendar month | 1–12. |
| `date.year` / `int` | Calendar year | 2000–2100 inclusive; leap years validated. |
| `ph` / `double` | pH | 0–14. |
| `turbidity_ntu` / `double` | Turbidity | 0–1000 NTU. |
| `dissolved_oxygen_mg_l` / `double` | Dissolved oxygen | 0–20 mg/L. |
| `temperature_c` / `double` | Temperature | 0–50 °C. |
| `chlorine_mg_l` / `double` | Chlorine residual | 0–5 mg/L. |
| `count` / `size_t` | Active records in store | 0–500. |
| `QualityStatus` / `enum` | Derived sample status | `QUALITY_SAFE`, `QUALITY_WARNING`, `QUALITY_UNSAFE`. |

## 4. Module Specifications and Public Interfaces

### 4.1 `record.h` / `record.c`

The module owns the in-memory data model and business operations.

| Function | Preconditions | Postconditions / return |
|---|---|---|
| `record_store_init(store)` | `store != NULL` | Clears the store and sets `count` to zero; returns `RECORD_OK`, otherwise `RECORD_INVALID_ARGUMENT`. |
| `record_add(store, sample)` | Both pointers non-NULL; sample fields valid | Appends one record only if ID is unique and capacity remains; returns `RECORD_OK`, `RECORD_INVALID`, `RECORD_DUPLICATE_ID`, `RECORD_FULL` or `RECORD_INVALID_ARGUMENT`. |
| `record_find_by_id(store, id)` | Store and non-empty ID supplied | Returns a pointer to the matching record or `NULL`. |
| `record_update(store, existing_id, replacement)` | Store, ID and replacement supplied | Replaces the matching record after validation and uniqueness checks; returns `RECORD_OK`, `RECORD_NOT_FOUND`, `RECORD_DUPLICATE_ID`, `RECORD_INVALID` or `RECORD_INVALID_ARGUMENT`. |
| `record_delete(store, id)` | Store and ID supplied | Removes the match and compacts the array; returns `RECORD_OK`, `RECORD_NOT_FOUND` or `RECORD_INVALID_ARGUMENT`. |
| `record_get_quality_status(sample)` | Non-NULL sample | Returns the most severe derived status; invalid pointer returns `QUALITY_UNSAFE` defensively. Callers should validate before storing. |
| `record_status_name(status)` | Any enum value | Returns a stable display string; unknown values return `"UNKNOWN"`. |
| `record_calculate_location_statistics(store, location, out)` | Non-NULL arguments; valid location | Fills count, mean, minimum and maximum for all five parameters; returns `RECORD_NOT_FOUND` if no location matches. |

Location equality is case-insensitive exact matching. The statistics mean is the arithmetic mean over all matching samples; no readings are discarded.

### 4.2 `validation.h` / `validation.c`

| Function | Preconditions | Postconditions / return |
|---|---|---|
| `validation_validate_id(id)` | Pointer may be NULL | `VALIDATION_OK` only for 1–15 permitted characters; otherwise a specific validation code. |
| `validation_validate_location(location)` | Pointer may be NULL | `VALIDATION_OK` only for 1–40 printable characters excluding `|` and control characters. |
| `validation_validate_date(date)` | Pointer may be NULL | Checks year, month, day and leap-year rules. |
| `validation_validate_parameters(parameters)` | Pointer may be NULL | Checks finite values and all five physical input ranges. |
| `validation_parse_double(text, out)` | Non-NULL text and output | Parses a complete finite numeric string; rejects trailing non-whitespace text and range overflow. |
| `validation_parse_int_range(text, min, max, out)` | Non-NULL text/output; `min <= max` | Parses a complete integer within the inclusive range. |
| `validation_parse_date(text, out)` | Non-NULL arguments | Parses strict `YYYY-MM-DD`, then validates the calendar date. |
| `validation_status_message(status)` | Any enum value | Returns a readable explanation. |

### 4.3 `file_handler.h` / `file_handler.c`

| Function | Preconditions | Postconditions / return |
|---|---|---|
| `file_load(path, store, loaded_count, error_line)` | Non-NULL path and store | Loads into a temporary store and replaces `*store` only after the complete file parses successfully. Missing file returns `FILE_STATUS_NOT_FOUND`; malformed content returns `FILE_STATUS_INVALID_DATA` and the offending line number. |
| `file_save(path, store)` | Non-NULL path and store; store count <= capacity | Writes all records to `path.tmp`, checks writes and close, then renames the temporary file to the requested path. Returns `FILE_STATUS_OK` or a specific error. |
| `file_status_message(status)` | Any enum value | Returns a readable explanation. |

File format: one sample per line, exactly eight pipe-separated fields:

```text
ID|Location|YYYY-MM-DD|pH|Turbidity_NTU|Dissolved_Oxygen_mg_L|Temperature_C|Chlorine_mg_L
```

A line beginning with `#` after optional leading whitespace is a comment. Empty lines are ignored. Numeric values use a decimal point, not a locale-specific decimal separator. The location field cannot contain `|`. The parser rejects extra/missing fields, invalid dates, out-of-range or non-finite numbers, duplicate IDs, overlong lines and more than 500 records. The entire load is transactional.

### 4.4 `report.h` / `report.c`

| Function | Preconditions | Postconditions / return |
|---|---|---|
| `report_sort_records(store, order)` | Non-NULL store; count <= capacity | Sorts in place by ID or chronological date (ID breaks equal-date ties). Returns `REPORT_OK` or an argument/order error. |
| `report_generate_summary(store, path)` | Non-NULL store/path | Writes sample total, count per quality status and an unsafe-sample list. Checks each output operation and close. |
| `report_status_message(status)` | Any enum value | Returns a readable explanation. |

### 4.5 `ui.h` / `ui.c`

`ui_run_menu(store, data_path, report_path)` owns the interactive menu. Every prompt reads a complete line using `fgets`; overlong lines are drained and rejected. The UI calls validation before business operations and invokes `file_save` after successful mutations. A final save is also performed by `main.c` when the menu returns.

### 4.6 `main.c`

`main` initialises the store, loads data, handles a missing initial file as an empty store, stops safely on invalid data or I/O errors, starts the menu, saves on exit and returns a meaningful process status. No CRUD, parsing or report implementation belongs in `main.c`.

## 4.7 Public C Function Prototypes

The declarations below are the module-facing API. The corresponding headers also document pointer expectations and return codes beside each declaration.

```c
/* record.h */
RecordStatus record_store_init(WaterSampleStore *store);
RecordStatus record_add(WaterSampleStore *store, const WaterSample *sample);
const WaterSample *record_find_by_id(const WaterSampleStore *store, const char *id);
RecordStatus record_update(WaterSampleStore *store, const char *existing_id,
                           const WaterSample *replacement);
RecordStatus record_delete(WaterSampleStore *store, const char *id);
QualityStatus record_get_quality_status(const WaterSample *sample);
const char *record_status_name(QualityStatus status);
RecordStatus record_calculate_location_statistics(
    const WaterSampleStore *store, const char *location,
    LocationStatistics *statistics);

/* validation.h */
ValidationStatus validation_validate_id(const char *id);
ValidationStatus validation_validate_location(const char *location);
ValidationStatus validation_validate_date(const SampleDate *date);
ValidationStatus validation_validate_parameters(const WaterParameters *parameters);
ValidationStatus validation_parse_double(const char *text, double *value);
ValidationStatus validation_parse_int_range(const char *text, int minimum,
                                            int maximum, int *value);
ValidationStatus validation_parse_date(const char *text, SampleDate *date);
const char *validation_status_message(ValidationStatus status);

/* file_handler.h */
FileStatus file_load(const char *path, WaterSampleStore *store,
                     size_t *loaded_count, size_t *error_line);
FileStatus file_save(const char *path, const WaterSampleStore *store);
const char *file_status_message(FileStatus status);

/* report.h */
ReportStatus report_sort_records(WaterSampleStore *store, SortOrder order);
ReportStatus report_generate_summary(const WaterSampleStore *store,
                                     const char *path);
const char *report_status_message(ReportStatus status);

/* ui.h */
void ui_run_menu(WaterSampleStore *store, const char *data_path,
                 const char *report_path);
```

## 5. Input-Validation Plan

1. Read one complete input line with `fgets` into a named-size buffer.
2. Detect a missing newline when the buffer fills; drain the remainder and reject the line rather than parsing a truncated value.
3. Parse integers with `strtol` and decimals with `strtod`; check that at least one character was consumed, reject range errors, require only trailing whitespace, and reject non-finite decimals with `isfinite`.
4. Validate IDs and locations before any record operation.
5. Parse dates in the exact `YYYY-MM-DD` format and validate month lengths and leap years.
6. Validate all five numeric fields against inclusive physical input bounds.
7. Enforce duplicate ID and capacity checks in the record module as a second line of defence.
8. Reject invalid menu choices without performing an action.

## 6. Error-Handling Strategy

- Public functions check pointer arguments and return enums rather than terminating the process.
- A failed add/update/delete does not partially modify the store.
- A malformed data file is rejected as a whole; the current in-memory store remains unchanged.
- File open, read, write, close and rename failures are surfaced as `FileStatus` values.
- A failed temporary save removes the temporary file where possible and leaves the previous data file intact.
- The UI prints an explanatory message and returns to the menu after recoverable user errors.
- `main` exits with a non-zero status on unrecoverable startup or final-save failure.

## 7. Flowcharts

### 7.1 Main lifecycle

```text
 [Start]
    |
    v
[Initialise empty store]
    |
    v
[Load data file] -- missing --> [Continue with empty store]
    | success                         |
    v                                 |
[Load error?] -- yes --> [Print error and exit non-zero]
    |
    no
    v
[Run UI menu loop]
    |
    v
[Save store on exit]
    |
    +-- save failed --> [Print error / non-zero exit]
    |
    v
  [Exit]
```

### 7.2 Menu loop

```text
[Display menu]
      |
      v
[Read complete line with fgets]
      | EOF ----------------------> [Return to main for final save]
      v
[Parse integer choice 0..9]
      | invalid ------------------> [Display rejection; repeat menu]
      v
[Dispatch selected operation]
      | choice 0 ----------------> [Leave menu loop]
      |
      +--------------------------> [Run action; return to menu]
```

### 7.3 Add sample

```text
[Choose Add]
     |
     v
[Read ID, location, date, measurements]
     |
     v
[Validate all fields] -- invalid --> [Explain error; return to menu]
     |
     v
[Check duplicate ID and capacity]
     | failure --> [Explain error; return to menu]
     v
[Append sample]
     |
     v
[Save data file] -- failure --> [Warn; keep in-memory sample]
     |
     v
[Display derived quality status]
```

### 7.4 Search sample

```text
[Choose Search by ID]
     |
     v
[Read ID]
     |
     v
[Validate ID] -- invalid --> [Explain error]
     |
     v
[Find exact ID]
     | not found --> [Display not found]
     v
[Display sample and derived status]
```

### 7.5 Generate report

```text
[Choose Generate Report]
     |
     v
[Count SAFE / WARNING / UNSAFE]
     |
     v
[Open report file]
     | failure --> [Display I/O error]
     v
[Write totals and status counts]
     |
     v
[Write each UNSAFE sample]
     |
     v
[Check close result]
     | failure --> [Display I/O error]
     v
[Display success path]
```

## 8. Unit-Test Plan

Google Test tests call the C API through headers that use `extern "C"`. Test data is created in local variables or in unique temporary files. Every test that creates a file removes it after assertions; a fixture destructor is used where appropriate.

| Module / function | Positive cases | Negative cases | Boundary cases |
|---|---|---|---|
| `validation_validate_id` | Valid alpha-numeric ID and hyphenated ID | Empty ID, illegal punctuation | Exactly 1 and 15 characters accepted; 16 rejected |
| `validation_validate_date` / `validation_parse_date` | Leap-day date in leap year | Invalid month/day and malformed string | 2000 and 2100 bounds; 2024-02-29 valid, 2023-02-29 invalid |
| `validation_validate_parameters` | Values inside all ranges | NaN and values outside physical ranges | pH 0/14, turbidity 0/1000, temperature 0/50 |
| `record_add` / `record_find_by_id` | Add and retrieve a valid unique sample | Duplicate ID and NULL arguments | Capacity at `MAX_RECORDS` |
| `record_get_quality_status` | Safe readings and warning readings | Unsafe parameter | Threshold edges such as pH 6.5 and turbidity 5.0/5.01 |
| `record_calculate_location_statistics` | Multiple matching records produce expected means/min/max | Unknown location | Single-record statistics |
| `report_sort_records` | ID and date ordering | Invalid order and NULL store | Equal dates ordered by ID |
| `report_generate_summary` | Report contains counts and unsafe IDs | Invalid path | Empty store report |
| `file_load` | Valid records loaded | Malformed line and duplicate IDs | Empty file and maximum capacity |

The supplied suite contains more than ten independent tests across validation, record and report modules. The Makefile uses `g++` to compile test files and link the C object files, excluding `main.c` and the interactive UI.

## 9. Requirement Traceability

| Requirement | Implementation location |
|---|---|
| FR-01, FR-06, FR-07 | `ui.c`, `record.c` |
| FR-02, FR-03 | `validation.c`, `record.c` |
| FR-04, FR-05 | `record.c`, `ui.c` |
| FR-08, FR-09 | `record.c` |
| FR-10, FR-11 | `report.c`, `ui.c` |
| FR-12, FR-13 | `file_handler.c`, `main.c`, `ui.c` |
| NFR: modular C11 build | all source/header modules and `Makefile` |
| NFR: safe input / checked file I/O | `ui.c`, `validation.c`, `file_handler.c`, `report.c` |
| NFR: C++ tests | `extern "C"` guards in public headers and `tests/` |
