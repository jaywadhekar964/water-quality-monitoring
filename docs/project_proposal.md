# Project Proposal: Water Quality Monitoring and Record Management System

## 1. Student Information

| Field | Details |
|---|---|
| Student name | `jay wadhekar` |
| Roll number | `33` |
| Programme / branch | `ENTC` |
| Year / semester | `second year` |
| Institute | `P.V.G,pune` |
| Academic year | `2026-27` |
| Project guide | `prof.vaishali gongane` |

## 2. Project Title

**Water Quality Monitoring and Record Management System**

## 3. Engineering Scenario

Municipal water-treatment plants and water-supply stations collect samples at routine intervals. Technicians measure pH, turbidity, dissolved oxygen, temperature and residual chlorine. When readings are maintained only in paper registers, it is difficult to retrieve older samples, compare locations, notice unsafe readings and prepare consistent review reports.

The proposed application is a single-user, menu-driven console system for maintaining those sample records. It is intended as a small educational prototype for environmental monitoring and utility-management workflows.

## 4. Problem Statement

Manual water-quality registers make sample retrieval, validation, trend summaries and reporting slow and error-prone. A missing, mistyped or duplicated record can reduce the usefulness of a monitoring history. The project will provide a structured, persistent record store that validates inputs, classifies sample quality, supports searches and updates, calculates location statistics, and produces a text summary of unsafe samples.

## 5. Proposed Solution

Develop a modular application in standard C. Each sample will contain a unique ID, location, calendar date and five measured parameters. The application will:

1. Validate identifiers, text, dates and physical measurement ranges before accepting a record.
2. Store up to a named maximum of 500 samples in a fixed-size array.
3. Derive SAFE, WARNING or UNSAFE from documented thresholds, using the most severe parameter result as the sample status.
4. Search by ID or location, and support update and confirmed deletion.
5. Calculate count, average, minimum and maximum values for each parameter at a selected location.
6. Sort records by ID or date.
7. Load and save a pipe-delimited text file and generate a separate summary report.
8. Reject malformed input and malformed data files without crashing or partially loading records.

## 6. Target Users

- **Lab technicians:** enter, view, locate and correct sample records.
- **Water-quality engineers:** compare readings across locations and review location statistics.
- **Plant supervisors:** review totals, quality-status counts and the list of unsafe samples.

The prototype does not implement simultaneous multi-user access or user accounts.

## 7. Scope

### In scope

- Console-based menu and interactive input using `fgets`.
- Add, list, find, location-filter, update and confirmed delete operations.
- Validation of unique IDs, location text, calendar dates and all five numeric ranges.
- Threshold-based sample status classification.
- Per-location count, average, minimum and maximum statistics.
- Sorting by sample ID and date.
- Text-file persistence and a generated text summary report.
- Defensive handling of invalid menu choices, malformed records and file errors.
- Unit tests for core record, validation and report functions using Google Test.

### Out of scope

- Live sensor, IoT, SCADA or laboratory-instrument integration.
- Automatic regulatory certification or legal compliance decisions.
- Network access, cloud storage, multi-user editing, authentication and role permissions.
- Database server, graphical interface, maps, notifications and predictive analytics.
- Laboratory calibration management or chain-of-custody workflows.

## 8. Functional Requirements

| ID | Requirement |
|---|---|
| FR-01 | Add a sample with ID, location, date and measured parameters. |
| FR-02 | Enforce a unique, non-empty, bounded ID containing only letters, digits and hyphens. |
| FR-03 | Validate all parameter values against configured physical input ranges. |
| FR-04 | Search for a sample by exact ID. |
| FR-05 | Search/filter samples by location (case-insensitive exact match). |
| FR-06 | Modify an existing sample record. The ID may also be changed, provided it remains valid and unique. |
| FR-07 | Delete a record only after an affirmative confirmation. |
| FR-08 | Derive SAFE, WARNING or UNSAFE from the documented threshold rules. |
| FR-09 | Calculate count, average, minimum and maximum for each parameter at a location. |
| FR-10 | Sort records by ID or date. |
| FR-11 | Write a summary report containing total samples, status counts and an unsafe-sample list. |
| FR-12 | Load records from and save records to a text data file. |
| FR-13 | Reject invalid menu choices and malformed file content without crashing. |

