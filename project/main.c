/* main: the microwave oven program.

     ./microwave scenario.txt            one trace line per tick, then the median
     ./microwave scenario.txt --report   only the report

   Each tick: set the "world" from the scenario, advance the clock, read the
   sensor and the switches, run the state machine, write the LEDs and the RGB
   LED, store a record, and add the temperature to the sorted array. */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "iom361_r4.h"
#include "sensor.h"
#include "fsm.h"
#include "store.h"
#include "aux.h"
#include "report.h"
#include "status.h"
#include "scenario.h"

#define NUM_SWITCHES 3   // ADD_30, START, DOOR_OPEN
#define NUM_LEDS     2   // MAGNETRON, LAMP

// ---- the clock ---------------------------------------------------------------
// Not static, so that tests/test_clock.c (which includes this file) and the
// compiler agree they are used even when main() is left out.

/* The time at a tick: the scenario's start plus one second per tick. */
time_t clock_at(time_t start, int tick)
{
    return start + (time_t)tick;
}

/* Formats t as "2026-10-06 08:00:46", in UTC, into buf.
   (report.c has its own copy of this helper.) */
void format_time(time_t t, char *buf, size_t size)
{
    struct tm *tm = gmtime(&t);
    if (tm == NULL || strftime(buf, size, "%Y-%m-%d %H:%M:%S", tm) == 0) {
        snprintf(buf, size, "?");
    }
}

// ---- one run -----------------------------------------------------------------

/* Replays the scenario. report_mode false: prints a trace line per tick and
   the median at the end. true: prints only the report.
   Returns: 0, or 1 after printing an error to stderr. */
int run(const scenario_t *scen, bool report_mode)
{
    int rc;
    int result = 0;
    store_t *store = NULL;
    aux_t *temps = NULL;

    uint32_t *base = iom361_initialize(NUM_SWITCHES, NUM_LEDS, &rc);
    if (base == NULL) {
        fprintf(stderr, "iom361_initialize failed: %d\n", rc);
        return 1;
    }
    iom361_set_display(false);   // keep the LED display out of the trace

    store = store_create();
    temps = aux_create();
    if (store == NULL || temps == NULL) {
        fprintf(stderr, "out of memory\n");
        result = 1;
        goto done;
    }

    oven_t oven;
    oven_init(&oven);
    int last = scenario_last_tick(scen);

    for (int tick = 0; tick <= last; tick++) {
        // 1. The "world": only main and the tests do this, never sensor.c or fsm.c
        const scenario_line_t *L = scenario_at(scen, tick);
        if (L != NULL) {
            _iom361_set_sensor1(L->temp_c, L->rh_pct);
            _iom361_set_switches(L->switches);
        }

        // 2. The clock
        time_t now = clock_at(scen->start, tick);

        // 3. Read the sensor and the switches, through the registers
        reading_t r;
        rc = sensor_read(base, now, &r);
        if (rc != 0) {
            fprintf(stderr, "sensor_read failed at tick %d: %d\n", tick, rc);
            result = 1;
            goto done;
        }
        uint32_t sw = iom361_readReg(base, SWITCHES_REG, &rc);
        if (rc != 0) {
            fprintf(stderr, "switch read failed at tick %d: %d\n", tick, rc);
            result = 1;
            goto done;
        }

        // 4. The state machine
        oven_step(&oven, sw, r.temp_c);

        // 5. The outputs: LEDs, and the RGB LED's color for the state
        uint32_t leds = oven_leds(&oven);
        uint8_t red, green, blue;
        fsm_state_color(oven.state, &red, &green, &blue);
        iom361_writeReg(base, LEDS_REG, leds, &rc);
        if (rc == 0) {
            iom361_writeReg(base, RGB_LED_REG, build_rgb_reg(1, red, green, blue), &rc);
        }
        if (rc != 0) {
            fprintf(stderr, "LED write failed at tick %d: %d\n", tick, rc);
            result = 1;
            goto done;
        }

        // 6. The status word
        status_t st = { oven.state, (leds & LED_MAGNETRON) != 0,
                        (leds & LED_LAMP) != 0, oven.time_left != 0 };
        uint32_t status = status_pack(st);

        // 7. Store the record, and add the temperature to the sorted array
        record_t rec = { r, oven.state, status };
        if (store_insert(store, &rec) != 0 || aux_add(temps, r.temp_c) != 0) {
            fprintf(stderr, "could not store tick %d\n", tick);
            result = 1;
            goto done;
        }

        // 8. The trace line
        if (!report_mode) {
            char when[32];
            format_time(r.t, when, sizeof when);
            printf("%s state=%s temp=%.1f rh=%.1f leds=0x%X status=0x%08X left=%d\n",
                   when, fsm_state_name(oven.state), r.temp_c, r.rh_pct,
                   (unsigned)leds, (unsigned)status, oven.time_left);
        }
    }

    // After the last tick
    if (report_mode) {
        report_print(store, REPORT_THRESHOLD_C);
    } else {
        float median;
        size_t pos;
        if (aux_median(temps, &median) == 0 && aux_search(temps, median, &pos)) {
            printf("median temp=%.1f, found at position %zu of %zu readings\n",
                   median, pos, aux_count(temps));
        } else {
            printf("median: no readings\n");
        }
    }

done:
    store_destroy(store);   // both are fine with NULL
    aux_destroy(temps);
    return result;
}

// ---- main --------------------------------------------------------------------
// Left out when tests/test_clock.c includes this file (it is built with -DTESTING
// and has its own main).
#ifndef TESTING
int main(int argc, char *argv[])
{
    bool report_mode = false;
    if (argc == 3 && strcmp(argv[2], "--report") == 0) {
        report_mode = true;
    } else if (argc != 2) {
        fprintf(stderr, "usage: %s scenario.txt [--report]\n", argv[0]);
        return 1;
    }

    // static: a scenario_t is about 16 KB, too big to be comfortable on the stack
    static scenario_t scen;
    int bad = scenario_load(argv[1], &scen);
    if (bad != 0) {
        fprintf(stderr, "%s: error on line %d\n", argv[1], bad);
        return 1;
    }

    return run(&scen, report_mode);
}
#endif