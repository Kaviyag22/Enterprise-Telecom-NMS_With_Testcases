# CUnit Test Suite — Enterprise Telecom NMS

Unit tests for every module of the NMS project using the CUnit framework.

## Results
```
Suites: 9   Tests: 79   Assertions: 254   Failed: 0
```

## Folder layout
```
NMS_Project/
  nms.h, login.c, device.c, ...     <- production code (unchanged)
  tests/
    test_support.h / .c   <- shared globals, scripted input, stdout capture
    test_login.c          <- Module 0 : authentication, RBAC, lockout
    test_device.c         <- Module 1 : CRUD, persistence, corruption recovery
    test_monitoring.c     <- Module 2 : poll counters, value ranges, cycles
    test_fault.c          <- Module 3 : every threshold + boundary values
    test_alarm.c          <- Module 4 : raise, lifecycle ACTIVE->ACK, limits
    test_performance.c    <- Module 5 : avg/peak/uptime mathematics
    test_dashboard.c      <- Module 6 : console counters + data.js export
    test_logger.c         <- Module 7 : timestamped append, ordering
    test_report.c         <- Module 8 : report content and summary counts
    test_main.c           <- CUnit registry + runner
    Makefile
```

## How to build & run
```bash
sudo apt-get install libcunit1-dev    # one-time setup
cd tests
make test
```
`make clean` removes the binary and generated .dat/.txt/.js files.

## Key design decisions (mention these in your review / PPT)

1. **main.c is excluded from the test build.** It contains `main()`,
   the global data, and the interactive `readInt`/`readString`.
   `test_support.c` re-defines the globals and provides *scripted*
   versions of the input helpers, so the SAME production functions
   (`addDevice`, `loginUser`, ...) run unmodified against pre-queued
   answers via `feed_input("...")`.

2. **stdout capture.** Functions like `showDashboard()` and
   `performanceAnalysis()` only print. `capture_begin()`/`capture_end()`
   redirect stdout (dup/dup2) to a temp file so tests can assert on
   the actual printed output (e.g. `uptime 75.0`).

3. **Deterministic randomness.** `pollDevices()` uses `rand()`, so
   tests call `srand(fixed_seed)` and assert on invariants that must
   hold for ANY value: ranges (CPU 0-100, signal -50..-120),
   counter updates, peak tracking, valid status.

4. **Each test resets state.** `reset_state()` zeroes all global
   arrays and `remove_data_files()` deletes .dat files, so tests are
   independent and can run in any order.

5. **Boundary testing.** Fault tests check values exactly AT the
   thresholds (90, 85, 75.0, -110 -> healthy) and one step beyond
   (-> FAULTY), the classic off-by-one trap.

6. **CI-friendly exit code.** The runner returns non-zero when any
   assertion fails, so `make test` can gate a pipeline.
