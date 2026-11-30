/* Unit tests for the status word (status.c). */

#include <stdint.h>
#include "check.h"
#include "../status.h"

// Pack then unpack gives back every field, for all 5 states and all
// 8 combinations of the three flags: 40 words in all.
static void test_round_trip(void)
{
    bool all_fields_ok = true;
    bool all_unused_zero = true;

    for (int st = 0; st < NUM_STATES; st++) {
        for (int flags = 0; flags < 8; flags++) {
            status_t in;
            in.state     = (fsm_state_t)st;
            in.magnetron = (flags & 1) != 0;
            in.lamp      = (flags & 2) != 0;
            in.time_left = (flags & 4) != 0;

            uint32_t word = status_pack(in);
            status_t out = status_unpack(word);

            if (out.state != in.state || out.magnetron != in.magnetron ||
                out.lamp != in.lamp || out.time_left != in.time_left) {
                all_fields_ok = false;
            }
            if ((word & ~STATUS_USED_MASK) != 0) {
                all_unused_zero = false;
            }
        }
    }
    check(all_fields_ok, "status: pack then unpack gives back every field (40 words)");
    check(all_unused_zero, "status: unused bits 31..6 are 0 in every packed word");
}

// One word worked out by hand, so the bit positions are checked too:
// COOKING = 2 in bits 2..0, plus bits 3, 4, 5 = 0x02 | 0x08 | 0x10 | 0x20 = 0x3A
static void test_known_word(void)
{
    status_t s = { STATE_COOKING, true, true, true };
    check(status_pack(s) == 0x3Au, "status: COOKING + MAGNETRON + LAMP + TIME_LEFT = 0x3A");

    status_t idle = { STATE_IDLE, false, false, false };
    check(status_pack(idle) == 0x0u, "status: IDLE with nothing on = 0x0");
}

// Unpack ignores bits above bit 5: garbage up there changes nothing
static void test_unpack_ignores_unused(void)
{
    status_t s = status_unpack(0xFFFFFFC0u | 0x01u);   // SET, high bits all 1
    check(s.state == STATE_SET && !s.magnetron && !s.lamp && !s.time_left,
          "status: unpack ignores bits 31..6");
}

int main(void)
{
    test_round_trip();
    test_known_word();
    test_unpack_ignores_unused();
    return 0;   // failures are counted from the FAIL lines, not the exit code
}
