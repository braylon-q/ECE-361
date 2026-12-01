#pragma once

typedef struct ht ht_t;
ht_t *aux_createTable(void); //create hashtable 
int aux_addState(ht_t *t, int state); //add state / update count
int aux_findState(ht_t *t, int state); //find state in hash table 
int aux_size(ht_t *t); //visit every entry in aux_size
void aux_destroyHt(ht_t *t); //free memory of hash table.

