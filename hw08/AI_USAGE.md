# AI Usage

## Tool
Claude (claude.ai)

## How I used it
- Claude wrote bst.h, bst.c, treestats.c, tests/test_bst.c,
  tests/test_remove.c, and the Makefile, starting from
  BinarySearchTree.c.
- Claude first ported search with the original loop, ran the tests
  under make memcheck to get the crash on an empty tree, and then fixed
  bst_contains.
- Claude drafted README.md and BONUS.md. I re-ran
  `seq 1 1023 | sort -R | ./treestats` myself and put my own output in
  the README.
- TODO (edit before submitting): what I did to understand the code,
  e.g. drew the trees for the tests by hand, traced bst_contains and
  bst_remove, etc.

## Something the AI got wrong or I had to fix
- The first version of the tree drawing in test_bst.c was in `//`
  comments ending in a backslash, which gcc warned is a multi-line
  comment. It was changed to a `/* */` comment.
- TODO: anything else you changed.
