#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>
#include "../bst.h"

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

// The input that crashed the faithful port: searching an empty tree.
// The original read root->data while root was still NULL.
static void test_empty_search(void) {
    bst_t *t = bst_create();
    size_t visits = 99;
    check(t != NULL, "empty: create");
    check(bst_contains(t, 5, &visits) == false, "empty: 5 not found");
    check(visits == 0, "empty: 0 visits");
    check(bst_size(t) == 0, "empty: size 0");
    check(bst_height(t) == 0, "empty: height 0");
    bst_destroy(t);
}

// NULL tree: every function must cope.
static void test_null_tree(void) {
    size_t visits = 99;
    check(bst_insert(NULL, 1) == -1, "NULL: insert returns -1");
    check(bst_contains(NULL, 1, &visits) == false, "NULL: not found");
    check(visits == 0, "NULL: 0 visits");
    check(bst_size(NULL) == 0, "NULL: size 0");
    check(bst_height(NULL) == 0, "NULL: height 0");
    bst_destroy(NULL);                       // must not crash
    check(true, "NULL: destroy does nothing");
}

/* The original's seven keys:
 *          27
 *        /    \
 *      14      35
 *     /  \    /  \
 *   10   19  31   42
 */
static void test_original_seven(void) {
    int keys[7] = { 27, 14, 35, 10, 19, 31, 42 };
    bst_t *t = bst_create();
    int ok = 0;
    for (int i = 0; i < 7; i++) {
        ok |= bst_insert(t, keys[i]);
    }
    check(ok == 0, "seven: all inserts return 0");
    check(bst_size(t) == 7, "seven: size 7");
    check(bst_height(t) == 3, "seven: height 3");

    size_t visits = 0;
    check(bst_contains(t, 31, &visits) == true, "seven: 31 found");
    check(visits == 3, "seven: 31 in 3 visits (27 35 31)");

    visits = 0;
    check(bst_contains(t, 15, &visits) == false, "seven: 15 not found");
    check(visits == 3, "seven: 15 in 3 visits (27 14 19)");

    check(bst_contains(t, 27, NULL) == true, "seven: visits may be NULL");
    bst_destroy(t);
}

// A duplicate is kept, to the right of the first one.
static void test_duplicate(void) {
    bst_t *t = bst_create();
    bst_insert(t, 5);
    bst_insert(t, 5);
    check(bst_size(t) == 2, "duplicate: size 2");
    check(bst_height(t) == 2, "duplicate: height 2 (second 5 is a right child)");
    check(bst_contains(t, 5, NULL) == true, "duplicate: 5 found");
    bst_destroy(t);
}

// Increasing keys make a chain going right: height == number of keys.
static void test_increasing(void) {
    bst_t *t = bst_create();
    for (int k = 1; k <= 100; k++) {
        bst_insert(t, k);
    }
    size_t visits = 0;
    check(bst_size(t) == 100, "increasing: size 100");
    check(bst_height(t) == 100, "increasing: height 100");
    check(bst_contains(t, 100, &visits) && visits == 100,
          "increasing: 100 found in 100 visits");
    bst_destroy(t);
}

// Destroying a full tree. Under make memcheck, a missing free shows up
// as a leak, and a free in the wrong order as a use-after-free.
static void test_destroy_full(void) {
    bst_t *t = bst_create();
    for (int k = 0; k < 1000; k++) {
        bst_insert(t, (k * 37) % 1000);      // a mixed-up order
    }
    check(bst_size(t) == 1000, "destroy: size 1000 before destroy");
    bst_destroy(t);
    check(true, "destroy: full tree destroyed (memcheck checks for leaks)");
}

int main(void) {
    test_empty_search();
    test_null_tree();
    test_original_seven();
    test_duplicate();
    test_increasing();
    test_destroy_full();

    printf("\n%d passed, %d failed\n", pass_count, fail_count);
    return fail_count > 0 ? 1 : 0;
}
