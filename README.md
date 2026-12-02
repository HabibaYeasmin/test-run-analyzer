# Test Run Analyzer

Test Run Analyzer is a C++ console application that summarizes QA test
results. It counts passed, failed, and not-run records, lists failed test
IDs, and flags records with missing IDs or unrecognized statuses for review.

## How to run

Keep `main.cpp` and `seemo.txt` in the same folder. Open a terminal in that
folder and run the following commands with a C++17-capable `g++` compiler:

```sh
g++ -std=c++17 main.cpp -o reporter
./reporter
```

The application reads `seemo.txt` by default.

## Input format

The application finds the `test_id` and `status` columns by name.
It accepts comma-separated or tab-separated text. Status values are
case-insensitive.

Example input:

```csv
test_id,status
1,pass
16,fail
,pass
```

Example output:

```text
Source: seemo.txt
Passed: 1
Failed: 1
Not run: 0
Needs review: 1
Failed test IDs:
- 16
```

The last row is flagged for review because its test ID is missing.

## Verification

Tested the application with a 46-row input file. The report counted
30 passed records and 14 failed records, and flagged 2 records for review
because their test IDs were missing. It also listed the 14 failed test IDs.
