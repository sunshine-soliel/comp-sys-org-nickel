# HW8: Porting a Binary Search Tree

This folder turns TutorialsPoint's `BinarySearchTree.c` into a small
ADT (`bst.h` / `bst.c`) with no globals, a test program
(`tests/test_bst.c`), and a tool that prints a tree's size and height
(`treestats.c`).

## Building and testing

From inside hw08:

    make           # builds bst.o, treestats, and tests/test_bst
    make test      # runs tests/test_bst
    make memcheck  # rebuilds the tests with AddressSanitizer + UBSan and runs them
    make bonus     # (bonus) builds and runs tests/test_remove with the sanitizers
    make clean     # deletes everything the build made

Each test prints PASS or FAIL. The program exits with 1 if any test
fails and with 0 if they all pass.

## The crash

I first ported `search` as it was, with the same loop:
`while (current->data != key)`. The first test in `test_bst.c` is
`test_empty_search`: create a tree, insert nothing, and call
`bst_contains(t, 5, &visits)`. Under `make memcheck` it crashed. This is
the first line of the report:

    bst.c:109:17: runtime error: member access within null pointer of type 'struct node'

(AddressSanitizer then reports `SEGV on unknown address 0x000000000000`
in `bst_contains`.)

The loop reads `current->data` before it checks whether `current` is
NULL, so on an empty tree it dereferences a NULL root. The original
never noticed because its `main` always inserts seven keys before it
searches, so the root is never NULL when `search` runs.

The fix: the loop is now `while (current != NULL)`, and the
`current->data == key` check happens inside it. An empty or NULL tree
now gives false with 0 visits.

## What order does to a tree

Increasing order:

    $ seq 1 1023 | ./treestats
    n 1023, height 1023

Shuffled order:

    $ seq 1 1023 | sort -R | ./treestats
    n 1023, height 22

In increasing order, every new key is bigger than all the others, so it
always goes right and the tree turns into a 1023-node chain (a linked
list). Shuffled, the height was 22, close to the best possible 10
(log2 of 1024), and since a search visits at most one node per level, the
worst search took 1023 visits in the first tree and only 22 in the
second.
