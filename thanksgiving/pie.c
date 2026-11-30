// pie.c -- who gets the last slice of pie? (ECE 361 Thanksgiving contest)
//
// ./pie k < file
//
// Goal: the best balance of time and memory.
//
// One malloc per guest, a 24-byte node with two pointers. How the guests
// are seated depends on k:
//  - small k (k <= CIRCLE_K_MAX): a circular singly linked list through
//    ->right. The next guest to leave is a few steps away, and walking a
//    few neighbors is faster than any tree walk.
//  - larger k: a balanced binary tree in seating order. Each node counts
//    the guests still seated below it, so "the i-th guest still at the
//    table" is a walk of about 20 steps among a million guests, whatever
//    k is. Whole laps are skipped with (k - 1) mod (guests left).
//
// Lean trick: when stdin is a regular file (./pie k < file), a node does
// not copy the name. It keeps the name's byte offset in the file and reads
// it back with pread when the guest leaves. The node is then 24 bytes: a
// 32-byte malloc chunk, the smallest glibc has, so the same memory as the
// leanest singly linked list. If stdin is a pipe it cannot be read twice,
// so then the name is stored in the node after the 24 bytes.

#define _POSIX_C_SOURCE 200809L

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define K_MAX 2000000000u

// Up to this k the guests sit in a circular list, above it in a tree.
// Measured on a million guests: the two take the same time near k = 25.
#ifndef CIRCLE_K_MAX
#define CIRCLE_K_MAX 24u
#endif

typedef struct guest {
    struct guest *left;     // guests seated before this one (in the tree)
    struct guest *right;    // guests seated after; also the list link
                            // while the file is read
    uint32_t seated;        // guests still seated in this subtree,
                            // this one included if it has not left
    uint32_t where;         // file mode: byte offset of the name in stdin
                            // copy mode: length of name[]
                            // top bit (LEFT_TABLE): this guest has left
    char name[];            // copy mode only: the name, no '\0'
} guest_t;

#define LEFT_TABLE 0x80000000u      // flag bit in guest_t.where
#define WHERE_MAX  0x7fffffffu      // largest offset or length

// The way down from the root to the last guest who left. A finger into
// the tree, not a copy of it: the next guest to leave is usually close,
// so the search starts from the lowest subtree that holds them.
#define DEPTH_MAX 64                // a balanced tree of 2^32 is 33 deep
typedef struct {
    guest_t *node[DEPTH_MAX];
    uint32_t before[DEPTH_MAX];     // seated guests before node's subtree
    int      depth;                 // node[0..depth-1] are on the path
} path_t;

// Where the names come from, and a small cache for reading them back.
typedef struct {
    int    from_file;       // 1: names are read back from stdin by offset
    char  *buf;             // file mode: cache of bytes of stdin
    size_t cap;             // size of buf
    off_t  start;           // file offset of buf[0]
    size_t len;             // bytes in buf (less than asked: end of file)
    size_t asked;           // bytes the last pread asked for
    unsigned hits;          // names served from buf since that pread
} names_t;

#define READ_SMALL 128      // one name: the guests leave far apart
#define READ_BIG   4096     // a block: the guests leave close together

// Output buffer, written to stdout with write() when full.
typedef struct {
    char   buf[1 << 16];
    size_t len;
} out_t;

// ---------------------------------------------------------------- output

// Takes: an output buffer.
// Returns: 0, or -1 if write() failed.
static int out_flush(out_t *o)
{
    size_t done = 0;
    while (done < o->len) {
        ssize_t w = write(STDOUT_FILENO, o->buf + done, o->len - done);
        if (w < 0)
            return -1;
        done += (size_t)w;
    }
    o->len = 0;
    return 0;
}

// Takes: an output buffer and n bytes at s.
// Returns: 0, or -1 if write() failed. Long strings are written in pieces.
static int out_put(out_t *o, const char *s, size_t n)
{
    while (n > 0) {
        if (o->len == sizeof o->buf && out_flush(o) != 0)
            return -1;
        size_t room = sizeof o->buf - o->len;
        size_t take = n < room ? n : room;
        memcpy(o->buf + o->len, s, take);
        o->len += take;
        s += take;
        n -= take;
    }
    return 0;
}

// ---------------------------------------------------------------- names

