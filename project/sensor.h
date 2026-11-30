#ifndef SENSOR_H
#define SENSOR_H

/* sensor: reads the temperature and humidity registers of iom361 and converts
   them to degrees C and %RH, rounded to 0.1, with a timestamp (reading_t).
   No printf in this module. */

#include <stdint.h>
#include <time.h>

// One reading: when it was taken, and what the sensor said
typedef struct {
    time_t t;        // timestamp, seconds since 1 Jan 1970 UTC (the store's key)
    float  temp_c;   // temperature in degrees C, rounded to 0.1
    float  rh_pct;   // relative humidity in %RH, rounded to 0.1
} reading_t;

/* Takes: the register base from iom361_initialize, the timestamp to stamp
          the reading with, and where to put the reading.
   Reads TEMP_REG and HUMID_REG, keeps bits 19..0 of each, converts them
   with the AHT20 formulas, rounds to 0.1, and fills in *r.
   Returns: 0, or the iom361 return code of the first read that failed
            (-1 if r is NULL). On failure *r is not changed. */
int sensor_read(uint32_t *base, time_t now, reading_t *r);

#endif