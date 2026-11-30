/* Unit tests for the store (store.c): record_compare, and the tree. */

#include <time.h>
#include "check.h"
#include "../store.h"

#define T0 ((time_t)1791273600)   // 2026-10-06 08:00:00 UTC

// A record with timestamp T0 + tick and a temperature to recognize it by
static record_t make(int tick, float temp)
{
    record_t r = { 0 };
    r.reading.t = T0 + tick;
    r.reading.temp_c = temp;
    r.reading.rh_pct = 50.0f;
    r.state = STATE_IDLE;
    r.status = 0;
    return r;
}

// Inserts ticks 0 .. n-1 in timestamp order
static store_t *in_order(int n)
{
    store_t *s = store_create();
    for (int k = 0; k < n; k++) {
        record_t r = make(k, 20.0f + k);
        store_insert(s, &r);
    }
    return s;
}

// ---- record_compare ----------------------------------------------------------

static void test_compare(void)
{
    record_t a = make(5, 20.0f);
    record_t b = make(6, 20.0f);
    record_t c = make(5, 99.0f);          // same timestamp as a, other temperature

    check(record_compare(&a, &b) < 0, "compare: earlier timestamp is negative");
    check(record_compare(&b, &a) > 0, "compare: later timestamp is positive");
    check(record_compare(&a, &c) == 0, "compare: equal timestamp is 0 (only the timestamp counts)");
}

// ---- required tree tests -----------------------------------------------------

static void test_insert_empty(void)
{
    store_t *s = store_create();
    check(s != NULL && store_count(s) == 0 && store_height(s) == 0, "store: create gives an empty tree");

    record_t r = make(0, 21.5f);
    check(store_insert(s, &r) == 0, "store: insert into an empty tree returns 0");
    check(store_count(s) == 1 && store_height(s) == 1, "store: count 1, height 1 after 1 insert");
    store_destroy(s);
}

static void test_find(void)
{
    store_t *s = in_order(10);            // ticks 0..9, temp 20 + tick
    record_t out = make(99, -1.0f);

    check(store_find(s, T0 + 7, &out) == 0 && out.reading.t == T0 + 7 && out.reading.temp_c == 27.0f,
          "store: find a record that is there (tick 7)");

    out = make(99, -1.0f);
    check(store_find(s, T0 + 10, &out) == -1, "store: find a record that is not there (tick 10)");
    check(out.reading.temp_c == -1.0f, "store: ... and out is unchanged");
    check(store_find(s, T0 - 1, NULL) == -1, "store: find before the first record: not there");
    check(store_find(s, T0 + 3, NULL) == 0, "store: find with out NULL still says found");
    store_destroy(s);
}

// For the walk: collects the timestamps it is shown, through ctx
typedef struct {
    time_t seen[16];
    int    n;
} walk_log_t;

static void log_visit(const record_t *r, void *ctx)
{
    walk_log_t *log = ctx;                // ctx is the caller's walk_log_t
    if (log->n < 16) {
        log->seen[log->n] = r->reading.t;
    }
    log->n++;
}

static void test_walk(void)
{
    store_t *s = store_create();
    int ticks[8] = { 5, 2, 7, 0, 3, 6, 1, 4 };   // out of order on purpose
    for (int k = 0; k < 8; k++) {
        record_t r = make(ticks[k], 20.0f);
        store_insert(s, &r);
    }

    walk_log_t log = { { 0 }, 0 };
    store_walk(s, log_visit, &log);

    bool in_key_order = (log.n == 8);
    for (int k = 0; k < 8 && in_key_order; k++) {
        if (log.seen[k] != T0 + k) {
            in_key_order = false;
        }
    }
    check(in_key_order, "store: in-order walk visits records in key order (inserted 5 2 7 0 3 6 1 4)");
    check(log.n == 8, "store: walk passes ctx: the callback filled the caller's log 8 times");
    store_destroy(s);
}

static void test_count_height(void)
{
    store_t *s = in_order(1);
    check(store_count(s) == 1 && store_height(s) == 1, "store: 1 insert in order: count 1, height 1");
    store_destroy(s);

    s = in_order(2);
    check(store_count(s) == 2 && store_height(s) == 2, "store: 2 inserts in order: count 2, height 2");
    store_destroy(s);

    s = in_order(100);
    size_t h = store_height(s);
    check(store_count(s) == 100, "store: 100 inserts in order: count 100");
    check(h >= 7 && h <= 14,
          "store: 100 inserts in order: height between 7 (best) and 14 (rebuild limit), not 100");

    bool all_found = true;
    for (int k = 0; k < 100; k++) {
        if (store_find(s, T0 + k, NULL) != 0) {
            all_found = false;
        }
    }
    check(all_found, "store: all 100 still found after the rebuilds");
    store_destroy(s);
}

static void test_destroy_empty(void)
{
    store_t *s = store_create();
    store_destroy(s);                     // the sanitizer would catch a bad free
    check(true, "store: destroy an empty tree");
    store_destroy(NULL);
    check(true, "store: destroy NULL does nothing");
}

// ---- extras ------------------------------------------------------------------

static void test_duplicate(void)
{
    store_t *s = store_create();
    record_t first = make(3, 30.0f);
    record_t again = make(3, 99.0f);      // same timestamp
    store_insert(s, &first);

    check(store_insert(s, &again) == -1, "store: duplicate timestamp returns -1");
    record_t out;
    check(store_count(s) == 1 && store_find(s, T0 + 3, &out) == 0 && out.reading.temp_c == 30.0f,
          "store: ... count still 1, the first record kept");
    store_destroy(s);
}

static void test_copy(void)
{
    store_t *s = store_create();
    record_t r = make(1, 40.0f);
    store_insert(s, &r);
    r.reading.temp_c = 99.0f;             // change the caller's record afterwards

    record_t out;
    store_find(s, T0 + 1, &out);
    check(out.reading.temp_c == 40.0f, "store: keeps its own copy (changing the caller's record changes nothing)");
    store_destroy(s);
}

static void test_null(void)
{
    record_t r = make(0, 20.0f);
    check(store_insert(NULL, &r) == -1, "store: insert into NULL returns -1");
    store_t *s = store_create();
    check(store_insert(s, NULL) == -1 && store_count(s) == 0, "store: insert NULL record returns -1");
    check(store_find(NULL, T0, NULL) == -1, "store: find in NULL returns -1");
    check(store_count(NULL) == 0 && store_height(NULL) == 0, "store: NULL has count 0 and height 0");
    store_walk(NULL, log_visit, NULL);
    store_walk(s, NULL, NULL);
    check(true, "store: walk with NULL store or NULL callback does nothing");
    store_destroy(s);
}

int main(void)
{
    test_compare();
    test_insert_empty();
    test_find();
    test_walk();
    test_count_height();
    test_destroy_empty();
    test_duplicate();
    test_copy();
    test_null();
    return 0;
}