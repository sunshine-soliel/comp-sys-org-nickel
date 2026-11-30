/* Unit tests for the clock in main.c: clock_at (start + tick) and
   format_time (gmtime + strftime, UTC).

   This file includes main.c itself, and the Makefile builds it with
   -DTESTING, which leaves main.c's main() out, so this file's main() is the
   only one. That is how a test reaches main.c's own copy of the helper. */

#include <string.h>
#include "check.h"
#include "../main.c"

// Formats clock_at(start, tick) and compares it with what we expect
static bool prints(time_t start, int tick, const char *expected)
{
    char buf[32];
    format_time(clock_at(start, tick), buf, sizeof buf);
    return strcmp(buf, expected) == 0;
}

int main(void)
{
    const time_t start      = 1791273600;   // 2026-10-06 08:00:00 UTC
    const time_t before_mid = 1791331199;   // 2026-10-06 23:59:59 UTC
    const time_t feb28_2027 = 1803816000;   // 2027-02-28 12:00:00 UTC
    const time_t feb28_2028 = 1835352000;   // 2028-02-28 12:00:00 UTC (leap year)

    check(prints(start, 0, "2026-10-06 08:00:00"), "clock: the start time prints as given");
    check(prints(start, 59, "2026-10-06 08:00:59"), "clock: 59 seconds later");
    check(prints(start, 60, "2026-10-06 08:01:00"), "clock: 60 seconds later is the next minute");
    check(prints(before_mid, 0, "2026-10-06 23:59:59"), "clock: 23:59:59 prints as given");
    check(prints(before_mid, 1, "2026-10-07 00:00:00"), "clock: one second after 23:59:59 is 00:00:00 the next day");
    check(prints(feb28_2027, 86400, "2027-03-01 12:00:00"), "clock: 28 February 2027 + 1 day is 1 March");
    check(prints(feb28_2028, 86400, "2028-02-29 12:00:00"), "clock: 28 February 2028 + 1 day is 29 February (leap year)");
    check(clock_at(start, 46) - start == 46, "clock: a duration is a difference of timestamps, in seconds");
    return 0;
}