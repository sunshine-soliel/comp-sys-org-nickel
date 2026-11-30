#ifndef STORE_H
#define STORE_H

/* store: an opaque binary search tree of records (reading, state, status word),
   ordered by timestamp. Create, insert, find, in-order walk, count, height,
   destroy. */

#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include "sensor.h"
#include "fsm.h"

// One record: everything main knows about one tick
typedef struct {
    reading_t   reading;   // timestamp (the key), temperature, humidity
    fsm_state_t state;     // the state at that moment
    uint32_t    status;    // the packed status word (status.h)
} record_t;

// Opaque: only store.c knows what is inside
typedef struct store store_t;

// The callback store_walk calls once per record. ctx is whatever the caller
// passed to store_walk, so the callback can keep its own data without globals.
typedef void (*store_visit_fn)(const record_t *r, void *ctx);

/* Takes: two records.
   Returns: negative if a is earlier than b, 0 if same timestamp, positive if later.
   This is the only place that decides the order of the store. */
int record_compare(const record_t *a, const record_t *b);

/* Returns: a new, empty store, or NULL if malloc fails.
   Assumes: the caller frees it with store_destroy. */
store_t *store_create(void);

/* Frees every record and the store itself. NULL does nothing. */
void store_destroy(store_t *s);

/* Takes: a store and a record. The store keeps its own copy of *r.
   Returns: 0 on success; -1 if s or r is NULL, malloc fails, or a record
            with the same timestamp is already there (store unchanged). */
int store_insert(store_t *s, const record_t *r);

/* Takes: a store, a timestamp, and where to copy the record (out may be NULL).
   Returns: 0 if found (and *out filled in), -1 if not found or s is NULL. */
int store_find(const store_t *s, time_t key, record_t *out);

/* Calls visit(record, ctx) once per record, earliest timestamp first.
   NULL s or NULL visit does nothing. */
void store_walk(const store_t *s, store_visit_fn visit, void *ctx);

/* Returns: the number of records; 0 for NULL. */
size_t store_count(const store_t *s);

/* Returns: the number of nodes on the longest path from the root down.
            Empty: 0, one record: 1, NULL: 0. */
size_t store_height(const store_t *s);

#endif
