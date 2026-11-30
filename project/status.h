#ifndef STATUS_H
#define STATUS_H

/* status: the 32-bit status word stored in every record. Packed and unpacked
   with get_field and set_field from HW1 (bits.c).

   Bit layout:
     31 ........ 6   5           4      3           2 .. 0
     unused (0)      TIME_LEFT   LAMP   MAGNETRON   STATE
*/

#include <stdbool.h>
#include <stdint.h>
#include "fsm.h"

#define STATUS_STATE_POS       0
#define STATUS_STATE_WIDTH     3    // 3 bits hold 0..7, enough for 5 states
#define STATUS_MAGNETRON_POS   3
#define STATUS_MAGNETRON_WIDTH 1
#define STATUS_LAMP_POS        4
#define STATUS_LAMP_WIDTH      1
#define STATUS_TIME_LEFT_POS   5
#define STATUS_TIME_LEFT_WIDTH 1
#define STATUS_USED_MASK       0x0000003Fu   // bits 5..0; every other bit is 0

// The status word with one member per field
typedef struct {
    fsm_state_t state;
    bool        magnetron;   // LED 0 on
    bool        lamp;        // LED 1 on
    bool        time_left;   // time remaining is not zero
} status_t;

/* Takes: the fields.
   Returns: the packed word. Bits above bit 5 are always 0. */
uint32_t status_pack(status_t s);

/* Takes: a packed word.
   Returns: its fields. Bits above bit 5 are ignored. */
status_t status_unpack(uint32_t word);

#endif
