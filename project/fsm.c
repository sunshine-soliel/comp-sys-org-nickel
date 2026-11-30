#include <stddef.h>
#include "fsm.h"

// ---- the transition table ----------------------------------------------------
// T(SET, ADD_TIME) is short for { STATE_SET, ACT_ADD_TIME }: ## glues the two
// words together, so each cell fits in one column and the table reads like
// the table in SPEC.md. Every one of the 5 x 7 cells is written out: none is
// left to a default.
#define T(next, act) { STATE_##next, ACT_##act }

static const fsm_transition_t table[NUM_STATES][NUM_EVENTS] = {
/*                  TIME_UP         DONE_TIMEOUT     OVERHEAT       DOOR_OPEN         ADD_30              START              TICK               */
[STATE_IDLE]    = { T(IDLE, NONE),  T(IDLE, NONE),   T(DONE, STOP), T(IDLE, NONE),    T(SET, ADD_TIME),   T(IDLE, NONE),     T(IDLE, NONE)       },
[STATE_SET]     = { T(SET, NONE),   T(SET, NONE),    T(DONE, STOP), T(SET, NONE),     T(SET, ADD_TIME),   T(COOKING, START), T(SET, NONE)        },
[STATE_COOKING] = { T(DONE, STOP),  T(COOKING, NONE),T(DONE, STOP), T(PAUSED, PAUSE), T(COOKING, ADD_TIME),T(COOKING, NONE),  T(COOKING, COUNT_DOWN) },
[STATE_PAUSED]  = { T(PAUSED, NONE),T(PAUSED, NONE), T(DONE, STOP), T(PAUSED, NONE),  T(PAUSED, ADD_TIME),T(COOKING, START), T(PAUSED, NONE)     },
[STATE_DONE]    = { T(DONE, NONE),  T(IDLE, CLEAR),  T(DONE, STOP), T(DONE, NONE),    T(DONE, NONE),      T(DONE, NONE),     T(DONE, COUNT_DONE) },
};

#undef T

// true if s and e can be used as indexes into the table
static bool in_range(fsm_state_t s, fsm_event_t e)
{
    return (int)s >= 0 && s < NUM_STATES && (int)e >= 0 && e < NUM_EVENTS;
}

fsm_state_t fsm_next(fsm_state_t s, fsm_event_t e)
{
    if (!in_range(s, e)) {
        return s;
    }
    return table[s][e].next;
}

fsm_action_t fsm_action(fsm_state_t s, fsm_event_t e)
{
    if (!in_range(s, e)) {
        return ACT_NONE;
    }
    return table[s][e].action;
}

// ---- names and colors --------------------------------------------------------

const char *fsm_state_name(fsm_state_t s)
{
    static const char *names[NUM_STATES] = { "IDLE", "SET", "COOKING", "PAUSED", "DONE" };
    if ((int)s < 0 || s >= NUM_STATES) {
        return "?";
    }
    return names[s];
}

const char *fsm_event_name(fsm_event_t e)
{
    static const char *names[NUM_EVENTS] = {
        "TIME_UP", "DONE_TIMEOUT", "OVERHEAT", "DOOR_OPEN", "ADD_30", "START", "TICK"
    };
    if ((int)e < 0 || e >= NUM_EVENTS) {
        return "?";
    }
    return names[e];
}

void fsm_state_color(fsm_state_t s, uint8_t *red, uint8_t *green, uint8_t *blue)
{
    //                                   IDLE   SET  COOKING PAUSED DONE
    static const uint8_t r[NUM_STATES] = { 255,    0,  255,   255,     0 };
    static const uint8_t g[NUM_STATES] = { 255,    0,    0,   255,   255 };
    static const uint8_t b[NUM_STATES] = { 255,  255,    0,     0,     0 };
    // white, blue, red, yellow, green; anything else: off

    uint8_t rr = 0, gg = 0, bb = 0;
    if ((int)s >= 0 && s < NUM_STATES) {
        rr = r[s];
        gg = g[s];
        bb = b[s];
    }
    if (red != NULL)   *red = rr;
    if (green != NULL) *green = gg;
    if (blue != NULL)  *blue = bb;
}

// ---- the oven ----------------------------------------------------------------

void oven_init(oven_t *o)
{
    if (o == NULL) {
        return;
    }
    o->state = STATE_IDLE;
    o->time_left = 0;
    o->done_ticks = 0;
    o->prev_switches = 0;   // as after iom361_initialize: every switch off
    o->door_open = false;
}

int oven_events(const oven_t *o, uint32_t switches, float temp_c, fsm_event_t out[])
{
    int n = 0;
    if (o == NULL || out == NULL) {
        return 0;
    }

    // A press is a bit that is 1 now and was 0 on the last tick
    uint32_t pressed = switches & ~o->prev_switches;
    bool door_open = (switches & SW_DOOR_OPEN) != 0;

    // 1. What last tick left behind: time used up, or DONE long enough
    if (o->state == STATE_COOKING && o->time_left == 0) {
        out[n++] = EV_TIME_UP;
    }
    if (o->state == STATE_DONE && o->done_ticks >= DONE_TICKS) {
        out[n++] = EV_DONE_TIMEOUT;
    }
    // 2. Safety first: heat, then the door
    if (temp_c > OVERHEAT_C) {          // exactly 90.0 is not above 90.0
        out[n++] = EV_OVERHEAT;
    }
    if (door_open) {
        out[n++] = EV_DOOR_OPEN;
    }
    // 3. The buttons: ADD_30 before START, so pressing both cooks 30 ticks
    if (pressed & SW_ADD_30) {
        out[n++] = EV_ADD_30;
    }
    if ((pressed & SW_START) && !door_open) {   // START with the door open is ignored
        out[n++] = EV_START;
    }
    // 4. The second passes
    out[n++] = EV_TICK;

    return n;
}

// Does what an action says to the counters
static void do_action(oven_t *o, fsm_action_t a)
{
    switch (a) {
    case ACT_ADD_TIME:
        o->time_left += ADD_TICKS;
        if (o->time_left > MAX_TICKS) {
            o->time_left = MAX_TICKS;
        }
        break;
    case ACT_COUNT_DOWN:
        if (o->time_left > 0) {
            o->time_left--;
        }
        break;
    case ACT_STOP:
        o->time_left = 0;
        o->done_ticks = 0;      // DONE counts its 3 ticks from here
        break;
    case ACT_COUNT_DONE:
        o->done_ticks++;
        break;
    case ACT_CLEAR:
        o->time_left = 0;
        o->done_ticks = 0;
        break;
    case ACT_NONE:
    case ACT_START:             // the magnetron follows from the state
    case ACT_PAUSE:             // time_left is kept as it is
    default:
        break;
    }
}

void oven_step(oven_t *o, uint32_t switches, float temp_c)
{
    if (o == NULL) {
        return;
    }

    fsm_event_t events[NUM_EVENTS];
    int n = oven_events(o, switches, temp_c, events);

    // Each event sees the state the one before it left behind
    for (int i = 0; i < n; i++) {
        do_action(o, fsm_action(o->state, events[i]));
        o->state = fsm_next(o->state, events[i]);
    }

    o->prev_switches = switches;
    o->door_open = (switches & SW_DOOR_OPEN) != 0;
}

uint32_t oven_leds(const oven_t *o)
{
    if (o == NULL) {
        return 0;
    }
    uint32_t leds = 0;
    if (o->state == STATE_COOKING) {
        leds |= LED_MAGNETRON | LED_LAMP;
    }
    if (o->door_open) {
        leds |= LED_LAMP;
    }
    return leds;
}
