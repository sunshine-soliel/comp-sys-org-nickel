#ifndef REPORT_H
#define REPORT_H

/* report: finds rate-of-change anomalies, every reading where the temperature
   rose by more than a threshold (3.0 C) since the previous reading, and prints
   them. Reads the store through store.h only. */

#include <stddef.h>
#include "store.h"

#define REPORT_THRESHOLD_C 3.0f   // the threshold main passes (Q4)

/* Takes: a store and a threshold in degrees C.
   Prints to stdout, in this order:
     a header line with the threshold,
     one line per anomaly: tick, time (UTC), temperature, humidity, change,
     a summary line: how many anomalies in how many readings, or
     "No anomalies in N readings".
   An anomaly is a reading whose temperature is more than threshold above
   the temperature of the reading just before it (in timestamp order). The
   first reading has none before it, so it is never an anomaly. The change and
   the threshold are both taken to 0.1 C, like the readings, so a change of
   exactly the threshold is never an anomaly.
   The tick of a reading is its timestamp minus the first reading's.
   Returns: the number of anomalies (0 for NULL or an empty store). */
size_t report_print(const store_t *s, float threshold);

#endif