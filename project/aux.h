#ifndef AUX_H
#define AUX_H

/* aux: an opaque sorted dynamic array of temperatures (capacity 4, doubles
   when full), with binary search, used to find the median temperature at the
   end of a run.

   The array is sorted on every add: binary search finds where the new value
   goes, and the bigger values move one place right. So it is sorted at every
   moment, and search works at any time. */

#include <stdbool.h>
#include <stddef.h>

#define AUX_START_CAPACITY 4    // room at first; doubles when full

typedef struct aux aux_t;       // opaque: the struct is in aux.c

/* Returns: a new, empty array with room for 4 values, or NULL if memory runs
            out (then nothing is leaked).
   Assumes: the caller frees it with aux_destroy. */
aux_t *aux_create(void);

/* Frees the array and the values it holds. NULL does nothing. */
void aux_destroy(aux_t *a);

/* Takes: an array and a value.
   Puts v where it belongs, so the array stays sorted, smallest first. If the
   array is full, it first doubles the room with realloc.
   Returns: 0, or -1 if a is NULL, v is not a number (NaN), or memory runs
            out: then the array is unchanged. */
int aux_add(aux_t *a, float v);

/* Binary search.
   Takes: an array, a value, and where to put a position (index may be NULL).
   Sets *index to the position of the FIRST value >= v: if v is there, that
   is its first copy; if not, it is where v would go (0 if v is below all
   values, the count if v is above all values).
   Returns: true if v is in the array, false if not (always false for an
            empty or NULL array, with *index = 0). */
bool aux_search(const aux_t *a, float v, size_t *index);

/* Takes: an array, a position, and where to put the value.
   Returns: 0 and *v = the value at position i (0 is the smallest), or -1 if
            a or v is NULL or i is not less than the count (*v unchanged). */
int aux_get(const aux_t *a, size_t i, float *v);

/* Takes: an array and where to put the median.
   The median is the value in the middle; with an even count, the lower of
   the two middle values (position (count - 1) / 2), so it is always a value
   that was really added.
   Returns: 0, or -1 if a or median is NULL or the array is empty (*median unchanged). */
int aux_median(const aux_t *a, float *median);

/* Returns: how many values it holds; 0 for NULL. */
size_t aux_count(const aux_t *a);

/* Returns: how many values fit before it has to grow; 0 for NULL. */
size_t aux_capacity(const aux_t *a);

#endif
