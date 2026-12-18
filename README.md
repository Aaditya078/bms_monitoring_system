# Battery Management System (BMS) Monitoring Logic

## Project overview

**Domain:** Automotive / electric-vehicle battery management system.

This mini project is a simulation of basic Battery Management System (BMS) monitoring logic. The user enters pack voltage, pack current, battery temperature and individual cell voltages. Negative current represents charging; positive current represents discharging in this simulation, so calculated pack power is negative during charging. The program validates the readings, calculates electrical values, determines a NORMAL / WARNING / CRITICAL status, stores records in a CSV file and generates a monitoring summary.

This is an educational software simulation. It does not connect to battery hardware and must not be used as a real battery protection system. The thresholds in `include/bms.h` are illustrative values; real limits depend on cell chemistry, configuration, manufacturer specifications and system validation.

## Main features

- Add and validate a battery monitoring record.
- Check cell count, sensor ranges and consistency between pack voltage and the sum of cell voltages.
- Calculate minimum cell voltage, maximum cell voltage, cell imbalance and pack power.
- Determine NORMAL, WARNING or CRITICAL status.
- Search for a record by its ID and display all stored records.
- Calculate summary counts, average pack voltage, average temperature and maximum absolute current.
- Save and load records using CSV file handling.
- Run repeatable unit tests using Google Test.

## Monitoring decision rules

The following example limits are defined in `include/bms.h` and are intentionally configurable in one place:

| Parameter | Warning condition | Critical condition |

| Minimum cell voltage | Below 3.2 V | Below 2.8 V |
| Maximum cell voltage | Above 4.15 V | Above 4.25 V |
| Battery temperature | 45 C or higher | 60 C or higher |
| Absolute pack current | 40 A or higher | 50 A or higher |
| Cell voltage imbalance | Above 0.10 V | Above 0.20 V |

A critical condition takes priority over a warning condition. The pack voltage entered by the user is checked against the sum of the individual cell voltages, allowing the greater of 0.5 V or 5% tolerance. These are demonstration values only, not universal lithium-ion limits.

## Functional requirements summary

- The application shall accept battery pack and cell measurements.
- The application shall reject invalid measurements and duplicate record IDs.
- The application shall classify each valid reading using the monitoring thresholds.
- The application shall support record search and display.
- The application shall persist records in `data/bms_readings.csv`.
- The application shall display a summary of stored readings.

## Software modules

| Module | Files | Responsibility |

| BMS logic | `src/bms.c`, `include/bms.h` | Data types, input validation, monitoring calculations, status classification, record insertion and search |
| Input handling | `src/input.c`, `include/input.h` | Safe line input and numeric parsing |
| File storage | `src/storage.c`, `include/storage.h` | CSV loading and saving, file and data-format error handling |
| Reporting | `src/report.c`, `include/report.h` | Summary calculations and formatted output |
| Application | `src/main.c` | Startup, menu, calling modules, save and exit workflow |
| Unit tests | `tests/test_bms.cpp` | 18 Google Test cases covering validation, monitoring, records, storage and reporting |

## Folder structure

```text
bms_monitoring_system/
├── src/
│   ├── main.c
│   ├── bms.c
│   ├── input.c
│   ├── storage.c
│   └── report.c
├── include/
│   ├── bms.h
│   ├── input.h
│   ├── storage.h
│   └── report.h
├── tests/
│   └── test_bms.cpp
├── data/
│   └── .gitkeep
├── build/                 # generated; ignored by Git
├── Makefile
├── README.md
└── .gitignore
```

## C concepts used

Functions, structures, enumerations, arrays, pointers, constants, header files, modular compilation, numeric validation, file handling and status/error codes.

## Coding standards

The source uses meaningful names, four-space indentation, one statement per line, header guards, checked file operations, explicit return codes, named threshold constants and compiler warning flags (`-Wall -Wextra -Wpedantic`).

## Prerequisites

- GCC and G++
- GNU Make
- Google Test development package

On Debian/Ubuntu, install the compiler and test dependency with:

```bash
sudo apt update
sudo apt install build-essential make libgtest-dev
```

## Build instructions

From the project root:

```bash
make all
```

This builds the application (`bms_monitor`) and Google Test executable (`test_bms`).

## Run instructions

```bash
make run
```

The application creates `data/bms_readings.csv` when the first save occurs. It loads existing readings at startup when the file is present.

## Test instructions

```bash
make test
```

The test suite covers positive, negative and boundary behaviour across the validation, analysis, record-management, file-storage and reporting functions.

## Sample interaction

For a four-cell pack, a normal sample reading can use:

```text
Reading ID: 1
Pack voltage: 14.8
Pack current: 5.0
Temperature: 25.0
Number of cells: 4
Cell voltages: 3.7, 3.7, 3.7, 3.7
```

Expected monitoring values include a pack power of 74 W and a NORMAL status. The entered pack voltage should approximately match the sum of cell voltages.

## Error handling

The program checks null arguments, invalid ranges, cell-count limits, pack/cell voltage mismatch, duplicate IDs, full record capacity, malformed stored records and file open/read/write errors. Invalid readings are not inserted.

## Known limitations

- Sensor values are entered manually; no physical sensors, microcontroller, CAN bus or ADC interface is connected.
- Monitoring thresholds are demonstration constants, not certified protection limits. The code checks each cell against the example thresholds in `include/bms.h`.
- State of charge, state of health, balancing control, thermal modelling and contactor control are not implemented.
- CSV storage is intended for a small educational project, not safety-critical logging.

## Future enhancements

Hardware sensor integration, chemistry-specific configurable limits, state-of-charge estimation, cell balancing logic, fault history, graphical monitoring and communication with an embedded controller.

## Student information

- Student name: Aaditya (enter full name as required by the department)
- Roll number: To be filled in
- Division / batch: To be filled in
- GitHub repository: To be added after publication
