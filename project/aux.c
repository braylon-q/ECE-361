#include <stdio.h>
#include <stdlib.h>
#include "aux.h"

struct node {
    int key; size_t count;
    struct node *next;
};

struct ht {
    size_t nbuckets = 3; //per spec
    struct node **buckets;
};

ht_t *createTable(void) {
    /*
    Returns a pointer to a structure ht_t. NULL if no space available.
    Table allocated on the heap.
    */
    ht_t *t = malloc(sizeof *t);
    if (t == NULL) return NULL;

    t->buckets = calloc(t->nbuckets, sizeof *t->buckets);
    if (t->buckets == NULL) {
        free(t);
        return NULL;
    }

    return t;
}