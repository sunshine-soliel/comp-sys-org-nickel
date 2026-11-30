#ifndef CHECK_H
#define CHECK_H

/* check: the one helper every unit test uses. Each check prints one line,
   PASS or FAIL, and tests/run_tests.sh counts those lines, so that
   make test can end with one total for all the tests together. */

#include <stdbool.h>
#include <stdio.h>

// static inline: each test file gets its own copy, and gcc does not warn
// if a test file happens not to use it
static inline void check(bool ok, const char *name)
{
    printf("%s: %s\n", ok ? "PASS" : "FAIL", name);
}

#endif