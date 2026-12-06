#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>
#include "../ht.h"

static int pass_count = 0;
static int fail_count = 0;

// Prints PASS or FAIL for one check and counts it.
static void check(bool ok, const char *name) {
    if (ok) {
        printf("PASS: %s\n", name);
        pass_count++;
    } else {
        printf("FAIL: %s\n", name);
        fail_count++;
    }
}

// Adds first, first+step, ..., last to t. Returns 0 if every add did.
static int add_range(ht_t *t, int first, int last, int step) {
    int ok = 0;
    for (int k = first; k <= last; k += step) {
        ok |= ht_add(t, k);
    }
    return ok;
}

// 0 buckets is not a table.
static void test_zero_buckets(void) {
    check(ht_create(0) == NULL, "0 buckets: create gives NULL");
}

static void test_empty(void) {
    ht_t *t = ht_create(10);
    check(t != NULL, "empty: create");
    check(ht_size(t) == 0, "empty: size 0");
    check(ht_longest_chain(t) == 0, "empty: longest chain 0");
    check(ht_count(t, 7) == 0, "empty: count of 7 is 0");
    ht_destroy(t);
}

static void test_one_key_three_times(void) {
    ht_t *t = ht_create(10);
    int ok = ht_add(t, 42) | ht_add(t, 42) | ht_add(t, 42);
    check(ok == 0, "one key x3: adds return 0");
    check(ht_count(t, 42) == 3, "one key x3: count 3");
    check(ht_size(t) == 1, "one key x3: size 1");
    check(ht_longest_chain(t) == 1, "one key x3: longest chain 1");
    ht_destroy(t);
}

/* 5 and 15 with 10 buckets both land in bucket 5:
 *   bucket 5: 15 -> 5      (15 was added last, so it is at the front)
 * 25 would land there too, but was never added.
 */
static void test_same_bucket(void) {
    ht_t *t = ht_create(10);
    ht_add(t, 5);
    ht_add(t, 15);
    ht_add(t, 5);
    check(ht_count(t, 5) == 2, "same bucket: 5 counted 2");
    check(ht_count(t, 15) == 1, "same bucket: 15 counted 1");
    check(ht_count(t, 25) == 0, "same bucket: 25 never added, 0");
    check(ht_size(t) == 2, "same bucket: size 2");
    check(ht_longest_chain(t) == 2, "same bucket: longest chain 2");
    ht_destroy(t);
}

static void test_one_to_thousand(void) {
    ht_t *t = ht_create(10);
    check(add_range(t, 1, 1000, 1) == 0, "1..1000: adds return 0");
    bool all_one = true;
    for (int k = 1; k <= 1000; k++) {
        if (ht_count(t, k) != 1) {
            all_one = false;
        }
    }
    check(all_one, "1..1000: each counted once");
    check(ht_count(t, 0) == 0, "1..1000: 0 not added");
    check(ht_count(t, 1001) == 0, "1..1000: 1001 not added");
    check(ht_size(t) == 1000, "1..1000: size 1000");
    ht_destroy(t);
}

// The four rows of Table 2.
static void test_longest_chain(int first, int last, int step,
                               size_t nbuckets, size_t expected,
                               const char *name) {
    ht_t *t = ht_create(nbuckets);
    add_range(t, first, last, step);
    check(ht_longest_chain(t) == expected, name);
    ht_destroy(t);
}

static void test_table2(void) {
    test_longest_chain(1, 1000, 1, 10, 100,
                       "table 2: 1..1000, 10 buckets -> 100");
    test_longest_chain(1, 1000, 1, 1000, 1,
                       "table 2: 1..1000, 1000 buckets -> 1");
    test_longest_chain(10, 10000, 10, 1000, 10,
                       "table 2: 10..10000 by 10, 1000 buckets -> 10");
    test_longest_chain(10, 10000, 10, 1009, 1,
                       "table 2: 10..10000 by 10, 1009 buckets -> 1");
}

// NULL table: every function must cope.
static void test_null(void) {
    check(ht_add(NULL, 1) == -1, "NULL: add returns -1");
    check(ht_count(NULL, 1) == 0, "NULL: count 0");
    check(ht_size(NULL) == 0, "NULL: size 0");
    check(ht_longest_chain(NULL) == 0, "NULL: longest chain 0");
    ht_destroy(NULL);                        // must not crash
    check(true, "NULL: destroy does nothing");
}

// Full tables, with long chains and with one chain holding everything.
// make memcheck reports a leak here if destroy misses a node.
static void test_destroy_full(void) {
    ht_t *t = ht_create(7);
    add_range(t, 0, 9999, 1);
    add_range(t, 0, 9999, 3);                // repeats too
    check(ht_size(t) == 10000, "destroy full: size 10000 before destroy");
    ht_destroy(t);

    t = ht_create(1);                        // one bucket: one long chain
    add_range(t, 0, 499, 1);
    check(ht_longest_chain(t) == 500, "destroy full: 1 bucket, chain 500");
    ht_destroy(t);
    check(true, "destroy full: no crash");
}

int main(void) {
    test_zero_buckets();
    test_empty();
    test_one_key_three_times();
    test_same_bucket();
    test_one_to_thousand();
    test_table2();
    test_null();
    test_destroy_full();

    printf("\n%d passed, %d failed\n", pass_count, fail_count);
    return fail_count > 0 ? 1 : 0;
}
