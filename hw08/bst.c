#include <stdlib.h>
#include "bst.h"

// The original's node struct, unchanged except that it is private now.
struct node {
   int data;
   struct node *leftChild;
   struct node *rightChild;
};

// Replaces the original's global "struct node *root". Each tree has its
// own root, so there can be many trees and nothing is global.
struct bst {
   struct node *root;
   size_t size;
};

// New. The original had no create: the tree was the global root = NULL.
bst_t *bst_create(void) {
   bst_t *t = malloc(sizeof(*t));
   if (t == NULL) {
      return NULL;
   }
   t->root = NULL;
   t->size = 0;
   return t;
}

// Helper for bst_destroy: frees both children first, then the node
// (post-order), so we never read a node after freeing it.
static void destroy_nodes(struct node *n) {
   if (n == NULL) {
      return;
   }
   destroy_nodes(n->leftChild);
   destroy_nodes(n->rightChild);
   free(n);
}

// New. The original never called free.
void bst_destroy(bst_t *t) {
   if (t == NULL) {
      return;
   }
   destroy_nodes(t->root);
   free(t);
}

// From the original's insert(). Same loop, same names. Changes: works on
// t->root instead of the global, checks malloc, returns a status.
int bst_insert(bst_t *t, int key) {
   if (t == NULL) {
      return -1;
   }

   struct node *tempNode = malloc(sizeof(struct node));
   struct node *current;
   struct node *parent;

   if (tempNode == NULL) {
      return -1;                  // tree unchanged
   }

   tempNode->data = key;
   tempNode->leftChild = NULL;
   tempNode->rightChild = NULL;
   t->size++;

   //if tree is empty
   if (t->root == NULL) {
      t->root = tempNode;
      return 0;
   }

   current = t->root;
   while (1) {
      parent = current;

      //go to left of the tree
      if (key < parent->data) {
         current = current->leftChild;

         //insert to the left
         if (current == NULL) {
            parent->leftChild = tempNode;
            return 0;
         }
      }  //go to right of the tree (equal keys go here too)
      else {
         current = current->rightChild;

         //insert to the right
         if (current == NULL) {
            parent->rightChild = tempNode;
            return 0;
         }
      }
   }
}

// From the original's search(). Changes: no printing, it counts visits
// instead, returns bool, and checks for NULL BEFORE reading current->data.
// The original's loop condition was "current->data != data", which reads
// root->data even when root is NULL, so searching an empty tree crashed.
bool bst_contains(const bst_t *t, int key, size_t *visits) {
   size_t count = 0;
   bool found = false;
   struct node *current = (t == NULL) ? NULL : t->root;

   while (current != NULL) {
      count++;                     // we compare key with this node
      if (current->data == key) {
         found = true;
         break;
      }
      // data @ current node > key we are looking for: go to left tree
      if (current->data > key) {
         current = current->leftChild;
      }
      //else go to right tree
      else {
         current = current->rightChild;
      }
   }

   if (visits != NULL) {
      *visits = count;
   }
   return found;
}

// New. The size is counted in bst_insert / bst_remove, so this is O(1).
size_t bst_size(const bst_t *t) {
   if (t == NULL) {
      return 0;
   }
   return t->size;
}

// Helper for bst_height: 1 for this node + the taller of its subtrees.
static size_t node_height(const struct node *n) {
   if (n == NULL) {
      return 0;
   }
   size_t left = node_height(n->leftChild);
   size_t right = node_height(n->rightChild);
   return 1 + (left > right ? left : right);
}

// New. The original had no height.
size_t bst_height(const bst_t *t) {
   if (t == NULL) {
      return 0;
   }
   return node_height(t->root);
}

// Bonus. New: the original had no remove.
// "link" points at the pointer that points to the current node (t->root,
// or some parent's leftChild/rightChild), so we can relink the tree by
// writing *link, without keeping a separate parent pointer.
int bst_remove(bst_t *t, int key) {
   if (t == NULL) {
      return -1;
   }

   // 1. Search, like bst_contains, stopping at the first node with key.
   struct node **link = &t->root;
   while (*link != NULL && (*link)->data != key) {
      if ((*link)->data > key) {
         link = &(*link)->leftChild;
      } else {
         link = &(*link)->rightChild;
      }
   }
   if (*link == NULL) {
      return -1;                  // not found, tree unchanged
   }

   struct node *victim = *link;

   if (victim->leftChild != NULL && victim->rightChild != NULL) {
      // 2. Two children: find the smallest key in the right subtree
      //    (go right once, then left as far as possible).
      struct node **succ_link = &victim->rightChild;
      while ((*succ_link)->leftChild != NULL) {
         succ_link = &(*succ_link)->leftChild;
      }
      struct node *succ = *succ_link;
      victim->data = succ->data;       // copy the key up
      *succ_link = succ->rightChild;   // succ has no left child
      free(succ);                      // the successor's node is freed
   } else if (victim->leftChild != NULL) {
      // 3. Only a left child: it takes the victim's place.
      *link = victim->leftChild;
      free(victim);
   } else {
      // 4. Only a right child, or no children (then *link becomes NULL).
      *link = victim->rightChild;
      free(victim);
   }

   t->size--;
   return 0;
}
