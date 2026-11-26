# Bonus: bst_remove

Start: the original's seven keys, 27 14 35 10 19 31 42.

            27
          /    \
        14      35
       /  \    /  \
      10  19  31  42

## Remove 10: no children (a leaf)

10 has no children, so its parent's left pointer (14's leftChild) just
becomes NULL and the node is freed.

            27
          /    \
        14      35
          \    /  \
          19  31  42

## Remove 14: one child

14 now has only a right child, 19. 19 takes 14's place (27's leftChild
now points at 19) and 14's node is freed.

            27
          /    \
        19      35
               /  \
              31  42

## Remove 27: two children

27 has two children. The smallest key in its right subtree is 31 (go
right to 35, then left as far as possible). 31 is copied into the root,
and 31's old node (a leaf) is the one that gets freed.

            31
          /    \
        19      35
                  \
                  42

`tests/test_remove.c` checks this with `bst_contains` visit counts: 31 is
found in 1 visit, 19 and 35 in 2, 42 in 3, height 3, size 4.
