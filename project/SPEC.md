# Microwave oven: specification

## States

| State   | Meaning                                 |
|---------|-----------------------------------------|
| IDLE    | no time set (initial state)             |
| SET     | time set, waiting for START             |
| COOKING | magnetron on                            |
| PAUSED  | cooking interrupted with time remaining |
| DONE    | time up                                 |

## Events

Every tick, `oven_events()` in `fsm.c` turns the switch register and the
temperature into a list of events, **in this order**, and `oven_step()` runs
each one through the transition table. Each event sees the state that the one
before it left behind.

| # | Event          | Comes from                                                        |
|---|----------------|-------------------------------------------------------------------|
| 1 | `TIME_UP`      | state is COOKING and the time left reached 0 on the last tick     |
| 2 | `DONE_TIMEOUT` | state is DONE and it has counted 3 ticks                          |
| 3 | `OVERHEAT`     | temperature above 90.0 C (90.0 itself is not), every tick it stays above |
| 4 | `DOOR_OPEN`    | DOOR_OPEN switch on (level), every tick it stays on               |
| 5 | `ADD_30`       | ADD_30 switch goes from 0 to 1 (press)                            |
| 6 | `START`        | START switch goes from 0 to 1 (press) **and the door is closed**  |
| 7 | `TICK`         | one second passes (every tick, last)                              |

The draft had `DOOR_CLOSED`. It is gone: no transition needs it, because
START is what resumes, and START only exists with the door closed.

## Actions

| Action       | What it does                                                        |
|--------------|---------------------------------------------------------------------|
| `NONE`       | nothing                                                             |
| `ADD_TIME`   | time left += 30, at most 600                                        |
| `START`      | magnetron on (MAGNETRON follows from COOKING)                       |
| `PAUSE`      | magnetron off, time left kept                                       |
| `COUNT_DOWN` | time left -= 1                                                      |
| `STOP`       | magnetron off, time left = 0, DONE starts counting its 3 ticks at 0 |
| `COUNT_DONE` | DONE ticks += 1                                                     |
| `CLEAR`      | time left = 0, DONE ticks = 0                                       |

## Transition table

The table in `fsm.c` is this table, cell for cell. A cell not listed here
keeps the state with action `NONE`.

| State   | Event          | Next state | Action       |
|---------|----------------|------------|--------------|
| IDLE    | `OVERHEAT`     | DONE       | `STOP`       |
| IDLE    | `ADD_30`       | SET        | `ADD_TIME`   |
| SET     | `OVERHEAT`     | DONE       | `STOP`       |
| SET     | `ADD_30`       | SET        | `ADD_TIME`   |
| SET     | `START`        | COOKING    | `START`      |
| COOKING | `TIME_UP`      | DONE       | `STOP`       |
| COOKING | `OVERHEAT`     | DONE       | `STOP`       |
| COOKING | `DOOR_OPEN`    | PAUSED     | `PAUSE`      |
| COOKING | `ADD_30`       | COOKING    | `ADD_TIME`   |
| COOKING | `TICK`         | COOKING    | `COUNT_DOWN` |
| PAUSED  | `OVERHEAT`     | DONE       | `STOP`       |
| PAUSED  | `ADD_30`       | PAUSED     | `ADD_TIME`   |
| PAUSED  | `START`        | COOKING    | `START`      |
| DONE    | `DONE_TIMEOUT` | IDLE       | `CLEAR`      |
| DONE    | `OVERHEAT`     | DONE       | `STOP`       |
| DONE    | `TICK`         | DONE       | `COUNT_DONE` |

## Drawing

```
                    ADD_30                      ADD_30: +30 (max 600)
       +--------+ ------------> +--------+ ---+
       |  IDLE  |               |  SET   |    |
       +--------+               +--------+ <--+
           ^                        |
           |                        | START (door closed)
           | DONE_TIMEOUT           v
           | (after 3 ticks)   +---------+ ---+ TICK: time left - 1
       +--------+   TIME_UP    |         |    | ADD_30: +30 (max 600)
       |  DONE  | <----------- | COOKING | <--+
       +--------+              |         |
         |    ^                +---------+
         |    |                  |     ^
         +----+       DOOR_OPEN  |     | START (door closed)
     TICK: count                 v     |
     OVERHEAT: count from 0    +---------+ ---+
                               | PAUSED  |    | ADD_30: +30 (max 600)
                               +---------+ <--+

   OVERHEAT (above 90.0 C) goes to DONE from every state.
   DONE stays while it is hot, and goes to IDLE 3 ticks after the last hot tick.
```

## Where events are made, and why

