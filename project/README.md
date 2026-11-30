# Project 12: Microwave oven (ECE 361, Fall 2026)

Sierra Nickel. Device type B (process sequencer), key K1 (BST by timestamp),
second structure S5 (sorted dynamic array + binary search), report Q4
(rate-of-change anomalies). Full spec: `ASSIGNMENT.md`. Decisions: `SPEC.md`.

## Build and run

```
make          # builds ./microwave
./microwave scenarios/NAME.txt            # trace, one line per tick, then the median
./microwave scenarios/NAME.txt --report   # only the report
make test     # builds and runs every test, ends with "N passed, M failed"
make clean    # removes everything that was built
```

## Files

| File | What it does | Status |
|---|---|---|
| `sensor.h` / `sensor.c` | `reading_t`; reads TEMP_REG and HUMID_REG, converts, rounds to 0.1 | done (steps 1, 3) |
| `fsm.h` / `fsm.c` | states, events, transition table, `fsm_next()`; turns switches and temperature into events (`oven_step`); LEDs and RGB colors | done (step 2) |
| `store.h` / `store.c` | `record_t`; opaque BST of records by timestamp, rebuilt balanced when too tall | done (steps 1, 5) |
| `status.h` / `status.c` | pack and unpack the 32-bit status word | done (step 1) |
| `bits.h` / `bits.c` | `get_field` / `set_field`, copied unchanged from HW1 | done (step 1) |
| `aux.h` / `aux.c` | sorted dynamic array of temperatures, binary search, median | done (step 4) |
| `report.h` / `report.c` | anomalies: temperature rose more than 3.0 C since the previous reading | done (step 6a) |
| `main.c` | scenario replay loop, clock, trace, median, `--report` mode | done (step 6b) |
| `scenario.h` / `scenario.c` | reads scenario files, copied unchanged from HW6 | done (step 6b) |
| `iom361_r4.h` / `iom361_r4.c` | hardware model, **do not change** | given |
| `tests/check.h` | the `check()` helper every test uses | done (step 1) |
| `tests/run_tests.sh` | runs every test and prints one total line | done (step 1) |
| `tests/test_status.c` | unit tests for the status word | done (step 1) |
| `tests/test_fsm.c` | unit tests for the state machine: every rule and every decision in `SPEC.md` | done (step 2) |
| `tests/test_sensor.c` | unit tests for the sensor conversion | done (step 3) |
| `tests/test_aux.c` | unit tests for the sorted array | done (step 4) |
| `tests/test_store.c` | unit tests for `record_compare` and the tree | done (step 5) |
| `tests/test_report.c` | unit tests for the report | done (step 6a) |
| `tests/test_clock.c` | unit tests for the clock; includes `main.c`, built with `-DTESTING` | done (step 6b) |
| `SPEC.md` | every answer the sheet asks for | done |
| `AI_USAGE.md` | which AI tools were used, for what, and what they got wrong | drafted |
| `scenarios/` | 11 scenario files (the 7 required + 6_report_none + 3 extras), each with `.trace` or `.report` | done (step 6c) |

## Progress (target: done by 11:59 pm Sun Nov 29)

| Step | What | Status |
|---|---|---|
| 1 | Interfaces: `reading_t`, `record_t`, `store.h`, status word | done, 5 tests pass |
| 2 | `fsm.c` and its transition table | done, 50 tests pass (55 in all) |
| 3 | `sensor.c` (ported from HW6) | done, 18 tests pass (73 in all) |
| 4 | `aux.c` sorted dynamic array | done, 29 tests pass (102 in all) |
| 5 | the tree inside `store.c` | done, 28 tests pass (130 in all) |
| 6a | `report.c` | done, 8 tests pass (138 in all) |
| 6b | `main.c`: replay, clock, trace, `--report` | done, 8 tests pass (146 in all) |
| 6c | the scenario files and their expected output | done, 11 scenarios pass (157 in all) |
| last | finish `SPEC.md`, write `AI_USAGE.md`, check a fresh clone | drafted, in review (TODOs in `AI_USAGE.md` are yours) |

