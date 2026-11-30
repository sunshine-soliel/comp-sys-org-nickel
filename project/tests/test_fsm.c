/* Unit tests for the state machine (fsm.c): the table, and the oven over
   many ticks, for every rule in ASSIGNMENT.md and every decision in SPEC.md. */

#include "check.h"
#include "../fsm.h"

#define ROOM 20.0f   // a temperature far from the 90.0 C threshold

// Runs n ticks with the same switches and temperature
static void run(oven_t *o, uint32_t sw, float temp, int n)
{
    for (int i = 0; i < n; i++) {
        oven_step(o, sw, temp);
    }
}

// Presses and releases a switch: two ticks
static void press(oven_t *o, uint32_t sw)
{
    oven_step(o, sw, ROOM);
    oven_step(o, 0, ROOM);
}

// ---- the table alone ---------------------------------------------------------

static void test_table(void)
{
    check(fsm_next(STATE_IDLE, EV_ADD_30) == STATE_SET, "table: IDLE + ADD_30 -> SET");
    check(fsm_action(STATE_IDLE, EV_ADD_30) == ACT_ADD_TIME, "table: IDLE + ADD_30 adds time");
    check(fsm_next(STATE_SET, EV_START) == STATE_COOKING, "table: SET + START -> COOKING");
    check(fsm_next(STATE_COOKING, EV_DOOR_OPEN) == STATE_PAUSED, "table: COOKING + DOOR_OPEN -> PAUSED");
    check(fsm_next(STATE_PAUSED, EV_START) == STATE_COOKING, "table: PAUSED + START -> COOKING");
    check(fsm_next(STATE_COOKING, EV_TIME_UP) == STATE_DONE, "table: COOKING + TIME_UP -> DONE");
    check(fsm_next(STATE_DONE, EV_DONE_TIMEOUT) == STATE_IDLE, "table: DONE + DONE_TIMEOUT -> IDLE");

    bool overheat_ok = true;
    for (int s = 0; s < NUM_STATES; s++) {
        if (fsm_next((fsm_state_t)s, EV_OVERHEAT) != STATE_DONE ||
            fsm_action((fsm_state_t)s, EV_OVERHEAT) != ACT_STOP) {
            overheat_ok = false;
        }
    }
    check(overheat_ok, "table: OVERHEAT -> DONE with STOP in every state");

    bool all_valid = true;
    for (int s = 0; s < NUM_STATES; s++) {
        for (int e = 0; e < NUM_EVENTS; e++) {
            fsm_state_t n = fsm_next((fsm_state_t)s, (fsm_event_t)e);
            if ((int)n < 0 || n >= NUM_STATES) {
                all_valid = false;
            }
        }
    }
    check(all_valid, "table: every cell leads to a real state");

    check(fsm_next(STATE_SET, NUM_EVENTS) == STATE_SET, "table: event out of range keeps the state");
    check(fsm_next(NUM_STATES, EV_TICK) == NUM_STATES, "table: state out of range comes back unchanged");
    check(fsm_action(NUM_STATES, EV_TICK) == ACT_NONE, "table: out of range gives ACT_NONE");
}

// ---- the events of one tick, and their order ---------------------------------

static void test_event_order(void)
{
    oven_t o;
    oven_init(&o);
    o.state = STATE_COOKING;
    o.time_left = 0;

    fsm_event_t ev[NUM_EVENTS];
    // everything at once: hot, door open, ADD_30 and START pressed
    int n = oven_events(&o, SW_ADD_30 | SW_START | SW_DOOR_OPEN, 95.0f, ev);
    check(n == 5 && ev[0] == EV_TIME_UP && ev[1] == EV_OVERHEAT && ev[2] == EV_DOOR_OPEN &&
          ev[3] == EV_ADD_30 && ev[4] == EV_TICK,
          "events: TIME_UP, OVERHEAT, DOOR_OPEN, ADD_30, TICK (no START: door open)");

    oven_init(&o);
    n = oven_events(&o, 0, ROOM, ev);
    check(n == 1 && ev[0] == EV_TICK, "events: nothing happening gives only TICK");

    o.prev_switches = SW_ADD_30;            // ADD_30 was already on last tick
    n = oven_events(&o, SW_ADD_30, ROOM, ev);
    check(n == 1 && ev[0] == EV_TICK, "events: a switch held on is not a new press");
}