The code that turns the switch register and the reading into events is in
`fsm.c` (`oven_events`), not in `main.c`. It takes the switch register and
the temperature as plain numbers, so it never touches iom361, and
`tests/test_fsm.c` can test every decision below without a scenario file.
`main.c` stays a short loop: read, `oven_step`, write, store.

## Decisions where the rules are silent

Each one is tested in `tests/test_fsm.c`, under the same words.

1. **Order inside a tick** is the event table above: what the last tick left
   behind, then safety (heat, door), then the buttons, then the second passing.
2. **START cooks from the same tick.** The tick START is pressed is the first
   tick of cooking, and DONE comes on the tick after the last one. ADD_30 twice
   gives exactly 60 ticks in COOKING.
3. **START in IDLE** (no time) does nothing.
4. **ADD_30 and START in the same tick** cook 30 ticks: ADD_30 is handled first.
5. **ADD_30 while COOKING or PAUSED adds 30 ticks**, up to 600, as on a real
   microwave: rule 1 names only IDLE and SET, and ASSIGNMENT.md lists "ADD_30
   while PAUSED" as ours to decide. While COOKING, the ADD_30 tick also counts
   down as usual (+30, then -1). **ADD_30 in DONE is ignored**: the time is up,
   and DONE goes back to IDLE, where ADD_30 starts a new time.
6. **START with the door open** is ignored, in every state. It is not saved for
   later: closing the door while START is still held does not resume. START
   has to be pressed again.
7. **The door opens on the last tick of cooking** (1 tick left): DOOR_OPEN
   comes before TICK, so the oven is PAUSED with 1 tick left. If the time ran
   out on the tick before, TIME_UP comes first and the oven is DONE; the door
   then changes nothing.
8. **A paused tick does not count down**, including the tick the door opens.
9. **Door open in IDLE, SET or DONE** changes no state, but lights the LAMP.
10. **LAMP** is on while COOKING or while the door is open. **MAGNETRON** is on
    only while COOKING.
11. **Rule 3 applies in every state**: above 90.0 C the oven goes to DONE and
    the time left is cleared, also from IDLE and SET, so it cannot be started hot.
12. **DONE holds while it is hot**: every tick above 90.0 C restarts DONE's
    count, so the oven goes back to IDLE 3 ticks after the last hot tick.
13. **Exactly 90.0 C is not overheated** (the rule says "above").
14. **The time cap**: ADD_30 at 600 stays at 600 (no error).

## The program: trace, median, run length

`main.c` replays a scenario one tick at a time, ticks 0 to the **last tick in
the file** (to run longer, a scenario adds a final line). Each tick: set the
sensor and switches from the scenario, clock = start + tick, read the sensor
and the switch register, `oven_step`, write `LEDS_REG` and `RGB_LED_REG`, pack
the status word, store the record, add the temperature to the sorted array.

Trace mode prints one line per tick: the sheet's fields, plus `left`, the
cooking ticks remaining:

```
2026-10-06 08:00:46 state=COOKING temp=60.0 rh=50.0 leds=0x3 status=0x0000003A left=29
```

After the last tick, trace mode prints the median from the sorted array and
the position where binary search found it (its first copy), out of how many:

```
median temp=60.0, found at position 0 of 61 readings
```

`--report` mode prints only the report (no trace, no median).

The scenario file is read by `scenario.c`, copied unchanged from HW6.

## Scenario tests

Every `scenarios/NAME.txt` has its expected output next to it: `NAME.trace`
(trace mode) or `NAME.report` (`--report`). `make test` runs each one and
compares the output exactly. The expected files were made by running the
program once, and then checked line by line against this file.

| Scenario | What it shows |
|---|---|
| `1_normal` | ADD_30 twice, START, exactly 60 ticks COOKING, 3 ticks DONE, IDLE |
| `2_growth` | 10 readings: the array grows 4 -> 8 -> 16; median 25.0, found at position 4 (first of two 25.0s) |
| `3_thresholds` | 89.9 and exactly 90.0 keep cooking, 90.1 -> DONE; humidity 0, 99.9, 50 changes nothing |
| `4_rule3` | overheat while cooking -> DONE, held while hot, IDLE 3 ticks after the last hot tick, then cooks again |
| `5_unexpected` | every switch changes at least once in every state; each ignored input is ignored |
| `6_report` | `--report`, 35 readings: first reading, exactly +3.0, the 29.4 -> 32.4 float case, drops, two in a row, 2.0 + 2.0: 5 anomalies |
| `6_report_none` | `--report`, 30 readings, no anomalies: says so |
| `7_midnight` | starts 23:59:40, cooks across midnight: 2026-10-06 23:59:59 -> 2026-10-07 00:00:00 |
| `8_door_last_tick` | door opens with 1 tick left: PAUSED with 1 left, resume, DONE (decision 7) |
| `9_add_cooking` | ADD_30 while COOKING adds 30 (that tick still counts down), stops at 600 (decision 5) |
| `10_add_paused` | ADD_30 while PAUSED adds 30, door open or closed; paused ticks don't count down (decisions 5, 8) |

