/* Unit tests for the sensor conversion (sensor.c). Only tests (and main's
   scenario replay) call _iom361_set_sensor1: it plays the world. */

#include <time.h>
#include "check.h"
#include "../sensor.h"
#include "../fsm.h"          // only for OVERHEAT_C, the 90.0 C threshold
#include "../iom361_r4.h"

#define START_TIME ((time_t)1791273600)   // 2026-10-06 08:00:00 UTC

static uint32_t *base;   // set by iom361_initialize in main

// Sets the sensor, reads it back through sensor_read, returns the reading
static reading_t set_and_read(float temp, float rh, int *rc)
{
    reading_t r = { 0, -999.0f, -999.0f };
    _iom361_set_sensor1(temp, rh);
    *rc = sensor_read(base, START_TIME, &r);
    return r;
}

// ---- required: 0 C, 100 C, and the threshold --------------------------------

static void test_temperatures(void)
{
    int rc;
    reading_t r;

    r = set_and_read(0.0f, 50.0f, &rc);
    check(rc == 0 && r.temp_c == 0.0f, "sensor: 0 C reads 0.0");

    r = set_and_read(100.0f, 50.0f, &rc);
    check(rc == 0 && r.temp_c == 100.0f, "sensor: 100 C reads 100.0");

    r = set_and_read(90.0f, 50.0f, &rc);
    check(rc == 0 && r.temp_c == 90.0f, "sensor: 90.0 C reads exactly 90.0 (the register is off by up to 0.0001; rounding fixes it)");
    check(!(r.temp_c > OVERHEAT_C), "sensor: 90.0 C is not above the 90.0 threshold");

    r = set_and_read(90.1f, 50.0f, &rc);
    check(rc == 0 && r.temp_c == 90.1f, "sensor: 90.1 C reads 90.1");
    check(r.temp_c > OVERHEAT_C, "sensor: 90.1 C is above the 90.0 threshold");

    r = set_and_read(-10.0f, 50.0f, &rc);
    check(rc == 0 && r.temp_c == -10.0f, "sensor: -10 C reads -10.0 (rounding below zero)");
}

// ---- humidity ----------------------------------------------------------------

static void test_humidity(void)
{
    int rc;
    reading_t r;

    r = set_and_read(20.0f, 0.0f, &rc);
    check(rc == 0 && r.rh_pct == 0.0f, "sensor: 0 %RH reads 0.0");

    r = set_and_read(20.0f, 50.0f, &rc);
    check(rc == 0 && r.rh_pct == 50.0f, "sensor: 50 %RH reads 50.0");

    r = set_and_read(20.0f, 75.0f, &rc);
    check(rc == 0 && r.rh_pct == 75.0f, "sensor: 75 %RH reads 75.0");
}

// ---- the timestamp -----------------------------------------------------------

static void test_timestamp(void)
{
    reading_t r = { 0, 0.0f, 0.0f };
    time_t later = START_TIME + 59;
    int rc = sensor_read(base, later, &r);
    check(rc == 0 && r.t == later, "sensor: the reading gets exactly the time passed in");
}

// ---- failures ----------------------------------------------------------------

// Runs before iom361_initialize, so the model is not set up yet
static void test_not_initialized(void)
{
    uint32_t fake = 0;
    reading_t r = { 7, 1.5f, 2.5f };
    int rc = sensor_read(&fake, START_TIME, &r);
    check(rc == 5, "sensor: before iom361_initialize, returns 5");
    check(r.t == 7 && r.temp_c == 1.5f && r.rh_pct == 2.5f, "sensor: ... and the reading is unchanged");
}

static void test_failures(void)
{
    uint32_t not_the_base = 0;
    reading_t r = { 7, 1.5f, 2.5f };
    int rc = sensor_read(&not_the_base, START_TIME, &r);
    check(rc == 1, "sensor: wrong base address returns 1");
    check(r.t == 7 && r.temp_c == 1.5f && r.rh_pct == 2.5f, "sensor: ... and the reading is unchanged");

    check(sensor_read(base, START_TIME, NULL) == -1, "sensor: NULL reading returns -1");
}

int main(void)
{
    test_not_initialized();

    int rc;
    base = iom361_initialize(3, 2, &rc);
    check(base != NULL && rc == 0, "sensor: iom361_initialize(3, 2) works");
    if (base == NULL) {
        return 0;
    }
    iom361_set_display(false);

    reading_t r;
    check(sensor_read(base, START_TIME, &r) == 0 && r.temp_c == 23.5f && r.rh_pct == 75.0f,
          "sensor: after initialize, reads 23.5 C and 75.0 %RH");

    test_temperatures();
    test_humidity();
    test_timestamp();
    test_failures();
    return 0;
}