// ---- rule 1 ------------------------------------------------------------------

// ADD_30 twice, START, 60 ticks of cooking, DONE for 3 ticks, back to IDLE
static void test_normal(void)
{
    oven_t o;
    oven_init(&o);
    check(o.state == STATE_IDLE && o.time_left == 0, "normal: starts IDLE with no time");

    press(&o, SW_ADD_30);
    check(o.state == STATE_SET && o.time_left == 30, "normal: ADD_30 -> SET, 30 ticks");
    press(&o, SW_ADD_30);
    check(o.state == STATE_SET && o.time_left == 60, "normal: ADD_30 again -> 60 ticks");

    oven_step(&o, SW_START, ROOM);          // START: this tick is the first cooking tick
    int cooking = 0;
    bool leds_ok = true;
    while (o.state == STATE_COOKING && cooking < 1000) {   // 1000: stop if it never ends
        cooking++;
        if (oven_leds(&o) != (LED_MAGNETRON | LED_LAMP)) {
            leds_ok = false;
        }
        oven_step(&o, 0, ROOM);
    }
    check(cooking == 60, "normal: exactly 60 ticks of COOKING");
    check(leds_ok, "normal: every COOKING tick lights MAGNETRON and LAMP");
    check(o.state == STATE_DONE && o.time_left == 0, "normal: then DONE with no time left");
    check(oven_leds(&o) == 0, "normal: DONE, door closed: all LEDs off");

    int done = 0;
    while (o.state == STATE_DONE && done < 1000) {
        done++;
        oven_step(&o, 0, ROOM);
    }
    check(done == 3, "normal: DONE for exactly 3 ticks");
    check(o.state == STATE_IDLE, "normal: then back to IDLE");
}

static void test_cap_600(void)
{
    oven_t o;
    oven_init(&o);
    for (int i = 0; i < 25; i++) {          // 25 x 30 = 750, more than 600
        press(&o, SW_ADD_30);
    }
    check(o.time_left == MAX_TICKS, "rule 1: ADD_30 stops at 600 ticks");
    check(o.state == STATE_SET, "rule 1: still SET after 25 presses");
}

static void test_start_without_time(void)
{
    oven_t o;
    oven_init(&o);
    press(&o, SW_START);
    check(o.state == STATE_IDLE, "decision: START in IDLE (no time) does nothing");
}

static void test_add_and_start_same_tick(void)
{
    oven_t o;
    oven_init(&o);
    oven_step(&o, SW_ADD_30 | SW_START, ROOM);
    check(o.state == STATE_COOKING && o.time_left == 29,
          "decision: ADD_30 and START in the same tick: cooks 30 (first tick counted)");
}

// ---- rule 2 ------------------------------------------------------------------

static void test_door_pause_resume(void)
{
    oven_t o;
    oven_init(&o);
    press(&o, SW_ADD_30);
    press(&o, SW_START);                    // 2 ticks of cooking: 28 left
    check(o.state == STATE_COOKING && o.time_left == 28, "rule 2: cooking, 28 left");

    run(&o, SW_DOOR_OPEN, ROOM, 5);
    check(o.state == STATE_PAUSED, "rule 2: DOOR_OPEN while COOKING -> PAUSED");
    check(o.time_left == 28, "rule 2: PAUSED keeps the time (the door tick did not count down)");
    check(oven_leds(&o) == LED_LAMP, "decision: door open: LAMP on, MAGNETRON off");

    run(&o, SW_DOOR_OPEN | SW_ADD_30, ROOM, 1);
    check(o.state == STATE_PAUSED && o.time_left == 58, "decision: ADD_30 while PAUSED adds 30 ticks");

    run(&o, SW_DOOR_OPEN | SW_START, ROOM, 1);
    check(o.state == STATE_PAUSED, "decision: START with the door open is ignored");

    run(&o, SW_START, ROOM, 1);             // door closes, START still held from before
    check(o.state == STATE_PAUSED, "decision: closing the door with START held does not resume");

    run(&o, 0, ROOM, 1);
    run(&o, SW_START, ROOM, 1);             // a real press, door closed
    check(o.state == STATE_COOKING && o.time_left == 57, "rule 2: START with door closed resumes");
}

