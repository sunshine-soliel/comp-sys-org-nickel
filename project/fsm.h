#ifndef FSM_H
#define FSM_H

/* fsm: the microwave oven's state machine. The states (IDLE, SET, COOKING,
   PAUSED, DONE), the events, and a transition table indexed by state and
   event that gives the next state and the action.

   fsm.c also turns one tick's inputs (the switch register and the
   temperature, as plain numbers) into events. It never touches iom361:
   main reads the registers and writes the LEDs. */

#include <stdbool.h>
#include <stdint.h>

// ---- the hardware, as bits ---------------------------------------------------
#define SW_ADD_30      (1u << 0)   // press: adds 30 ticks
#define SW_START       (1u << 1)   // press: starts or resumes
#define SW_DOOR_OPEN   (1u << 2)   // level: on while the door is open

#define LED_MAGNETRON  (1u << 0)
#define LED_LAMP       (1u << 1)

// ---- the rules, as numbers ---------------------------------------------------
#define ADD_TICKS       30      // rule 1: one ADD_30 press
#define MAX_TICKS       600     // rule 1: most cooking time that can be set
#define DONE_TICKS      3       // rule 2: DONE goes back to IDLE after 3 ticks
#define OVERHEAT_C      90.0f   // rule 3: above this (not equal), stop

// ---- states ------------------------------------------------------------------
// The five states, given by ASSIGNMENT.md. The numbers matter: they are
// what goes into the 3-bit state field of the status word (status.h).
typedef enum {
    STATE_IDLE    = 0,   // no time set (initial state)
    STATE_SET     = 1,   // time set, waiting for START
    STATE_COOKING = 2,   // magnetron on
    STATE_PAUSED  = 3,   // cooking interrupted with time remaining
    STATE_DONE    = 4,   // time up
    NUM_STATES    = 5    // not a state: the number of states, for array sizes
} fsm_state_t;

// ---- events ------------------------------------------------------------------
typedef enum {
    EV_TIME_UP = 0,   // COOKING and no time left (checked at the start of a tick)
    EV_DONE_TIMEOUT,  // DONE for 3 ticks already (checked at the start of a tick)
    EV_OVERHEAT,      // temperature above 90.0 C, every tick it stays above
    EV_DOOR_OPEN,     // DOOR_OPEN switch on, every tick it stays on
    EV_ADD_30,        // ADD_30 went from 0 to 1
    EV_START,         // START went from 0 to 1 while the door is closed
    EV_TICK,          // one second passed (last event of every tick)
    NUM_EVENTS        // not an event: the number of events
} fsm_event_t;

// ---- actions -----------------------------------------------------------------
// What a transition does to the oven's counters. The LEDs are not actions:
// they follow from the state (see oven_leds).
typedef enum {
    ACT_NONE = 0,     // nothing changes
    ACT_ADD_TIME,     // time_left += 30, at most 600
    ACT_START,        // magnetron on (it follows from COOKING)
    ACT_PAUSE,        // magnetron off, time_left kept
    ACT_COUNT_DOWN,   // time_left -= 1
    ACT_STOP,         // magnetron off, time_left = 0, start counting DONE ticks from 0
    ACT_COUNT_DONE,   // done_ticks += 1
    ACT_CLEAR,        // time_left = 0, done_ticks = 0
    NUM_ACTIONS
} fsm_action_t;

// One cell of the transition table
typedef struct {
    fsm_state_t  next;
    fsm_action_t action;
} fsm_transition_t;

/* Takes: a state and an event.
   Returns: the next state, from the transition table. A state or event out
            of range returns the state unchanged. */
fsm_state_t fsm_next(fsm_state_t s, fsm_event_t e);

/* Same lookup, but returns the action. Out of range: ACT_NONE. */
fsm_action_t fsm_action(fsm_state_t s, fsm_event_t e);

/* Names for the trace and the report: "IDLE", "SET", ... ("?" if out of range) */
const char *fsm_state_name(fsm_state_t s);
const char *fsm_event_name(fsm_event_t e);

/* The RGB LED color of a state: one distinct color per state (SPEC.md). */
void fsm_state_color(fsm_state_t s, uint8_t *red, uint8_t *green, uint8_t *blue);

// ---- the oven: the state plus what the actions count -------------------------
typedef struct {
    fsm_state_t state;
    int         time_left;       // ticks of cooking left, 0 to 600
    int         done_ticks;      // ticks spent in DONE so far
    uint32_t    prev_switches;   // last tick's switch register, to see presses
    bool        door_open;       // this tick's DOOR_OPEN, for the lamp
} oven_t;

/* Sets *o to IDLE with no time, no presses seen, door closed. */
void oven_init(oven_t *o);

/* Takes: the oven, this tick's switch register, this tick's temperature,
          and room for the events (at least NUM_EVENTS).
   Fills out[] with this tick's events, in the order they are handled.
   Does not change the oven.
   Returns: how many events. */
int oven_events(const oven_t *o, uint32_t switches, float temp_c, fsm_event_t out[]);

/* One tick: finds the events (oven_events), and runs each one through the
   transition table in order, doing its action. Remembers the switches for
   the next tick. NULL o does nothing. */
void oven_step(oven_t *o, uint32_t switches, float temp_c);

/* The value for LEDS_REG: MAGNETRON while COOKING, LAMP while COOKING or
   while the door is open. */
uint32_t oven_leds(const oven_t *o);

#endif
