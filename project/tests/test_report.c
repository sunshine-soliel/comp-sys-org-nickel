/* Unit tests for the rate-of-change report (report.c).
   report_print prints to stdout, so its lines appear between the PASS lines;
   run_tests.sh only counts lines that start with PASS or FAIL. The exact text
   is checked by scenario 6 in step 6c. Here we check the count it returns. */

#include <time.h>
#include "check.h"
#include "../report.h"

#define T0 ((time_t)1791273600)   // 2026-10-06 08:00:00 UTC

// A store with one record per tick, temperatures from temps[0 .. n-1]
static store_t *store_of(const float temps[], int n)
{
    store_t *s = store_create();
    for (int k = 0; k < n; k++) {
        record_t r = { 0 };
        r.reading.t = T0 + k;
        r.reading.temp_c = temps[k];
        r.reading.rh_pct = 50.0f;
        store_insert(s, &r);
    }
    return s;
}

static void test_single(void)
{
    float t[] = { 95.0f };
    store_t *s = store_of(t, 1);
    check(report_print(s, REPORT_THRESHOLD_C) == 0, "report: a single reading is never an anomaly");
    store_destroy(s);
}

static void test_exactly_threshold(void)
{
    float t[] = { 60.0f, 63.0f, 29.4f, 32.4f };   // +3.0, and +3.0 that is 3.0000019 in float
    store_t *s = store_of(t, 4);
    check(report_print(s, REPORT_THRESHOLD_C) == 0,
          "report: a change of exactly 3.0 is not an anomaly (60.0 -> 63.0, and 29.4 -> 32.4)");
    store_destroy(s);
}

static void test_no_anomalies(void)
{
    float t[] = { 20.0f, 21.0f, 22.5f, 25.0f, 24.0f, 26.9f };   // biggest rise 2.9
    store_t *s = store_of(t, 6);
    check(report_print(s, REPORT_THRESHOLD_C) == 0, "report: no anomalies in a slow run (biggest rise 2.9)");
    store_destroy(s);
}

// ---- extras ------------------------------------------------------------------

static void test_just_above(void)
{
    float t[] = { 60.0f, 63.1f };
    store_t *s = store_of(t, 2);
    check(report_print(s, REPORT_THRESHOLD_C) == 1, "report: a change of 3.1 is an anomaly");
    store_destroy(s);
}

static void test_drops(void)
{
    float t[] = { 70.0f, 65.0f, 60.0f };          // falls of 5.0
    store_t *s = store_of(t, 3);
    check(report_print(s, REPORT_THRESHOLD_C) == 0, "report: drops are not anomalies (-5.0, -5.0)");
    store_destroy(s);
}

static void test_empty(void)
{
    store_t *s = store_create();
    check(report_print(s, REPORT_THRESHOLD_C) == 0, "report: an empty store has no anomalies");
    store_destroy(s);
    check(report_print(NULL, REPORT_THRESHOLD_C) == 0, "report: a NULL store has no anomalies");
}

static void test_several(void)
{
    // +4.0 (anomaly), +1.0, +3.0 (not), -6.0, +6.0 (anomaly), +3.1 (anomaly)
    float t[] = { 20.0f, 24.0f, 25.0f, 28.0f, 22.0f, 28.0f, 31.1f };
    store_t *s = store_of(t, 7);
    check(report_print(s, REPORT_THRESHOLD_C) == 3, "report: counts 3 anomalies in a mixed run");
    store_destroy(s);
}

int main(void)
{
    test_single();
    test_exactly_threshold();
    test_no_anomalies();
    test_just_above();
    test_drops();
    test_empty();
    test_several();
    return 0;
}