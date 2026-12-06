# AI Usage

## Tool
Claude (claude.ai)

## How I used it
- Claude wrote ht.h, ht.c, tests/test_ht.c, and the Makefile from the
  HW9 handout, following the style of my HW8 bst code and Makefile.
- Claude ran make test and make memcheck (all 31 checks pass, no
  sanitizer reports) and also checked the tests under valgrind.
- Claude drafted README.md, including the two sentences about Table 2.
- TODO (edit before submitting): what I did to understand the code,
  e.g. drew the buckets for 12 5 22 5 with 10 buckets by hand, traced
  ht_add for a new key and for a repeated key, worked out why
  10, 20, ..., 10000 with 1000 buckets gives chains of 10, etc.

## Something the AI got wrong or I had to fix
- Claude's first draft of ht.c had a comment describing how
  Karumanchi's code stores the table, which it hadn't checked against
  the book, so it took the comment out.
- TODO: anything else you changed.