## How the tests work

Each unit test prints one `PASS:` or `FAIL:` line per check.
`tests/run_tests.sh` runs them all (and, from step 6 on, every scenario),
counts the lines, and prints `N passed, M failed`. Tests are built with
`-fsanitize=address,undefined`; a program the sanitizer stops counts as a
FAIL. `make test` fails if anything failed.

Each step adds its own unit test, and one name to `UNIT_TESTS` in the `Makefile`.

## Decisions

- **Status word** (`status.h`): bits 2..0 state, bit 3 MAGNETRON, bit 4 LAMP,
  bit 5 time remaining is not zero, bits 31..6 always 0.
- **State numbers**: IDLE 0, SET 1, COOKING 2, PAUSED 3, DONE 4 (fit in 3 bits).
- **Status word module**: its own `status.[ch]`, so it can be tested alone.
- **No temporary array store**: `store.c` gets the tree directly in step 5.
- **The tree starts from HW8's `bst.c`**: same node struct, insert loop,
  destroy and height helpers.
- **Shape fix: rebuild when too tall.** If an insert lands deeper than twice the
  best possible height, the tree is rebuilt balanced from an in-order walk.
  100 records in order: height 8. Details in `SPEC.md`.
- **`store_insert` rejects a duplicate timestamp** (returns -1): timestamps
  are unique, so a duplicate means a bug in main.
- **`store_find` takes a `time_t`**, builds a temporary record, and compares with
  `record_compare`, so the order is decided in exactly one function.
- **`store_walk` passes a `void *ctx`** to the callback, so `report.c` can
  remember the previous reading without a global variable.
- **Sensor math in double**, rounded to 0.1, then stored as float: more precise
  before rounding than float math (HW6 used float).
- **The 20-bit sensor field is taken with `get_field(raw, 0, 20)`** (HW1), like
  the status word.
- **`sensor_read` changes nothing on failure**: it returns iom361's code (1 wrong
  base, 5 not initialized) or -1 for a NULL reading, and leaves `*r` as it was.
- **The sorted array is sorted on every add** (binary search finds the spot,
  bigger values shift right), so search works at any moment. Reasons in `SPEC.md`.
- **Median with an even count is the lower middle value**, position
  `(count - 1) / 2`, so it is always a temperature that was really read.
- **Binary search reports the first copy** of a repeated value (and, if the
  value is absent, where it would go). `aux_add` uses the same search.
- **Report format**: a header line, one line per anomaly (tick, time, temp, rh,
  change), and a summary line. Exact definition in `SPEC.md`.
- **The report compares in whole tenths of a degree**, so a change of exactly
  3.0 is never an anomaly (float would make 32.4 - 29.4 = 3.0000019).
- **The report prints to stdout.** Unit tests check the count it returns;
  scenario 6 checks the exact text.
- **The time formatting helper is copied** into `report.c` and `main.c`
  instead of a shared clock module.
- **Scenario files are read by HW6's `scenario.c`**, copied unchanged.
- **The clock tests include `main.c`**: `main()` is inside `#ifndef TESTING`,
  and `tests/test_clock.c` is built with `-DTESTING`, so it can call `main.c`'s
  own `clock_at` and `format_time`.
- **Trace line**: the sheet's fields plus `left=N`, then a median line at the end.
- **A run lasts until the last tick in the scenario file.**
- **Scenario names are numbered** like the sheet: `1_normal` to `7_midnight`,
  then extras `8_door_last_tick`, `9_add_cooking`, `10_add_paused`.
- **Expected outputs were generated by the program, then checked by hand**
  against `SPEC.md`, line by line.
- **Scenario 3 also sweeps humidity** to show there is no humidity threshold.
- **Scenario 6 has a second file, `6_report_none`**, for the "no anomalies" case.
- **Unit tests come with each step**, not all at the end.
- **State machine decisions** (event order, START with the door open, overheat
  in every state, and so on) are in `SPEC.md`, under "Decisions where the rules
  are silent". Each one has a test in `tests/test_fsm.c` with the same words.