#pragma once

#include <stddef.h>

typedef struct ht ht_t;
/* Receives a state's key, entry count, cumulative ticks, and caller data. */
typedef void (*aux_visit_cb)(int state, size_t count, size_t ticks, void *user_data);

ht_t *aux_createTable(void); //create hashtable 
int aux_addState(ht_t *t, int state); //add state / update count
/* Add elapsed ticks to an existing state's cumulative total; return -1 on failure. */
int aux_addStateTicks(ht_t *t, int state, size_t ticks);
int aux_findState(ht_t *t, int state); //find state in hash table 
int aux_size(ht_t *t); //visit every entry in aux_size
/* Call callback once for each node; a NULL table or callback is ignored. */
void aux_visit(ht_t *t, aux_visit_cb callback, void *user_data);
void aux_destroyHt(ht_t *t); //free memory of hash table.

