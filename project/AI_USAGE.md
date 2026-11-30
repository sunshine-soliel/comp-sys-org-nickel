# AI Usage

## Tool
Claude (claude.ai)

## How I used it
I worked through the project one step at a time. For each step, Claude asked
me the design decisions first, then drafted the code, the unit tests and the
`SPEC.md` / `README.md` updates. Claude compiled and ran `make test` on its
copy before sending the files. I reviewed the files, copied them into
`project/`, ran `make clean && make test` myself, and committed and pushed
each step. Claude then cloned the repository and checked the push.

- `sensor.h` (`reading_t`), `fsm.h` (the states), `store.h`
  (`record_t` and the store functions), `status.[ch]` (status word),
  `bits.[ch]` copied from my HW1, `tests/check.h`, `tests/run_tests.sh`,
  `tests/test_status.c`, the `Makefile` and `README.md`.
- `fsm.[ch]` (events, transition table, `oven_step`), `tests/test_fsm.c`,
  and the events, table, drawing and decisions in `SPEC.md`.
- `sensor.c` (from my HW6 `sensor.c`), `tests/test_sensor.c`.
- `aux.[ch]` (sorted dynamic array with binary search), `tests/test_aux.c`.
- the tree in `store.c` (from my HW8 `bst.c`), `tests/test_store.c`.
- `report.[ch]`, `tests/test_report.c`.
- `main.c`, `scenario.[ch]` copied from my HW6, `tests/test_clock.c`.
- the scenario files in `scenarios/` and their expected output.


Decisions I made: the status word layout; a separate
`status.c`; unit tests with each step; ADD_30 adds time while PAUSED and
COOKING (Claude's first draft ignored it); double math and `get_field` in the
sensor; sorted on every add, lower-middle median, and first copy for repeats
in `aux.c`; rebuild-when-too-tall for the tree; the report format and printing
to stdout; copying the time helper into `report.c` and `main.c`; the trace
line with `left=N`; numbered scenario names and three extra scenarios;
criticizing the states; the AVL tree as the alternative.



## Something the AI got wrong or I had to fix
- When asking about the report, Claude said that 63.1 - 60.1 comes out as
  3.0000038 in float. When it checked, that pair is exact. It then searched
  for real cases and found 32.4 - 29.4 = 3.0000019 (12 such pairs between
  20 and 90 C), and used that pair in `tests/test_report.c` and `SPEC.md`.
  It also checked that the test fails if the report compares raw floats.
- The first draft of `tests/test_fsm.c` expected 27 ticks left after the door
  opened, but the door's tick does not count down, so the right value is 28.
  It was fixed before the tests were run.
- A test name in `tests/test_sensor.c` said the register gives "90.99998-ish"
  for 90.0 C, which was wrong (that example in the sheet is for 91.0); it was
  reworded.
- The `SPEC.md` drawing from step 2 did not show ADD_30 in COOKING and PAUSED
  after I changed that decision; it was redrawn at the end.
