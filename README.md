# Water Quality Monitoring and Record Management System

A modular C11 console application for recording routine water-quality samples, validating readings, classifying sample status, reviewing location statistics and generating a plain-text summary report.

> **Threshold note:** The SAFE / WARNING / UNSAFE rules in this academic prototype are illustrative screening rules. They are not a regulatory certification or a substitute for the applicable current drinking-water standard and laboratory procedures. A real plant must configure thresholds with its competent water-quality authority.

## 1. Problem

Water-treatment plants and supply stations routinely record pH, turbidity, dissolved oxygen, temperature and residual chlorine. Keeping these readings only in manual registers makes it difficult to detect unsafe readings, locate historical samples, compare a location over time and generate consistent reports. This application provides a validated, searchable, persistent record store and a simple reporting workflow.

## 2. Solution and Features

- Add a sample with a unique ID, location, date and five measurements.
- Validate IDs, location text, calendar dates, finite numeric values and physical input ranges.
- Search by exact sample ID or case-insensitive exact location.
- Modify records (including the ID, if the new ID is unique) and delete only after confirmation.
- Derive SAFE, WARNING or UNSAFE from the worst parameter result.
- Calculate count, average, minimum and maximum values per parameter for a location.
- Sort by ID or date.
- Load and save up to 500 records in a pipe-delimited text file.
- Generate a report with total records, counts by status and a list of unsafe samples.
- Reject malformed input and malformed data files without partially loading a file.

## 3. Architecture

`main.c` owns lifecycle only: initialise, load, run the menu, save and exit. `ui.c` handles console prompts and action orchestration. `record.c` owns CRUD operations, status classification and location statistics. `validation.c` owns input checks and parsers. `file_handler.c` loads and saves the text data file. `report.c` sorts records and creates the summary report.

See [`docs/architecture.md`](docs/architecture.md), [`docs/project_proposal.md`](docs/project_proposal.md) and [`docs/detailed_design.md`](docs/detailed_design.md).

## 4. Folder Structure

```text
water-quality-monitor/
├── src/
│   ├── main.c
│   ├── ui.c
│   ├── record.c
│   ├── validation.c
│   ├── file_handler.c
│   └── report.c
├── include/
│   ├── ui.h
│   ├── record.h
│   ├── validation.h
│   ├── file_handler.h
│   └── report.h
├── tests/
│   ├── test_record.cpp
│   ├── test_validation.cpp
│   └── test_report.cpp
├── data/
│   └── sample_data.txt
├── docs/
│   ├── project_proposal.md
│   ├── detailed_design.md
│   └── architecture.md
├── Makefile
├── README.md
├── .gitignore
└── LICENSE
```

The extra `ui.c` / `ui.h` module keeps `main.c` small and places interactive I/O outside the business-logic modules.

## 5. Data and Quality Rules

### Physical input ranges

| Parameter | Accepted input range |
|---|---:|
| pH | 0–14 |
| Turbidity | 0–1000 NTU |
| Dissolved oxygen | 0–20 mg/L |
| Temperature | 0–50 °C |
| Chlorine residual | 0–5 mg/L |

### Illustrative classification thresholds

| Parameter | SAFE | WARNING | UNSAFE |
|---|---|---|---|
| pH | 6.5–8.5 | 6.0–below 6.5; above 8.5–9.0 | below 6.0 or above 9.0 |
| Turbidity | up to 1.0 NTU | above 1.0–5.0 NTU | above 5.0 NTU |
| Dissolved oxygen | 5.0 mg/L or more | 3.0–below 5.0 mg/L | below 3.0 mg/L |
| Temperature | up to 30 °C | above 30–35 °C | above 35 °C |
| Chlorine residual | 0.20–0.50 mg/L | 0.10–below 0.20; above 0.50–1.00 mg/L | below 0.10 or above 1.00 mg/L |

A sample is UNSAFE if any parameter is UNSAFE. If none is UNSAFE, it is WARNING if any parameter is WARNING. Otherwise it is SAFE. All interval endpoints are inclusive as displayed. The code's named constants are in `include/record.h`.

### Data-file format

