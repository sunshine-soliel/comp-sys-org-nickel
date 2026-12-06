#ifndef HT_H
#define HT_H

#include <stddef.h>

// A hash table that counts how many times each int key was added.
// Separate chaining: each bucket is a linked list of the keys that land
// in it, and a key's bucket is key % nbuckets. The struct is opaque:
// only ht.c knows what is inside, so callers can only use the functions
// below.
typedef struct ht ht_t;            /* opaque */

// Takes: the number of buckets.
// Returns: a new, empty table with nbuckets buckets, all empty. NULL if
//          nbuckets is 0 or malloc fails (then nothing is leaked).
// Assumes: the caller frees it later with ht_destroy.
ht_t   *ht_create(size_t nbuckets);

// Takes: a table made by ht_create, or NULL.
// Returns: nothing. Frees every node, the bucket array, and the table.
// Assumes: t is not used again afterwards. NULL does nothing.
void    ht_destroy(ht_t *t);

// Takes: a table and a key to count once more.
// Returns: 0 on success. -1 if t is NULL or malloc fails (then the table
//          is unchanged). A key already in its chain gets its count
//          raised by 1. A new key gets a new node with count 1, at the
//          front of its chain.
// Assumes: key is not negative.
int     ht_add(ht_t *t, int key);

// Takes: a table (not changed) and a key to look up.
// Returns: how many times key was added. 0 if never, or if t is NULL.
// Assumes: key is not negative.
size_t  ht_count(const ht_t *t, int key);

// Takes: a table (not changed), or NULL.
// Returns: the number of different keys in it. NULL gives 0.
size_t  ht_size(const ht_t *t);

// Takes: a table (not changed), or NULL.
// Returns: the number of nodes in the longest chain. An empty table or
//          NULL gives 0.
size_t  ht_longest_chain(const ht_t *t);

#endif