// Takes: the names source and a guest.
// Returns: in *len the length of the guest's name, and a pointer to it
//          (valid until the next call), or NULL if pread fails or the
//          file changed under us.
// Assumes: in file mode, g->where is the offset of a line that was read
//          as a non-empty name.
static const char *name_of(names_t *nm, const guest_t *g, size_t *len)
{
    if (!nm->from_file) {
        *len = g->where & WHERE_MAX;
        return g->name;
    }

    off_t at = (off_t)(g->where & WHERE_MAX);
    for (;;) {
        // Is the whole line, up to its '\n' or the end of the file, in buf?
        if (at >= nm->start && at < nm->start + (off_t)nm->len) {
            const char *p = nm->buf + (at - nm->start);
            size_t left = nm->len - (size_t)(at - nm->start);
            const char *nl = memchr(p, '\n', left);
            if (nl != NULL || nm->len < nm->asked) {
                size_t n = nl != NULL ? (size_t)(nl - p) : left;
                if (n > 0 && p[n - 1] == '\r')
                    n--;
                if (n == 0)
                    return NULL;            // file changed: not a name
                *len = n;
                nm->hits++;
                return p;
            }
            if (at == nm->start) {          // line longer than buf: grow
                if (nm->asked == nm->cap) {
                    char *bigger = realloc(nm->buf, nm->cap * 2);
                    if (bigger == NULL)
                        return NULL;
                    nm->buf = bigger;
                    nm->cap *= 2;
                }
                nm->hits = READ_BIG;        // ask for all of buf
            }
        }
        // Read from this name on. With a small k the next guests to leave
        // are a few lines later, and a big block holds them too; with a
        // big k they are anywhere, and a big block is wasted copying.
        nm->asked = nm->hits > 1 ? nm->cap : READ_SMALL;
        nm->hits = 0;
        ssize_t r = pread(STDIN_FILENO, nm->buf, nm->asked, at);
        if (r <= 0)
            return NULL;
        nm->start = at;
        nm->len = (size_t)r;
    }
}

// ---------------------------------------------------------------- tree

// Takes: a pointer to the head of a list of guests linked by ->right, and
//        how many of them to use (n of them must be there).
// Returns: a balanced tree of those n guests in list order; *list then
//          points at the guest after them. Every ->seated is set.
static guest_t *build(guest_t **list, uint32_t n)
{
    if (n == 0)
        return NULL;
    guest_t *left = build(list, n / 2);
    guest_t *root = *list;
    *list = root->right;
    root->left = left;
    root->right = build(list, n - n / 2 - 1);
    root->seated = n;
    return root;
}

// Takes: a path whose node[0] is the root (depth >= 1), and i, counted
//        from 0.
// Returns: the i-th guest still seated, in seating order. That guest
//          leaves: it is marked LEFT_TABLE and ->seated goes down by one
//          on the way from the root, so it is no longer counted. The node
//          stays in the tree. The path then leads to that guest.
// Assumes: i < root->seated, and the path is the one this function left
//          (or just the root).
static guest_t *leave(path_t *p, uint32_t i)
{
    // Climb to the lowest subtree on the path that holds guest i.
    int d = p->depth - 1;
    while (d > 0 && (i < p->before[d]
                     || i - p->before[d] >= p->node[d]->seated))
        d--;
    guest_t *t = p->node[d];
    uint32_t before = p->before[d];

    // Walk down by the counts, as from the root.
    for (;;) {
        p->node[d] = t;
        p->before[d] = before;
        d++;
        uint32_t l = t->left != NULL ? t->left->seated : 0;
        uint32_t at = i - before;           // rank of i in this subtree
        if (at < l) {
            t = t->left;
        } else if (at == l && !(t->where & LEFT_TABLE)) {
            break;
        } else {
            before += l + !(t->where & LEFT_TABLE);
            t = t->right;
        }
    }
    p->depth = d;

    // The guest leaves: every subtree on the path has one guest fewer.
    t->where |= LEFT_TABLE;
    for (int j = 0; j < d; j++)
        p->node[j]->seated--;
    return t;
}

// Takes: a tree, or NULL.
// Returns: nothing. Frees every node.
static void free_tree(guest_t *t)
{
    while (t != NULL) {
        free_tree(t->left);
        guest_t *right = t->right;
        free(t);
        t = right;
    }
}

// Takes: a list of guests linked by ->right, or NULL.
// Returns: nothing. Frees every node.
static void free_list(guest_t *g)
{
    while (g != NULL) {
        guest_t *next = g->right;
        free(g);
        g = next;
    }
}

// ---------------------------------------------------------------- input

// Takes: the argument for k.
// Returns: k, or 0 if it is not digits only, from 1 to 2,000,000,000.
static uint32_t parse_k(const char *s)
{
    uint64_t k = 0;
    if (*s == '\0')
        return 0;
    for (; *s != '\0'; s++) {
        if (*s < '0' || *s > '9')
            return 0;
        k = k * 10 + (uint64_t)(*s - '0');
        if (k > K_MAX)
            return 0;
    }
    return (uint32_t)k;
}