**Thresholds.** The rules have one threshold: 90.0 C (rule 3). Exactly 90.0
is **not** above it (the oven keeps cooking); 90.1 is. The rules have **no
humidity threshold**, so humidity never changes the oven's state; scenario 3
shows it at 0, 99.9 and 50 %RH while cooking.

## Status word

| Bits  | Field                       |
|-------|-----------------------------|
| 2..0  | state: IDLE 0, SET 1, COOKING 2, PAUSED 3, DONE 4 |
| 3     | MAGNETRON                   |
| 4     | LAMP                        |
| 5     | time remaining is not zero  |
| 31..6 | unused, always 0            |

Example: COOKING with MAGNETRON, LAMP and time left = `0x0000003A`.

## RGB color of each state

| State   | Color  | R, G, B       |
|---------|--------|---------------|
| IDLE    | white  | 255, 255, 255 |
| SET     | blue   | 0, 0, 255     |
| COOKING | red    | 255, 0, 0     |
| PAUSED  | yellow | 255, 255, 0   |
| DONE    | green  | 0, 255, 0     |

## record_t, and the shape of the tree

```c
typedef struct {
    reading_t   reading;   // timestamp (the key), temperature, humidity
    fsm_state_t state;     // the state at that moment
    uint32_t    status;    // the packed status word
} record_t;
```

The store is a binary search tree ordered by `reading.t`, compared in one
function, `record_compare` (-1 earlier, 0 same, 1 later). It keeps its own
copy of every record. A second record with the same timestamp is refused.

**What timestamp order does to the tree.** Every new timestamp is later than
all the others, so every insert goes right of the last node, and a plain BST
becomes a chain: height n, and find and insert cost O(n) instead of O(log n).
HW8 showed it: 1023 sorted keys gave height 1023 (shuffled: 22).

**What I did about it: rebuild when too tall.** Insert counts the depth of the
new node on its way down. If that depth is more than twice the best possible
height for the count (the best height is the number of bits in n: 7 for 100
records), `store.c` rebuilds the whole tree balanced: an in-order walk puts the
node pointers in an array (sorted, because the walk is in order), the middle
node becomes the root, and each half is built the same way. The nodes are
reused, so nothing is copied or freed.

- 100 records in timestamp order: height 8 (best 7, plain BST 100).
- 1000 records in timestamp order: height 18 (best 10, plain BST 1000).
- The height never passes 2 × the best, so find stays O(log n).
- A rebuild costs O(n), but after one the tree is perfect, and it takes about
  log n more inserts in order before the next. This is simpler than an AVL
  tree (no rotations) and uses only what HW8 already had: an in-order walk
  and the idea of building from the middle of a sorted array.

## How the sorted array stays sorted, and why

`aux.c` keeps the array sorted on **every add**. `aux_add` runs the same binary
search as `aux_search` to find the first position whose value is >= the new
one, moves every value from there one place right with `memmove`, and writes
the new value into the gap. The array starts with room for 4 values and
doubles (`realloc`) when it is full.

Why on every add, and not fill-then-sort-once:

- The sheet asks for "add a value (keeping the array sorted)": with sort-once,
  add would not keep it sorted, and a search before the sort would be wrong.
- The array is sorted at every moment, so `main` (and the tests) can search
  it at any time, not only after a final sort.
- The cost is O(n) moves per add, O(n^2) for a whole run. A run is at most a
  few hundred readings, so that is a few tens of thousands of float moves:
  nothing, next to printing the trace.

Repeated temperatures are all kept. Binary search reports the **first** copy,
so the answer for the same array is always the same. The **median** is the
value at position `(count - 1) / 2`: the middle one, or with an even count the
lower of the two middle ones, so that it is always a temperature that was
really read, and binary search finds it.

## The report

`./microwave scenario.txt --report` replays the scenario and prints only this
report (Q4, rate-of-change anomalies), made by `report_print(store, 3.0)` in
`report.c`, which reads the store through `store.h` only (`store_walk`).

**Definition.** The readings are taken in timestamp order. A reading is an
**anomaly** if its temperature is **more than** the threshold (3.0 C) above
the temperature of the reading just before it. Exactly:

    anomaly  <=>  tenths(temp) - tenths(previous temp) > tenths(threshold)

where `tenths(x)` is x in whole tenths of a degree (`lround(x * 10)`: 32.4 -> 324).

