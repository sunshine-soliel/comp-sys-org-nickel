#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <time.h>
#include "report.h"

// What the walk needs to remember from one record to the next. store_walk
// hands a pointer to this to visit() as ctx, so there is no global variable.
typedef struct {
    long   threshold_tenths;   // the threshold in tenths of a degree: 3.0 -> 30
    time_t first_t;            // the first reading's timestamp: tick 0
    long   prev_tenths;        // the previous reading's temperature, in tenths
    size_t readings;           // how many records the walk has seen
    size_t anomalies;          // how many of them were anomalies
} report_ctx_t;

// Formats t as "2026-10-06 08:00:12", in UTC.
// (main.c has its own copy of this helper.)
static void format_time(time_t t, char *buf, size_t size)
{
    struct tm *tm = gmtime(&t);
    if (tm == NULL || strftime(buf, size, "%Y-%m-%d %H:%M:%S", tm) == 0) {
        snprintf(buf, size, "?");
    }
}

// Degrees to whole tenths: 32.4 -> 324. The readings are already rounded
// to 0.1, so this is exact, and subtracting tenths has no float error:
// 324 - 294 = 30, where 32.4f - 29.4f in float is 3.0000019, "more than 3.0".
static long to_tenths(double degrees)
{
    return lround(degrees * 10.0);
}

// Called by store_walk once per record, earliest first
static void visit(const record_t *r, void *ctx)
{
    report_ctx_t *c = ctx;
    long now_tenths = to_tenths(r->reading.temp_c);

    if (c->readings == 0) {
        c->first_t = r->reading.t;           // the first reading: nothing before it
    } else {
        long change = now_tenths - c->prev_tenths;
        if (change > c->threshold_tenths) {  // more than, not equal
            char when[32];
            format_time(r->reading.t, when, sizeof when);
            printf("tick %ld  %s  temp=%.1f rh=%.1f  change=%+.1f\n",
                   (long)(r->reading.t - c->first_t), when,
                   r->reading.temp_c, r->reading.rh_pct, change / 10.0);
            c->anomalies++;
        }
    }

    c->prev_tenths = now_tenths;
    c->readings++;
}

size_t report_print(const store_t *s, float threshold)
{
    report_ctx_t c = { to_tenths(threshold), 0, 0, 0, 0 };

    printf("Report: temperature rose more than %.1f C since the previous reading\n", threshold);
    store_walk(s, visit, &c);                // NULL store: walks nothing

    const char *readings_word = (c.readings == 1) ? "reading" : "readings";
    if (c.anomalies == 0) {
        printf("No anomalies in %zu %s\n", c.readings, readings_word);
    } else {
        printf("%zu %s in %zu %s\n", c.anomalies, c.anomalies == 1 ? "anomaly" : "anomalies",
               c.readings, readings_word);
    }
    return c.anomalies;
}