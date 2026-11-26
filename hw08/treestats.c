// treestats: reads integers from standard input until the end, inserts
// them into a bst in that order, and prints the size and height.
//
//   ./treestats < file
//   n 7, height 3                 exit status 0
//   empty tree                    exit status 0
//   not a number after 4 values   exit status 1

#include <stdio.h>
#include <stdlib.h>
#include "bst.h"

int main(void) {
    bst_t *t = bst_create();
    if (t == NULL) {
        printf("out of memory\n");
        return 1;
    }

    size_t count = 0;
    int key;
    int r;

    // scanf returns 1 when it read a number, 0 when the next thing is
    // not a number, and EOF at the end of the input.
    while ((r = scanf("%d", &key)) == 1) {
        if (bst_insert(t, key) != 0) {
            printf("out of memory after %zu values\n", count);
            bst_destroy(t);
            return 1;
        }
        count++;
    }

    if (r != EOF) {                         // stopped on something else
        printf("not a number after %zu values\n", count);
        bst_destroy(t);
        return 1;
    }

    if (bst_size(t) == 0) {
        printf("empty tree\n");
    } else {
        printf("n %zu, height %zu\n", bst_size(t), bst_height(t));
    }

    bst_destroy(t);
    return 0;
}
