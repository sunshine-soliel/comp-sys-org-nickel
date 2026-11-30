#include <math.h>
#include <stddef.h>
#include "sensor.h"
#include "bits.h"
#include "iom361_r4.h"

// The sensor values are 20 bits: bits 19..0 of the register
#define SENSOR_POS    0
#define SENSOR_WIDTH  20
#define TWO_TO_20     1048576.0      // 2^20, a double so the division is a double division

// Rounds x to the nearest 0.1: 90.99998 -> 909.9998 -> 910 -> 91.0
static double round_tenth(double x)
{
    return round(x * 10.0) / 10.0;
}

int sensor_read(uint32_t *base, time_t now, reading_t *r)
{
    if (r == NULL) {
        return -1;
    }

    int rc = 0;

    // Read both registers into local variables first.
    // If either read fails, return before touching *r, so it stays unchanged.
    uint32_t raw_temp = iom361_readReg(base, TEMP_REG, &rc);
    if (rc != 0) {
        return rc;
    }
    uint32_t raw_rh = iom361_readReg(base, HUMID_REG, &rc);
    if (rc != 0) {
        return rc;
    }

    // Keep the 20-bit field at bit 0 (HW1's get_field)
    uint32_t st  = get_field(raw_temp, SENSOR_POS, SENSOR_WIDTH);
    uint32_t srh = get_field(raw_rh, SENSOR_POS, SENSOR_WIDTH);

    // The AHT20 formulas from iom361_r4.h, in double
    double temp = (st / TWO_TO_20) * 200.0 - 50.0;
    double rh   = (srh / TWO_TO_20) * 100.0;

    // Both reads worked: now fill in *r. Round in double, then store as float.
    r->t      = now;
    r->temp_c = (float)round_tenth(temp);
    r->rh_pct = (float)round_tenth(rh);
    return 0;
}
