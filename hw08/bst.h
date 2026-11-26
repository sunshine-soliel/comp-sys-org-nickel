#ifndef BST_H
#define BST_H

#include <stdbool.h>
#include <stddef.h>

// A binary search tree of int keys. The struct is opaque: only bst.c
// knows what is inside, so callers can only use the functions below.
typedef struct bst bst_t;          /* opaque */

// Takes: nothing.
// Returns: a new, empty tree, or NULL if malloc fails.
// Assumes: the caller frees it later with bst_destroy.
bst_t *bst_create(void);

// Takes: a tree made by bst_create, or NULL.
// Returns: nothing. Frees every node and then the tree itself.
// Assumes: t is not used again afterwards. NULL does nothing.
void    bst_destroy(bst_t *t);

// Takes: a tree and a key to add.
// Returns: 0 on success, -1 if t is NULL or malloc fails (then the tree
//          is unchanged).
// Assumes: nothing about key. Smaller keys go left, all others go right,
//          so an equal key is kept, to the right of the one already there.
int     bst_insert(bst_t *t, int key);

// Takes: a tree, a key to look for, and where to store the visit count
//        (visits may be NULL if the caller doesn't want it).
// Returns: true if key is in the tree, false if not. If visits is not
//          NULL, *visits = number of nodes compared, found or not.
// Assumes: nothing. A NULL or empty tree gives false and 0 visits.
bool    bst_contains(const bst_t *t, int key, size_t *visits);

// Takes: a tree, or NULL.
// Returns: the number of keys in it (duplicates count). NULL gives 0.
size_t bst_size(const bst_t *t);

// Takes: a tree, or NULL.
// Returns: the number of nodes on the longest path from the root down.
//          Empty tree: 0, one node: 1, NULL: 0.
size_t bst_height(const bst_t *t);

// Bonus.
// Takes: a tree and a key to remove.
// Returns: 0 if one copy of key was removed (exactly one node freed),
//          -1 if t is NULL or key is not in the tree (tree unchanged).
// Assumes: if there are duplicates, the copy removed is the first one a
//          search reaches. A node with two children takes the smallest
//          key of its right subtree, and that key's node is freed instead.
int     bst_remove(bst_t *t, int key);

#endif
