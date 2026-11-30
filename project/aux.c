#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "aux.h"

struct aux {
    float  *data;       // the values, sorted, smallest first
    size_t  count;      // how many are used
    size_t  capacity;   // how many fit before it has to grow
};

aux_t *aux_create(void)
{
    aux_t *a = malloc(sizeof *a);
    if (a == NULL) {
        return NULL;
    }
    a->data = malloc(AUX_START_CAPACITY * sizeof *a->data);
    if (a->data == NULL) {
        free(a);                // don't leak the struct
        return NULL;
    }
    a->count = 0;
    a->capacity = AUX_START_CAPACITY;
    return a;
}

void aux_destroy(aux_t *a)
{
    if (a == NULL) {
        return;
    }
    free(a->data);
    free(a);
}

bool aux_search(const aux_t *a, float v, size_t *index)
{
    if (a == NULL) {
        if (index != NULL) {
            *index = 0;
        }
        return false;
    }

    // The answer is somewhere in [lo, hi]. Each pass halves that range.
    // Everything left of lo is < v; everything from hi on is >= v.
    size_t lo = 0;
    size_t hi = a->count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;   // not (lo + hi) / 2: that could overflow
        if (a->data[mid] < v) {
            lo = mid + 1;                  // mid is too small: the answer is right of it
        } else {
            hi = mid;                      // mid is >= v: the answer is mid or left of it
        }
    }
    // lo == hi: the first position whose value is >= v

    if (index != NULL) {
        *index = lo;
    }
    return lo < a->count && a->data[lo] == v;
}

// Doubles the room. Returns 0, or -1 if realloc fails (then nothing changed).
static int grow(aux_t *a)
{
    size_t new_capacity = a->capacity * 2;
    // realloc into a new pointer: if it fails, a->data is still good
    float *bigger = realloc(a->data, new_capacity * sizeof *bigger);
    if (bigger == NULL) {
        return -1;
    }
    a->data = bigger;
    a->capacity = new_capacity;
    return 0;
}

int aux_add(aux_t *a, float v)
{
    if (a == NULL || isnan(v)) {     // NaN is neither < nor >= anything: it would break the order
        return -1;
    }
    if (a->count == a->capacity && grow(a) != 0) {
        return -1;
    }

    // Where does v go? The same binary search as aux_search.
    size_t i;
    aux_search(a, v, &i);

    // Move data[i .. count-1] one place right, to make room at i.
    // memmove, not memcpy: the two ranges overlap.
    memmove(&a->data[i + 1], &a->data[i], (a->count - i) * sizeof *a->data);
    a->data[i] = v;
    a->count++;
    return 0;
}

int aux_get(const aux_t *a, size_t i, float *v)
{
    if (a == NULL || v == NULL || i >= a->count) {
        return -1;
    }
    *v = a->data[i];
    return 0;
}

int aux_median(const aux_t *a, float *median)
{
    if (a == NULL || median == NULL || a->count == 0) {
        return -1;
    }
    // Sorted, so the middle position holds the median.
    // 5 values: (5 - 1) / 2 = 2, the 3rd. 4 values: (4 - 1) / 2 = 1, the 2nd (lower middle).
    *median = a->data[(a->count - 1) / 2];
    return 0;
}

size_t aux_count(const aux_t *a)
{
    return a == NULL ? 0 : a->count;
}

size_t aux_capacity(const aux_t *a)
{
    return a == NULL ? 0 : a->capacity;
}
