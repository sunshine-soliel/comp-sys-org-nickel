/* Unit tests for the sorted dynamic array with binary search (aux.c). */

#include <math.h>
#include "check.h"
#include "../aux.h"

// true if every value is <= the next one
static bool is_sorted(const aux_t *a)
{
    for (size_t i = 1; i < aux_count(a); i++) {
        float before, here;
        aux_get(a, i - 1, &before);
        aux_get(a, i, &here);
        if (before > here) {
            return false;
        }
    }
    return true;
}

// An array of 20.0, 30.0, 40.0, 50.0, 60.0, added out of order
static aux_t *five_values(void)
{
    aux_t *a = aux_create();
    aux_add(a, 40.0f);
    aux_add(a, 20.0f);
    aux_add(a, 60.0f);
    aux_add(a, 30.0f);
    aux_add(a, 50.0f);
    return a;
}

// ---- required ----------------------------------------------------------------

static void test_empty(void)
{
    aux_t *a = aux_create();
    size_t i = 99;
    check(a != NULL && aux_count(a) == 0, "aux: create gives an empty array");
    check(aux_search(a, 20.0f, &i) == false && i == 0, "aux: search an empty array: not found, position 0");
    aux_destroy(a);
}

static void test_grow_past_4(void)
{
    aux_t *a = five_values();
    check(aux_count(a) == 5, "aux: 5 adds, count 5 (grew past 4)");
    check(aux_capacity(a) == 8, "aux: capacity 8 after the 5th add");
    check(is_sorted(a), "aux: still sorted after growing");
    aux_destroy(a);
}

static void test_search_cases(void)
{
    aux_t *a = five_values();           // 20 30 40 50 60
    size_t i = 99;

    check(aux_search(a, 20.0f, &i) && i == 0, "aux: search the first value: found at 0");
    check(aux_search(a, 60.0f, &i) && i == 4, "aux: search the last value: found at 4");
    check(!aux_search(a, 35.0f, &i) && i == 2, "aux: search an absent value (35): not found, would go at 2");
    check(!aux_search(a, 10.0f, &i) && i == 0, "aux: search below all values: not found, would go at 0");
    check(!aux_search(a, 70.0f, &i) && i == 5, "aux: search above all values: not found, would go at 5 (the count)");
    aux_destroy(a);
}

// ---- extras ------------------------------------------------------------------

static void test_capacity_doubles(void)
{
    aux_t *a = aux_create();
    bool ok = aux_capacity(a) == 4;
    for (int k = 1; k <= 9; k++) {
        aux_add(a, (float)k);
        if (k == 4 && aux_capacity(a) != 4)  ok = false;   // 4 fit without growing
        if (k == 5 && aux_capacity(a) != 8)  ok = false;   // 5th: 4 -> 8
        if (k == 8 && aux_capacity(a) != 8)  ok = false;
        if (k == 9 && aux_capacity(a) != 16) ok = false;   // 9th: 8 -> 16
    }
    check(ok, "aux: capacity starts at 4 and doubles: 4, 8, 16");
    check(aux_count(a) == 9, "aux: count 9 after 9 adds");
    aux_destroy(a);
}

static void test_median(void)
{
    aux_t *a = five_values();           // 20 30 40 50 60
    float m = -1.0f;
    check(aux_median(a, &m) == 0 && m == 40.0f, "aux: median of 5 values is the middle one (40)");
    size_t i = 99;
    check(aux_search(a, m, &i) && i == 2, "aux: binary search finds the median at position 2");
    aux_destroy(a);

    a = aux_create();
    aux_add(a, 61.0f);
    aux_add(a, 60.0f);
    aux_add(a, 63.0f);
    aux_add(a, 62.0f);                  // 60 61 62 63
    check(aux_median(a, &m) == 0 && m == 61.0f, "aux: median of 4 values is the lower middle (61)");
    aux_destroy(a);

    a = aux_create();
    m = -1.0f;
    check(aux_median(a, &m) == -1 && m == -1.0f, "aux: median of an empty array: -1, unchanged");
    aux_destroy(a);
}

static void test_repeats(void)
{
    aux_t *a = aux_create();
    float values[] = { 60.0f, 61.0f, 60.0f, 59.0f, 60.0f, 61.0f };   // 59 60 60 60 61 61
    for (int k = 0; k < 6; k++) {
        aux_add(a, values[k]);
    }
    size_t i = 99;
    check(aux_search(a, 60.0f, &i) && i == 1, "aux: repeated 60.0: search reports the first copy (1)");
    check(aux_search(a, 61.0f, &i) && i == 4, "aux: repeated 61.0: search reports the first copy (4)");
    check(aux_count(a) == 6 && is_sorted(a), "aux: repeats are all kept, in order");
    aux_destroy(a);
}

static void test_out_of_order(void)
{
    aux_t *a = aux_create();
    // a fixed shuffle of 100 values, 0.0 to 99.0: (37 * k) % 100 visits each once
    for (int k = 0; k < 100; k++) {
        aux_add(a, (float)((37 * k) % 100));
    }
    check(aux_count(a) == 100 && aux_capacity(a) == 128, "aux: 100 adds in random order: count 100, capacity 128");
    check(is_sorted(a), "aux: 100 adds in random order come out sorted");

    float first = -1.0f, last = -1.0f;
    aux_get(a, 0, &first);
    aux_get(a, 99, &last);
    check(first == 0.0f && last == 99.0f, "aux: smallest first (0.0), biggest last (99.0)");
    aux_destroy(a);
}

static void test_bad_input(void)
{
    size_t i = 99;
    float v = -1.0f;
    check(aux_add(NULL, 1.0f) == -1, "aux: add to NULL returns -1");
    check(!aux_search(NULL, 1.0f, &i) && i == 0, "aux: search NULL: not found, position 0");
    check(aux_count(NULL) == 0 && aux_capacity(NULL) == 0, "aux: NULL has count 0 and capacity 0");
    check(aux_median(NULL, &v) == -1, "aux: median of NULL returns -1");

    aux_t *a = aux_create();
    check(aux_add(a, NAN) == -1 && aux_count(a) == 0, "aux: NaN is refused, array unchanged");
    check(aux_get(a, 0, &v) == -1 && v == -1.0f, "aux: get past the end returns -1, unchanged");
    aux_destroy(a);

    aux_destroy(NULL);                  // must not crash
    check(true, "aux: destroy NULL does nothing");
}

int main(void)
{
    test_empty();
    test_grow_past_4();
    test_search_cases();
    test_capacity_doubles();
    test_median();
    test_repeats();
    test_out_of_order();
    test_bad_input();
    return 0;
}
