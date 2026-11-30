#include <stdlib.h>
#include "store.h"

/* A binary search tree of records, ordered by timestamp, started from HW8's
   bst.c: the same node struct (with a record instead of an int), the same
   insert loop, the same destroy and height helpers.

   New: the shape fix. Timestamps arrive in increasing order, so every new
   record goes to the right of the last one, and a plain BST becomes a chain
   (HW8: 1023 sorted keys gave height 1023). So when an insert lands too deep,
   the whole tree is rebuilt perfectly balanced: walk it in order into an
   array of node pointers (sorted, since it is an in-order walk), make the
   middle one the root, and do the same for each half. */

struct node {
    record_t     rec;          // a copy of the caller's record
    struct node *leftChild;    // earlier timestamps
    struct node *rightChild;   // later timestamps
};

struct store {
    struct node *root;
    size_t       size;         // counted in store_insert, so store_count is O(1)
};

// ---- order -------------------------------------------------------------------

int record_compare(const record_t *a, const record_t *b)
{
    // Not "return a->reading.t - b->reading.t": time_t is 64 bits and the
    // difference would not fit in an int.
    if (a->reading.t < b->reading.t) {
        return -1;
    }
    if (a->reading.t > b->reading.t) {
        return 1;
    }
    return 0;
}

// ---- create and destroy (HW8) ------------------------------------------------

store_t *store_create(void)
{
    store_t *s = malloc(sizeof(*s));
    if (s == NULL) {
        return NULL;
    }
    s->root = NULL;
    s->size = 0;
    return s;
}

// Frees both children first, then the node (post-order), so a node is never
// read after it is freed
static void destroy_nodes(struct node *n)
{
    if (n == NULL) {
        return;
    }
    destroy_nodes(n->leftChild);
    destroy_nodes(n->rightChild);
    free(n);
}

void store_destroy(store_t *s)
{
    if (s == NULL) {
        return;
    }
    destroy_nodes(s->root);
    free(s);
}

// ---- height (HW8) ------------------------------------------------------------

// 1 for this node + the taller of its subtrees
static size_t node_height(const struct node *n)
{
    if (n == NULL) {
        return 0;
    }
    size_t left = node_height(n->leftChild);
    size_t right = node_height(n->rightChild);
    return 1 + (left > right ? left : right);
}

size_t store_height(const store_t *s)
{
    if (s == NULL) {
        return 0;
    }
    return node_height(s->root);
}

// ---- the shape fix: rebuild when too tall ------------------------------------

// The best possible height for n nodes: the number of bits in n
// (1 node: 1, 2-3 nodes: 2, 4-7 nodes: 3, ..., 64-127 nodes: 7)
static size_t best_height(size_t n)
{
    size_t h = 0;
    while (n > 0) {
        h++;
        n /= 2;
    }
    return h;
}

// Too tall means: deeper than twice the best possible height
static size_t max_depth(size_t n)
{
    return 2 * best_height(n);
}

// In-order walk that writes each node's address into nodes[], in key order.
// *i is the next free place in the array.
static void collect(struct node *n, struct node **nodes, size_t *i)
{
    if (n == NULL) {
        return;
    }
    collect(n->leftChild, nodes, i);
    nodes[(*i)++] = n;
    collect(n->rightChild, nodes, i);
}

// Builds a perfectly balanced tree from nodes[lo .. hi-1], which are in key
// order: the middle one is the root, the left half its left subtree, the
// right half its right subtree. Returns the root.
static struct node *build(struct node **nodes, size_t lo, size_t hi)
{
    if (lo >= hi) {
        return NULL;                         // no nodes in this range
    }
    size_t mid = lo + (hi - lo) / 2;
    struct node *root = nodes[mid];
    root->leftChild = build(nodes, lo, mid);
    root->rightChild = build(nodes, mid + 1, hi);
    return root;
}

// Rebuilds the whole tree, balanced. The nodes are reused: no record is
// copied and nothing is freed. If the array can't be allocated, the tree
// is left as it is: still correct, just taller.
static void rebuild(store_t *s)
{
    struct node **nodes = malloc(s->size * sizeof *nodes);
    if (nodes == NULL) {
        return;
    }
    size_t i = 0;
    collect(s->root, nodes, &i);
    s->root = build(nodes, 0, s->size);
    free(nodes);
}

// ---- insert (HW8's loop) -----------------------------------------------------

int store_insert(store_t *s, const record_t *r)
{
    if (s == NULL || r == NULL) {
        return -1;
    }

    // 1. Find where the record goes, before allocating anything, so a
    //    duplicate costs no malloc. depth counts the levels on the way down.
    struct node *parent = NULL;
    struct node *current = s->root;
    size_t depth = 1;                        // the new node's depth if the tree is empty
    int cmp = 0;
    while (current != NULL) {
        cmp = record_compare(r, &current->rec);
        if (cmp == 0) {
            return -1;                       // same timestamp already there: store unchanged
        }
        parent = current;
        current = (cmp < 0) ? current->leftChild : current->rightChild;
        depth++;
    }

    // 2. Make the node: a copy of the caller's record
    struct node *tempNode = malloc(sizeof(struct node));
    if (tempNode == NULL) {
        return -1;                           // store unchanged
    }
    tempNode->rec = *r;
    tempNode->leftChild = NULL;
    tempNode->rightChild = NULL;

    // 3. Hang it under its parent (or make it the root)
    if (parent == NULL) {
        s->root = tempNode;
    } else if (cmp < 0) {
        parent->leftChild = tempNode;
    } else {
        parent->rightChild = tempNode;
    }
    s->size++;

    // 4. Too deep? Rebuild. Every other node was fine before this insert,
    //    and the limit only grows with size, so only the new node can be too deep.
    if (depth > max_depth(s->size)) {
        rebuild(s);
    }
    return 0;
}

// ---- find (HW8's bst_contains) -----------------------------------------------

int store_find(const store_t *s, time_t key, record_t *out)
{
    if (s == NULL) {
        return -1;
    }

    // A record that has only the key in it, so record_compare decides the
    // order here too
    record_t wanted = { 0 };
    wanted.reading.t = key;

    struct node *current = s->root;
    while (current != NULL) {
        int cmp = record_compare(&wanted, &current->rec);
        if (cmp == 0) {
            if (out != NULL) {
                *out = current->rec;
            }
            return 0;
        }
        current = (cmp < 0) ? current->leftChild : current->rightChild;
    }
    return -1;
}

// ---- walk and count ----------------------------------------------------------

// Left subtree, this node, right subtree: earliest timestamp first
static void walk_nodes(const struct node *n, store_visit_fn visit, void *ctx)
{
    if (n == NULL) {
        return;
    }
    walk_nodes(n->leftChild, visit, ctx);
    visit(&n->rec, ctx);
    walk_nodes(n->rightChild, visit, ctx);
}

void store_walk(const store_t *s, store_visit_fn visit, void *ctx)
{
    if (s == NULL || visit == NULL) {
        return;
    }
    walk_nodes(s->root, visit, ctx);
}

size_t store_count(const store_t *s)
{
    if (s == NULL) {
        return 0;
    }
    return s->size;
}