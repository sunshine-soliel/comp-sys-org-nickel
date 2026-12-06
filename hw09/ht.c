#include <stdlib.h>
#include "ht.h"

// One key in a chain, with how many times it was added.
struct node {
   int key;
   size_t count;
   struct node *next;
};

// The table. buckets[i] is the head of chain i (NULL means empty).
// Each table carries its own bucket count and buckets, so nothing is
// global and there can be many tables at once.
struct ht {
   struct node **buckets;
   size_t nbuckets;
   size_t size;                   // number of different keys
};

// Helper: which bucket a key goes in. Keys are never negative, so
// key % nbuckets is the same as the spec's key % nbuckets.
static size_t bucket_of(const ht_t *t, int key) {
   return (size_t)key % t->nbuckets;
}

// Helper: walks one chain and returns the node with key, or NULL.
static struct node *find(const ht_t *t, int key) {
   struct node *current = t->buckets[bucket_of(t, key)];
   while (current != NULL) {
      if (current->key == key) {
         return current;
      }
      current = current->next;
   }
   return NULL;
}

ht_t *ht_create(size_t nbuckets) {
   if (nbuckets == 0) {
      return NULL;
   }

   ht_t *t = malloc(sizeof(*t));
   if (t == NULL) {
      return NULL;
   }

   // calloc sets every bucket head to NULL, so every chain starts empty.
   t->buckets = calloc(nbuckets, sizeof(struct node *));
   if (t->buckets == NULL) {
      free(t);                    // nothing leaked
      return NULL;
   }

   t->nbuckets = nbuckets;
   t->size = 0;
   return t;
}

void ht_destroy(ht_t *t) {
   if (t == NULL) {
      return;
   }

   for (size_t i = 0; i < t->nbuckets; i++) {
      struct node *current = t->buckets[i];
      while (current != NULL) {
         struct node *next = current->next;   // save before freeing
         free(current);
         current = next;
      }
   }
   free(t->buckets);
   free(t);
}

int ht_add(ht_t *t, int key) {
   if (t == NULL) {
      return -1;
   }

   // Already in the chain: one more of it.
   struct node *found = find(t, key);
   if (found != NULL) {
      found->count++;
      return 0;
   }

   // New key: a new node with count 1 at the front of its chain.
   struct node *n = malloc(sizeof(*n));
   if (n == NULL) {
      return -1;                  // table unchanged
   }
   size_t i = bucket_of(t, key);
   n->key = key;
   n->count = 1;
   n->next = t->buckets[i];
   t->buckets[i] = n;
   t->size++;
   return 0;
}

size_t ht_count(const ht_t *t, int key) {
   if (t == NULL) {
      return 0;
   }
   struct node *found = find(t, key);
   if (found == NULL) {
      return 0;
   }
   return found->count;
}

// The number of different keys is counted in ht_add, so this is O(1).
size_t ht_size(const ht_t *t) {
   if (t == NULL) {
      return 0;
   }
   return t->size;
}

size_t ht_longest_chain(const ht_t *t) {
   if (t == NULL) {
      return 0;
   }

   size_t longest = 0;
   for (size_t i = 0; i < t->nbuckets; i++) {
      size_t length = 0;
      for (struct node *n = t->buckets[i]; n != NULL; n = n->next) {
         length++;
      }
      if (length > longest) {
         longest = length;
      }
   }
   return longest;
}
