# HW9: A Table That Counts

This folder has a hash table ADT (`ht.h` / `ht.c`) that counts how
often each key was added, using separate chaining: each bucket is a
linked list of the keys that land in it, and a key's bucket is
`key % nbuckets`. `tests/test_ht.c` tests it.

## Building and testing

From inside hw09:

    make           # builds ht.o and tests/test_ht
    make test      # runs tests/test_ht
    make memcheck  # rebuilds the tests with AddressSanitizer + UBSan and runs them
    make clean     # deletes everything the build made

Each test prints PASS or FAIL. The program exits with 1 if any test
fails and with 0 if they all pass.

## Why row 3 of Table 2 gives 10, and why 1009 buckets fix it

Every key 10, 20, ..., 10000 is a multiple of 10, and so is 1000, so
`key % 1000` is always a multiple of 10: only the 100 buckets 0, 10,
..., 990 are ever used, and the 1000 keys pile up 10 per bucket.
1009 is prime, so it shares no factor with 10, and two keys 10a and 10b
can only land in the same bucket if 1009 divides a − b, which never
happens for a and b between 1 and 1000, so every key gets its own
bucket.