`data/sample_data.txt` contains one record per line, with exactly eight pipe-separated fields:

```text
ID|Location|YYYY-MM-DD|pH|Turbidity_NTU|Dissolved_Oxygen_mg_L|Temperature_C|Chlorine_mg_L
```

The supplied file has 12 records, including SAFE, WARNING and UNSAFE examples. An example generated report is also included at [`docs/sample_report.txt`](docs/sample_report.txt). Empty lines and comment lines beginning with `#` are ignored. The parser rejects duplicates, extra/missing fields, invalid dates, out-of-range/non-finite values, lines that exceed the buffer and more than 500 records. File loading is transactional: an invalid row leaves the current store unchanged.

## 6. C Concepts Used

- `struct`: `WaterSample`, `SampleDate`, `WaterParameters`, `WaterSampleStore` and statistics types group related data.
- `enum`: quality classifications and function result codes make outcomes explicit.
- Fixed-size arrays: bounded strings and the maximum 500-sample store provide predictable memory use.
- Pointers: module functions accept store/record pointers to avoid copying the full array; public functions check for NULL.
- File handling: `fopen`, `fgets`, `fprintf`, `fclose`, `rename` and `remove` implement persistence and report generation.
- Constants: buffer limits, physical ranges and classification thresholds are named constants.
- Header guards and `extern "C"`: C++ test translation units can include and link the C API.
- Separate compilation: each module is compiled into its own object file; the test executable links the core C objects and excludes `main.c` and `ui.c`.

## 7. Standards and Prerequisites

- C compiler: GCC or compatible C11 compiler.
- C++ compiler: G++ with C++17 support (used only for Google Test).
- GNU Make.
- Google Test development headers and libraries (`gtest`, `gtest_main`).
- `libm` for finite-number checks.

### Linux (Debian / Ubuntu)

```bash
sudo apt update
sudo apt install build-essential make libgtest-dev
```

Depending on the distribution package, Google Test may need to be built/installed from the packaged source before `-lgtest` and `-lgtest_main` are available.

### Windows

Use an environment that provides GNU Make, GCC and G++ (for example MSYS2 UCRT64 or MinGW-w64). Install the Google Test development package for the same toolchain and architecture, and make sure `gtest/gtest.h`, `libgtest` and `libgtest_main` are discoverable by the compiler/linker. The Makefile can be adjusted through `GTEST_CFLAGS` and `GTEST_LIBS` if Google Test is installed in a non-standard location. Do not mix libraries built for a different compiler or architecture.

## 8. Build, Run, Test and Clean

Run these commands from the project root:

```bash
make all
make run
make test
make clean
```

- `make all` compiles the C11 application with `-Wall -Wextra -Wpedantic`.
- `make run` builds if required and starts the menu.
- `make test` compiles the Google Test C++ files, links only the core C objects (not `main.c` or `ui.c`) and runs the unit tests.
- `make clean` removes object/dependency files, the build directory and generated summary report.

The build uses `-MMD -MP` for automatic header dependency tracking. Override `CC`, `CXX`, `CFLAGS`, `CXXFLAGS`, `GTEST_CFLAGS` or `GTEST_LIBS` when needed.

## 9. Sample Input and Output

### Sample data rows

```text
WQ-001|Central Plant|2026-12-01|7.200000|0.500000|7.800000|24.000000|0.350000
WQ-003|North Zone|2026-12-03|6.300000|2.000000|4.200000|31.000000|0.150000
WQ-004|North Zone|2026-12-04|7.100000|6.200000|6.000000|25.000000|0.300000
```

These rows illustrate SAFE, WARNING and UNSAFE classification respectively.

### Example console session

The exact display includes the full menu after each operation; this excerpt shows the important interaction sequence:

