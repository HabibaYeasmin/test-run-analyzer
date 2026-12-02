# Test Run Analyzer

A C++ console application that reads QA test results and generates a summary.
It counts passed, failed, and not-run records, lists failed test IDs,
and flags records with missing IDs or unrecognized statuses for review.

## Run the app

Keep `main.cpp` and `seemo.txt` in the same folder. Open a terminal in that
folder and run these commands with a C++17-capable `g++` compiler:

```sh
g++ -std=c++17 main.cpp -o reporter
./reporter
```

The app reads `seemo.txt` by default. In OnlineGDB, keep both files in the
same project and click **Run**.

## Input format

The app looks for the `test_id` and `status` columns by name.
Test IDs can be numbers or text. Comma-separated and tab-separated text
are supported.

This example shows the input format:

```csv
test_id,status
1,pass
2,fail
3,NOT_RUN
```

For this example, the report shows one passed record, one failed record,
one not-run record, and zero records needing review. It lists `2` as the
failed test ID.

## Verification

Verified the application using a 46-row input file. It reported 30 passed
records, 14 failed records, and 2 records flagged for review because their
test IDs were missing.