// Takes: the names source (from_file decides how guests are stored),
//        where to store the number of guests.
// Returns: the list of guests in seating order, linked by ->right, and
//          *n. NULL with *n = 0 for no guests; NULL with *n = 1 if
//          malloc fails or there are too many guests.
static guest_t *read_guests(const names_t *nm, uint32_t *n)
{
    guest_t *head = NULL, **tail = &head;
    char *line = NULL;
    size_t linecap = 0;
    uint64_t offset = 0;            // file offset of the current line
    ssize_t got;
    int failed = 0;

    *n = 0;
    while ((got = getline(&line, &linecap, stdin)) > 0) {
        size_t len = (size_t)got;
        if (len > 0 && line[len - 1] == '\n')
            len--;
        if (len > 0 && line[len - 1] == '\r')
            len--;
        if (len > 0) {
            if (*n == WHERE_MAX || (nm->from_file && offset > WHERE_MAX)) {
                failed = 1;
                break;
            }
            guest_t *g = malloc(sizeof *g + (nm->from_file ? 0 : len));
            if (g == NULL || (!nm->from_file && len > WHERE_MAX)) {
                free(g);
                failed = 1;
                break;
            }
            g->right = NULL;
            if (nm->from_file) {
                g->where = (uint32_t)offset;
            } else {
                g->where = (uint32_t)len;
                memcpy(g->name, line, len);
            }
            *tail = g;
            tail = &g->right;
            (*n)++;
        }
        offset += (uint64_t)got;
    }
    free(line);
    if (failed) {
        free_list(head);
        *n = 1;
        return NULL;
    }
    return head;
}

// ---------------------------------------------------------------- serving

// Takes: the output, the names source, a guest, and whether it is the
//        last one.
// Returns: 0, or -1 if the name cannot be read back or written.
static int announce(out_t *o, names_t *nm, const guest_t *g, int last)
{
    size_t len;
    const char *name = name_of(nm, g, &len);
    if (name == NULL)
        return -1;
    const char *label = last ? "last slice: " : "couch: ";
    if (out_put(o, label, strlen(label)) != 0
        || out_put(o, name, len) != 0
        || out_put(o, "\n", 1) != 0)
        return -1;
    return 0;
}

// Small k: the circular singly linked list. The pie walks (k - 1) mod m
// guests from the one before the last who left: a few steps to a
// neighbor that is close by in memory, so this beats any tree.
//
// Takes: the n >= 1 guests linked by ->right, k, the names, the output.
// Returns: 0, or -1 on an error. Frees every guest.
static int serve_circle(guest_t *list, uint32_t n, uint32_t k,
                        names_t *nm, out_t *o)
{
    guest_t *before = list;         // the guest before the pie
    while (before->right != NULL)
        before = before->right;
    before->right = list;           // close the circle
    int err = 0;
    for (uint32_t m = n; m > 1; m--) {
        for (uint32_t steps = (k - 1) % m; steps > 0; steps--)
            before = before->right;
        guest_t *g = before->right;
        before->right = g->right;   // unlink, then free
        if (!err && announce(o, nm, g, 0) != 0)
            err = -1;               // keep going, to free every guest
        free(g);
    }
    if (!err && announce(o, nm, before, 1) != 0)
        err = -1;
    free(before);
    return err;
}

// Large k: the counted tree. The guest at rank (pos + k - 1) mod m among
// the m still seated leaves; the guests after it move down one rank, so
// the next count starts from the same pos.
//
// Takes: the n >= 1 guests linked by ->right, k, the names, the output.
// Returns: 0, or -1 on an error. Frees every guest.
static int serve_tree(guest_t *list, uint32_t n, uint32_t k,
                      names_t *nm, out_t *o)
{
    guest_t *root = build(&list, n);
    path_t path;
    path.node[0] = root;
    path.before[0] = 0;
    path.depth = 1;
    uint32_t pos = 0;
    int err = 0;
    for (uint32_t m = n; m > 0 && !err; m--) {
        pos = (uint32_t)(((uint64_t)pos + (k - 1) % m) % m);
        guest_t *g = leave(&path, pos);
        if (announce(o, nm, g, m == 1) != 0)
            err = -1;
        if (pos == m - 1)
            pos = 0;
    }
    free_tree(root);
    return err;
}

// ---------------------------------------------------------------- main

int main(int argc, char *argv[])
{
    uint32_t k = argc == 2 ? parse_k(argv[1]) : 0;
    if (k == 0) {
        fputs("usage: ./pie k  (k >= 1)\n", stderr);
        return 1;
    }

    // Names can be read back by offset only from a regular file that we
    // are reading from its start, and offsets must fit in 31 bits.
    names_t nm = { 0 };
    struct stat st;
    if (fstat(STDIN_FILENO, &st) == 0 && S_ISREG(st.st_mode)
        && lseek(STDIN_FILENO, 0, SEEK_CUR) == 0
        && st.st_size <= (off_t)WHERE_MAX) {
        nm.cap = READ_BIG;
        nm.buf = malloc(nm.cap);
        nm.from_file = nm.buf != NULL;
    }

    uint32_t n;
    guest_t *list = read_guests(&nm, &n);
    if (list == NULL && n != 0) {
        fputs("pie: out of memory or too many guests\n", stderr);
        free(nm.buf);
        return 1;
    }
    if (n == 0) {
        free(nm.buf);
        puts("no guests: more pie for the cook");
        return 0;
    }

    out_t out;
    out.len = 0;
    int err = k <= CIRCLE_K_MAX ? serve_circle(list, n, k, &nm, &out)
                                : serve_tree(list, n, k, &nm, &out);
    if (!err && out_flush(&out) != 0)
        err = 1;
    if (err)
        fputs("pie: could not read a name back or write the output\n",
              stderr);
    free(nm.buf);
    return err ? 1 : 0;
}
