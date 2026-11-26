#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>
#include "../bst.h"

static int pass_count = 0;
static int fail_count = 0;

static void check(bool ok, const char *name) {
    if (ok) {
        printf("PASS: %s\n", name);
        pass_count++;
    } else {
        printf("FAIL: %s\n", name);
        fail_count++;
    }
}

// Checks that key is found in exactly want visits, i.e. at that depth.
static bool at_depth(const bst_t *t, int key, size_t want) {
    size_t visits = 0;
    return bst_contains(t, key, &visits) && visits == want;
}

static bst_t *seven(void) {
    int keys[7] = { 27, 14, 35, 10, 19, 31, 42 };
    bst_t *t = bst_create();
    for (int i = 0; i < 7; i++) {
        bst_insert(t, keys[i]);
    }
    return t;
}

int main(void) {
    // NULL tree and missing key: -1, tree unchanged.
    check(bst_remove(NULL, 1) == -1, "NULL: remove returns -1");
    bst_t *t = bst_create();
    check(bst_remove(t, 1) == -1, "empty: remove returns -1");
    bst_destroy(t);

    t = seven();
    check(bst_remove(t, 99) == -1, "seven: remove 99 returns -1");
    check(bst_size(t) == 7, "seven: size still 7");

    // Remove 10: a leaf (no children).
    check(bst_remove(t, 10) == 0, "remove 10 returns 0");
    check(!bst_contains(t, 10, NULL), "10 gone");
    check(bst_size(t) == 6, "size 6");
    check(at_depth(t, 14, 2) && at_depth(t, 19, 3), "14 and 19 unchanged");

    // Remove 14: one child (19 moves up into its place).
    check(bst_remove(t, 14) == 0, "remove 14 returns 0");
    check(!bst_contains(t, 14, NULL), "14 gone");
    check(bst_size(t) == 5, "size 5");
    check(at_depth(t, 19, 2), "19 moved up to depth 2");

    // Remove 27: two children (31, smallest on the right, takes its place).
    check(bst_remove(t, 27) == 0, "remove 27 returns 0");
    check(!bst_contains(t, 27, NULL), "27 gone");
    check(bst_size(t) == 4, "size 4");
    check(at_depth(t, 31, 1), "31 is the new root");
    check(at_depth(t, 19, 2) && at_depth(t, 35, 2), "19 and 35 at depth 2");
    check(at_depth(t, 42, 3), "42 at depth 3");
    check(bst_height(t) == 3, "height 3");
    bst_destroy(t);

    // Duplicates: remove takes one copy, the first a search reaches.
    t = bst_create();
    bst_insert(t, 5);
    bst_insert(t, 5);
    bst_insert(t, 5);
    check(bst_remove(t, 5) == 0 && bst_size(t) == 2, "dup: one 5 removed");
    check(bst_contains(t, 5, NULL), "dup: other 5s still there");
    check(bst_remove(t, 5) == 0 && bst_remove(t, 5) == 0, "dup: remove the rest");
    check(bst_size(t) == 0 && bst_height(t) == 0, "dup: tree empty");
    check(bst_remove(t, 5) == -1, "dup: nothing left to remove");
    bst_destroy(t);

    // Remove everything from a bigger tree, root first each time.
    t = bst_create();
    for (int k = 0; k < 200; k++) {
        bst_insert(t, (k * 37) % 200);
    }
    int ok = 0;
    for (int k = 0; k < 200; k++) {
        ok |= bst_remove(t, (k * 37) % 200);
    }
    check(ok == 0 && bst_size(t) == 0, "big: all 200 removed");
    bst_destroy(t);

    printf("\n%d passed, %d failed\n", pass_count, fail_count);
    return fail_count > 0 ? 1 : 0;
}