static void test_add_while_cooking(void)
{
    oven_t o;
    oven_init(&o);
    press(&o, SW_ADD_30);
    press(&o, SW_START);                    // cooking, 28 left
    oven_step(&o, SW_ADD_30, ROOM);         // +30, and this tick counts down: 57
    check(o.state == STATE_COOKING && o.time_left == 57, "decision: ADD_30 while COOKING adds 30 ticks");

    o.time_left = 590;
    oven_step(&o, 0, ROOM);                 // release: 589
    oven_step(&o, SW_ADD_30, ROOM);         // 589 + 30 = 619 -> 600, then -1
    check(o.state == STATE_COOKING && o.time_left == 599, "decision: ADD_30 while COOKING stops at 600");
}

static void test_door_on_last_tick(void)
{
    oven_t o;
    oven_init(&o);
    o.state = STATE_COOKING;
    o.time_left = 1;                        // one tick of cooking left
    oven_step(&o, SW_DOOR_OPEN, ROOM);
    check(o.state == STATE_PAUSED && o.time_left == 1,
          "decision: door opens on the last cooking tick: PAUSED with 1 tick left");

    oven_init(&o);
    o.state = STATE_COOKING;
    o.time_left = 0;                        // time ran out last tick
    oven_step(&o, SW_DOOR_OPEN, ROOM);
    check(o.state == STATE_DONE, "decision: time ran out the tick before the door opens: DONE");
}

static void test_door_idle_lamp(void)
{
    oven_t o;
    oven_init(&o);
    oven_step(&o, SW_DOOR_OPEN, ROOM);
    check(o.state == STATE_IDLE && oven_leds(&o) == LED_LAMP, "decision: door open in IDLE: stays IDLE, LAMP on");
    oven_step(&o, 0, ROOM);
    check(oven_leds(&o) == 0, "decision: door closed in IDLE: LAMP off");
}

// ---- rule 3 ------------------------------------------------------------------

static void test_overheat(void)
{
    oven_t o;
    oven_init(&o);
    for (int i = 0; i < 4; i++) {
        press(&o, SW_ADD_30);               // 120 ticks
    }
    press(&o, SW_START);

    run(&o, 0, 90.0f, 1);
    check(o.state == STATE_COOKING, "rule 3: exactly 90.0 C keeps cooking");

    run(&o, 0, 90.1f, 1);
    check(o.state == STATE_DONE && oven_leds(&o) == 0, "rule 3: 90.1 C -> DONE, magnetron off");
    check(o.time_left == 0, "rule 3: the time left is cleared");

    run(&o, 0, 95.0f, 10);
    check(o.state == STATE_DONE, "decision: DONE holds while it stays above 90.0 C");

    press(&o, SW_ADD_30);
    check(o.state == STATE_DONE, "decision: ADD_30 in DONE is ignored");

    oven_init(&o);
    run(&o, 0, 95.0f, 1);                   // last hot tick
    check(o.state == STATE_DONE, "decision: above 90.0 C in IDLE -> DONE too");
    run(&o, 0, ROOM, 2);
    check(o.state == STATE_DONE, "decision: still DONE 2 ticks after it cools");
    run(&o, 0, ROOM, 1);
    check(o.state == STATE_IDLE, "decision: IDLE 3 ticks after the last hot tick");
}

int main(void)
{
    test_table();
    test_event_order();
    test_normal();
    test_cap_600();
    test_start_without_time();
    test_add_and_start_same_tick();
    test_door_pause_resume();
    test_add_while_cooking();
    test_door_on_last_tick();
    test_door_idle_lamp();
    test_overheat();
    return 0;
}
