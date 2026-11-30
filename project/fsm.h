#ifndef FSM_H
#define FSM_H

/* fsm: the microwave oven's state machine. The states (IDLE, SET, COOKING,
   PAUSED, DONE), the events, and a transition table indexed by state and
   event that gives the next state and the action. */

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

// Step 2 adds here: the event enum, the transition table, and fsm_next().

#endif