- The **first reading** has no previous one and is never an anomaly.
- A change of **exactly** the threshold is **not** an anomaly ("more than").
- **Drops** are never anomalies: only rises count.
- The change is computed in whole tenths, not in float. The readings are
  rounded to 0.1, so this is exact; in float, 32.4 - 29.4 is 3.0000019, which
  would wrongly count as more than 3.0.
- The threshold is a parameter (`REPORT_THRESHOLD_C` is 3.0), also taken to 0.1.
- The **tick** of a reading is its timestamp minus the first reading's.

**Output**, to stdout:

```
Report: temperature rose more than 3.0 C since the previous reading
tick 12  2026-10-06 08:00:12  temp=64.5 rh=50.0  change=+3.5
1 anomaly in 31 readings
```

With no anomalies, the middle lines are missing and the last line is
`No anomalies in 31 readings`. "reading"/"anomaly" are singular for 1.

## The year 2038

A signed 32-bit `time_t` holds at most 2^31 - 1 = 2147483647 seconds, which is
**2038-01-19 03:14:07 UTC**. One second later it wraps to -2^31, which is
**1901-12-13 20:45:52 UTC** (checked with a small test program). If my
device's `time_t` were 32 bits and a run crossed that second:

- **The trace** would jump from 2038-01-19 03:14:07 back to 1901-12-13 20:45:52.
- **The store** would put every later record *before* all the earlier ones,
  because `record_compare` sees a smaller timestamp. The tree would still be a
  valid BST, but its in-order walk would no longer be the order of the run.
- **The report** would walk the readings in that wrong order, so "the previous
  reading" would be the wrong one, the first reading would be a 1901 one, and
  every tick (timestamp minus the first one) would be wrong by about 4.3 billion.
- **The clock**, `start + tick`, would overflow a signed 32-bit number, which
  is undefined behavior in C (in practice it wraps as above). A scenario could
  not even give a start time after 2038, since it would not fit in `time_t`.
- **The state machine would keep working.** `fsm.c` counts ticks with
  `time_left` and `done_ticks` instead of subtracting timestamps, so cooking,
  pausing, overheat and DONE's 3 ticks would still behave correctly. The
  sorted array only holds temperatures, so the median would be right too.

The fix is a 64-bit `time_t`, which is what this project uses: `time_t` is 8
bytes with gcc on 64-bit Linux and macOS, enough for about 292 billion years.

## The states we were given

The five states cover rules 1 and 2 well, but I think they are missing one:
DONE does two different jobs. It means "the time is up" (rule 2) and also "the
cavity is too hot" (rule 3), and nothing in the trace, the status word or the
RGB color tells the two apart: both show `state=DONE`, status `0x00000004`,
green. Rule 3 also needs behavior that DONE alone does not have: the oven has
to stay stopped as long as it is hot. I made that work by restarting DONE's
3-tick count on every hot tick (`OVERHEAT` -> `STOP` in the DONE row), which
works but hides an important safety behavior inside a counter. A sixth state,
`OVERHEAT`, would make it visible: every state goes to OVERHEAT above 90.0 C,
OVERHEAT stays while it is hot, and leaves to DONE (or IDLE) when it cools.
That is one more row and one more column in the table, the 3-bit state field
already has room for it (values 5 to 7 are unused), and it could get its own
color, for example orange. I kept the five states because the sheet gives
them, but with OVERHEAT the trace would say why the oven stopped.

## Sorted dynamic array compared with an alternative

The alternative is an **AVL tree** of temperatures: a binary search tree that
rotates after an insert so that the two sides of every node differ in height
by at most 1, keeping the height about log2(n).

| Operation | Sorted dynamic array (mine) | AVL tree |
|---|---|---|
| add a value | O(n): O(log n) binary search for the spot, then shift up to n values (growing is amortized O(1)) | O(log n): walk down, then at most a few rotations on the way back |
| search | O(log n) binary search | O(log n) walk down |
| median | O(1): the value at position (n - 1) / 2 | O(n): an in-order walk to the middle (O(log n) only if every node also stores its subtree's size) |
| count | O(1) | O(1) with a counter |
| memory per value | 4 bytes (one float), plus up to 2x unused room after doubling | a node: the float, two pointers and a height, about 24 bytes |

The AVL tree wins on adding: O(log n) instead of O(n). My array wins on the
median, on memory, and on simplicity: no rotations, the values sit next to
each other in memory, and the median is one index. For this device the array
is the better choice: a run is a few hundred readings, each added once, and
the median is asked once at the end, so the O(n) shift costs a few thousand
moves in total and the AVL tree's faster add would not be noticed. An AVL tree
would be worth it for a long-running device that adds many readings and asks
for order statistics all the time. It is also the textbook fix for the
store's tree shape (step 5), where I chose rebuilding instead, for the same
reason: it is simpler, and fast enough here.