```text
Loaded 12 sample record(s) from data/sample_data.txt.

==== WATER QUALITY MONITORING SYSTEM ====
1. Add sample
2. List all samples
3. Search sample by ID
4. Search samples by location
5. Modify sample
6. Delete sample
7. Location statistics
8. Sort records
9. Generate summary report
0. Save and exit
Select an option: abc
Invalid menu choice. Enter a number from 0 to 9.

Select an option: 4
Enter location: Central Plant
ID: WQ-001 | Location: Central Plant | Date: 2026-12-01
  pH 7.20 | Turbidity 0.50 NTU | DO 7.80 mg/L | Temperature 24.00 C | Chlorine 0.35 mg/L
  Quality status: SAFE
ID: WQ-002 | Location: Central Plant | Date: 2026-12-02
  pH 7.40 | Turbidity 0.80 NTU | DO 6.90 mg/L | Temperature 26.00 C | Chlorine 0.30 mg/L
  Quality status: SAFE
Found 2 sample(s) for location 'Central Plant'.

Select an option: 9
Summary report generated: summary_report.txt

Select an option: 0
Saving and exiting...
Data saved. Goodbye.
```

### Example generated report

```text
WATER QUALITY MONITORING - SUMMARY REPORT
===========================================
Total samples : 12
SAFE          : 4
WARNING       : 3
UNSAFE        : 5

UNSAFE SAMPLE LIST
------------------
WQ-004 | North Zone | 2026-12-04
WQ-005 | East Station | 2026-12-05
WQ-006 | East Station | 2026-12-06
WQ-009 | West Zone | 2026-12-09
WQ-012 | Hospital Zone | 2026-12-12
```

## 10. Unit Testing and Error Handling

The Google Test suite contains 24 independent tests across the validation, record and report modules. It covers ID length/characters, calendar and leap-year rules, physical range boundaries, NaN rejection, numeric parsing, duplicate IDs, CRUD, store capacity, threshold edges, location averages/min/max, sorting, report contents, text-file round trips and malformed-file transactional loading. Temporary output files are removed by each test.

The C APIs return typed status values. Input errors return to the menu. File loading parses to a temporary store and only replaces the live store on complete success. Save operations write a temporary file before replacing the data file. A final save is attempted during normal shutdown.

## 11. Known Limitations

- The thresholds are educational examples and require review/configuration for real deployment.
- There is no login, access control, audit trail, concurrency or multi-user locking.
- The application stores a maximum of 500 records in memory.
- The text file is not encrypted and should not contain confidential information.
- There is no sensor interface, calibration tracking, laboratory metadata or graphical dashboard.
- Location statistics are simple arithmetic summaries; the software does not perform time-series trend modelling.

## 12. Future Enhancements

- Configure validated thresholds from a protected settings file.
- Add CSV export, date-range filters, charts and trend alerts.
- Introduce SQLite for larger histories and transactional multi-user storage.
- Add operator accounts, audit logs and role-based permissions.
- Integrate sensor telemetry and calibration metadata.
- Add an installation package and a graphical/web dashboard.

## 13. Student and Repository Information

- Student name:Jay Wadhekar
- Roll number: 33
- Class / branch:Second year ENTC`
- College:P.V.G pune
- Project guide: vaishali gongane
- GitHub repository: https://github.com/jaywadhekar964/water-quality-monitoring

Update these placeholders before submission.

## 14. Suggested Git Workflow

Run these commands from the project root. Configure your own Git identity before committing if it is not already configured.

```bash
git init
git branch -M main

git add .gitignore LICENSE Makefile docs/project_proposal.md docs/detailed_design.md docs/architecture.md
git commit -m "Create initial project structure and design"

git add include/record.h include/validation.h
git commit -m "Define water sample model and validation interfaces"

git add src/record.c src/validation.c
git commit -m "Implement validation and water sample record management"

git add include/file_handler.h include/report.h src/file_handler.c src/report.c
git commit -m "Add persistent storage and quality summary reporting"

git add include/ui.h src/ui.c src/main.c
git commit -m "Implement interactive water quality monitoring workflow"

git add data/sample_data.txt docs/sample_report.txt
git commit -m "Add sample readings and example quality report"

git add tests/
git commit -m "Add Google Test coverage for core modules"

git add README.md
git commit -m "Document project setup usage and limitations"
```

To publish after creating an empty GitHub repository:

```bash
git remote add origin https://github.com/<your-username>/water-quality-monitor.git
git push -u origin main
```