## 9. Non-Functional Requirements

- Separate responsibilities into `.c` and `.h` modules; `main.c` performs startup, loading, menu dispatch, final saving and shutdown only.
- Compile as C11 with `-Wall -Wextra -Wpedantic` and no compiler warnings.
- Check pointer arguments, input parsing, file operations, write operations and close results.
- Do not use `gets` or unbounded `%s`; read console and file lines with `fgets`.
- Define limits and threshold values as named constants.
- Use header guards and `extern "C"` linkage guards for C++ test compatibility.
- Keep file loading transactional: a malformed row rejects the file without replacing the in-memory store with a partial set.

## 10. Proposed Modules

| Module | Responsibility |
|---|---|
| `main.c` | Initialise the store, load persisted records, run the menu, save on exit and return an exit code. |
| `ui.c` | Console prompts, menu loop, display formatting and orchestration of user actions. |
| `record.c` | Store initialisation, add/find/update/delete, quality classification and location statistics. |
| `validation.c` | ID, location, date, numeric, parameter and menu-input validation. |
| `file_handler.c` | Parse and validate persisted records; write records safely to a text file. |
| `report.c` | Sort records and generate the summary report. |

## 11. Architecture Diagram

```text
+-------------------+
|   Lab Technician  |
| Engineer /        |
| Plant Supervisor  |
+---------+---------+
          |
          v
+-------------------+
|      ui.c         |  Menu, prompts, displays, action orchestration
+----+----+----+----+
     |    |    |
     |    |    +-------------------+
     |    |                        v
     |    |                 +--------------+
     |    +---------------->|  report.c    |----> summary_report.txt
     |                      | sorting      |
     v                      +--------------+
+-------------------+              ^
|     record.c      |--------------+
| CRUD, status,     |
| location stats    |
+----+---------+----+
     |         |
     v         v
+---------+ +----------------+
|validation| | file_handler.c |
|   .c     | | load / save    |
+---------+ +-------+--------+
                    |
                    v
             data/sample_data.txt

                 main.c
       startup -> load -> ui_run -> save -> exit
```

## 12. Application Workflow

1. `main` initialises an empty `WaterSampleStore`.
2. Existing records are loaded from `data/sample_data.txt`. A missing file starts an empty store; malformed content or an I/O failure is reported and startup stops without silently discarding data.
3. `ui_run_menu` repeatedly displays actions and reads a complete line using `fgets`.
4. The selected action validates text, date and numeric fields before calling the record module.
5. Successful add/update/delete/sort operations are saved immediately; the full store is saved again on normal exit.
6. Search and statistics results are displayed in the terminal.
7. Report generation writes `summary_report.txt` in the project root.

## 13. Planned C Concepts and Justification

- **`struct`:** groups the date, parameter measurements and sample fields into `WaterSample`; `WaterSampleStore` groups the fixed record array and its count.
- **`enum`:** represents quality, validation, record, file and report outcomes without unexplained numeric codes.
- **Fixed-size arrays:** provide predictable memory use for a maximum of 500 records and bounded text fields.
- **Pointers:** allow functions to operate on stores and records without copying the full record array; pointer arguments are checked for `NULL`.
- **File handling:** `fopen`, `fgets`, `fprintf`, `fclose`, `rename` and `remove` implement persistence and report generation with checked results.
- **Named constants:** make buffer limits, record capacity, physical input ranges and quality thresholds visible and maintainable.
- **Header files and linkage guards:** expose module interfaces and permit C++ Google Test files to link against C objects.
- **Functions and modular compilation:** separate validation, data operations, persistence, reporting and user interaction for easier testing and maintenance.

## 14. Acceptance Criteria

The project is considered complete when it builds with the documented warning flags, supports all menu operations, rejects invalid values and malformed files safely, correctly classifies SAFE/WARNING/UNSAFE examples, computes location statistics, writes the required report, and passes at least ten independent Google Test cases covering positive, negative and boundary conditions.
