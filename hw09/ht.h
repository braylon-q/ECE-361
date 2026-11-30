#pragma once
#include <stddef.h>

typedef struct ht ht_t; /* opaque */
ht_t *ht_create(size_t nbuckets);
void ht_destroy(ht_t *t);
int ht_add(ht_t *t, int key);
size_t ht_count(const ht_t *t, int key);
size_t ht_size(const ht_t *t);
size_t ht_longest_chain(const ht_t *t);